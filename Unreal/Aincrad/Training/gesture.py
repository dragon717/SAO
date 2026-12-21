#!/usr/bin/env python3
"""Fit a small, rotation invariant pose aid from attributed joint data (no RGB).
Pinch, impact, bite and release remain geometric or explicit events. No label
from a single pose can cause an attack, a pickup, or a mouth contact.
"""
import argparse, csv, json, hashlib, urllib.request
from pathlib import Path
import numpy as np
import torch
from torch import nn

ROOT=Path(__file__).resolve().parents[1]
REV='f39772def12b8817e23c495a35c0b20ce985da0f'
URL='https://huggingface.co/datasets/travis-moore/egocentric-xr-hand-gestures'
FILES={'metadata.csv':'947ece2880fbc572a47a9d57e4b476cb0e9adae3bc333fe0c2c0fd1edcbed7b5',
       'mediapipe_keypoints.jsonl':'8a0f4fed72d847ae750028242c61c06c267c3f8ec617b91a8a3f63055eebfeb1'}
LABELS=('rest','open_palm','point','peace','fist')
def normalize(a):
    return a/np.maximum(1e-7,np.linalg.norm(a,axis=-1,keepdims=True))
def features(joints):
    wrist=joints[:,0]
    f=joints[:,1:].reshape(-1,5,4,3)
    base,pip,dip,tip=[f[:,:,i] for i in range(4)]
    bone=np.stack((base-wrist[:,None,:],pip-base,dip-pip,tip-dip),axis=2)
    u=normalize(bone)
    lengths=np.linalg.norm(bone,axis=-1).sum(axis=2)
    hand=np.maximum(.025,np.linalg.norm(base[:,2]-wrist,axis=1))[:,None]
    def dots(i,j):
        return (u[:,:,i]*u[:,:,j]).sum(axis=2)
    def length(v):
        return np.linalg.norm(v,axis=-1)
    return np.concatenate([length(tip-wrist[:,None,:])/np.maximum(lengths,1e-7),
        dots(0,1),dots(1,2),dots(2,3),length(tip[:,1:]-tip[:,0:1])/hand,
        length(tip[:,2:]-tip[:,1:-1])/hand],axis=1)
def get_data(folder):
    folder.mkdir(exist_ok=True,parents=True)
    for name,sha in FILES.items():
        target=folder/name
        if not target.exists():
            urllib.request.urlretrieve(f'{URL}/resolve/{REV}/data/{name}',target)
        if hashlib.sha256(target.read_bytes()).hexdigest()!=sha:raise ValueError(target)
    annotations=list(csv.DictReader((folder/'metadata.csv').read_text().splitlines()))
    keypoints=[json.loads(t) for t in (folder/'mediapipe_keypoints.jsonl').read_text().splitlines()]
    assert len(keypoints)==len(annotations)==5396
    entries=[]
    for meta,frame in zip(annotations,keypoints):
        assert meta['file_name']==frame['file_name']
        label=meta['label']
        # Discard countdowns and pinch windows rather than mislabelling all 25
        # seconds of a repeated motion as a closed pose.
        if label not in ('rest','curl','move','open_palm','point','peace','fist','thumbs_up','thumbs_down','rock'):continue
        for hand in frame['hands']:
            points=np.asarray(hand['world_m'],np.float32)
            if not (points.shape==(21,3) and np.all(np.isfinite(points))): continue
            j=LABELS.index(label) if label in LABELS else 0
            entries.append((int(meta['frame']),label,hand['handedness'],j,points))
    return entries
def split(rows):
    # Keep both hands of an instant in the same partition. The last 22% of
    # each motion window is never used for tuning. Unused buffer frames guard
    # against adjacent samples of the same pose leaking into the test set.
    by_name={k:sorted(set(r[0] for r in rows if r[1]==k)) for k in set(r[1] for r in rows)}
    train=[];test=[]
    for i,(idx,name,_,_,_) in enumerate(rows):
        ids=by_name[name]
        n=ids.index(idx)/len(ids)
        if .04<=n<.68:train.append(i)
        elif n>=.78:test.append(i)
    assert not set(rows[i][0] for i in train).intersection(rows[i][0] for i in test)
    return np.array(train),np.array(test)
def encode(net):
    layers=[]
    for layer in net:
        if not isinstance(layer,nn.Linear):continue
        w=layer.weight.detach().numpy()
        scale=np.max(np.abs(w),axis=1)/127.
        q=np.clip(np.rint(w/scale[:,None]),-127,127).astype(np.int8)
        layers.append((q,scale,layer.bias.detach().numpy()))
    return layers
