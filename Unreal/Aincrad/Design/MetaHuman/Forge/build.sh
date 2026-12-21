#!/bin/bash
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" ForgeEditor Mac Development -Project="$PWD/Forge.uproject" -NoHotReload -MaxParallelActions=2 > build.log 2>&1
