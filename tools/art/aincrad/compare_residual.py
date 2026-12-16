"""Offline control experiment for the market. No weights or frames enter the game.

Fit only display RGB on two camera poses. Compare a constant matrix and a small
network on unseen views; this does not estimate material-space lighting or GPU cost.
"""
import argparse
import json
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image
import torch
from torch import nn

TRAIN = (564, 667)
TEST = (631, 691, 308, 1856)
SIZE = (320, 180)


def pair(shots, movie, frame):
    # The film counts from 1 at 24 fps. Seek between the previous and desired PTS.
    rgb = subprocess.check_output([
        "ffmpeg", "-v", "error", "-ss", str((frame - 1.25) / 24), "-i", str(movie),
        "-frames:v", "1", "-vf", "scale=320:180:flags=area", "-pix_fmt", "rgb24",
        "-f", "rawvideo", "pipe:1",
    ])
    reference = Image.frombytes("RGB", SIZE, rgb)
    with Image.open(shots / f"{frame:04d}.png") as image:
        if image.size != (1280, 720):
            raise ValueError("Use native 720p aincrad-match captures")
        render = image.convert("RGB").resize(SIZE, Image.Resampling.BOX)
    return tuple(torch.from_numpy(np.array(x)).reshape(-1, 3).float() / 255
                 for x in (render, reference))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("shots", type=Path)
    parser.add_argument("movie", type=Path)
    args = parser.parse_args()
    data = json.loads((args.shots / "observed.json").read_text(encoding="utf-8"))
    if not set(TRAIN + TEST).issubset(row["frame"] for row in data["frames"]):
        parser.error("Capture subjects 308,564,631,667,691,1856 together")
    torch.set_num_threads(1)
    torch.manual_seed(12016)
    pairs = {i: pair(args.shots, args.movie, i) for i in TRAIN + TEST}
    x, y = (torch.cat(batch) for batch in zip(*(pairs[i] for i in TRAIN)))

    def affine_input(rgb):
        return torch.cat((rgb, torch.ones_like(rgb[:, :1])), 1)

    matrix = torch.linalg.lstsq(affine_input(x), y).solution
    network = nn.Sequential(nn.Linear(3, 32), nn.ReLU(), nn.Linear(32, 32),
                            nn.ReLU(), nn.Linear(32, 3))
    optimizer = torch.optim.Adam(network.parameters(), lr=.003)
    for _ in range(800):
        indices = torch.randint(len(x), (1024,))
        prediction = x[indices] + network(x[indices])
        loss = (prediction - y[indices]).square().mean()
        optimizer.zero_grad()
        loss.backward()
        optimizer.step()

    with torch.no_grad():
        print("split,frame,original_rmse,affine_rmse,residual_rmse")
        for frame, (rgb, target) in pairs.items():
            variants = (rgb, affine_input(rgb) @ matrix, rgb + network(rgb))
            errors = [float((v.clamp(0, 1) - target).square().mean().sqrt()) * 255
                      for v in variants]
            print("train" if frame in TRAIN else "test", frame,
                  *(f"{error:.3f}" for error in errors), sep=",")


if __name__ == "__main__":
    main()