def predict(layers,x):
    for i,(q,s,b) in enumerate(layers):
        x=(x@q.astype(np.float32).T)*s+b
        if i<len(layers)-1:x=np.tanh(x)
    p=np.exp(x-x.max(axis=1,keepdims=True))
    return p/p.sum(axis=1,keepdims=True)
def produce(args):
    torch.set_num_threads(2)
    torch.manual_seed(17357)
    rng=np.random.default_rng(92116)
    rows=get_data(args.data)
    train,test=split(rows)
    points=np.stack([r[-1] for r in rows])
    labels=np.array([r[3] for r in rows])
    x=features(points)
    net=nn.Sequential(nn.Linear(27,24),nn.Tanh(),nn.Linear(24,12),nn.Tanh(),nn.Linear(12,5))
    opt=torch.optim.AdamW(net.parameters(),lr=.0095,weight_decay=.004)
    # Downweight the especially common unassigned shapes. Small isotropic
    # joint errors simulate sensor noise only in the training partition.
    weights=torch.tensor(1./np.bincount(labels[train])**.8,dtype=torch.float32)
    pool=torch.tensor(labels[train],dtype=torch.long)
    body=points[train]; n=len(body)
    variants=[]
    for k in range(8):
        jitter=0 if not k else rng.uniform(.0002,.0024)
        variants.append(torch.tensor(features(body+rng.normal(0.,jitter,body.shape)),dtype=torch.float32))
    lossfn=nn.CrossEntropyLoss(weight=weights,label_smoothing=.019)
    for i in range(610):
        opt.zero_grad()
        loss=lossfn(net(variants[i%len(variants)]),pool)
        loss.backward()
        opt.step()
    layers=encode(net)
    y=predict(layers,x[test])
    pred=y.argmax(axis=1)
    confusion=np.zeros((5,5),dtype=int)
    np.add.at(confusion,(labels[test],pred),1)
    p=confusion.diagonal()/np.maximum(1,confusion.sum(axis=0))
    r=confusion.diagonal()/np.maximum(1,confusion.sum(axis=1))
    f=2*p*r/np.maximum(1.e-7,p+r)
    robust=predict(layers,features(points[test]+rng.normal(0,.0017,points[test].shape)))
    uncertainty=pred.copy()
    uncertainty[y.max(axis=1)<.83]=0
    report=dict(source=URL,revision=REV,license="CC BY 4.0",points="MediaPipe world_m 21",seed=17357,
        wearer_count=1, sessions=1, device="VITURE Luma Ultra. No Vision Pro measurements.",
        split="By contiguous time within label, both hands grouped. 4–68% for training, 78–100% for testing. No person holdout.",
        n_train=len(train),n_test=len(test),frozen_labels=LABELS,confusion_rows_true=confusion.tolist(),
        precision=p.round(4).tolist(),recall=r.round(4).tolist(),f1=f.round(4).tolist(),
        macro_f1=round(float(f.mean()),4),accuracy=round(float((labels[test]==pred).mean()),4),
        jitter_1p7mm_accuracy=round(float((robust.argmax(axis=1)==labels[test]).mean()),4),
        guarded_false_intents=int(((uncertainty>0)&(labels[test]==0)).sum()),
        negative_samples=int((labels[test]==0).sum()),
        guarded_command_recall=[round(float((uncertainty[labels[test]==k]==k).mean()),4) for k in range(1,5)],
        weight_bytes=sum(q.nbytes+s.nbytes+b.nbytes for q,s,b in layers))
    header=['// Generated by Training/gesture.py. Training data and attribution in Training/README.md.',
            '#pragma once','#include <cstdint>','namespace ain::hands::trained {']
    for i,(q,scale,bias) in enumerate(layers):
        for name,values in (('weights',q),('scale',scale),('bias',bias)):
            t='int8_t' if name=='weights' else 'float'
            data=','.join(str(int(n)) if name=='weights' else ('%.9e'%n)+'f' for n in values.flatten())
            header.append(f'inline constexpr {t} {name}{i}[]={{'+data+'};')
    header.append('} // namespace ain::hands::trained')
    args.out.mkdir(parents=True,exist_ok=True)
    (args.out/'PoseWeights.h').write_text('\n'.join(header)+'\n')
    (args.out/'assessment.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    a=np.concatenate([points[test].reshape(len(test),-1),y],axis=1).astype('<f4')
    a.tofile(args.out/'evaluation.bin')
    print(json.dumps(report,ensure_ascii=False))
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--data',type=Path,default=ROOT/'LocalProof'/'data')
    parser.add_argument('--out',type=Path,default=ROOT/'LocalProof'/'gesture')
    produce(parser.parse_args())
