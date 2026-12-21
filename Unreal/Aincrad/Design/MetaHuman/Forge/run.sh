#!/bin/bash
"/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Forge.uproject" -run=pythonscript -script="$PWD/$1.py" -unattended -nop4 -nosound -nullrhi -NoSplash -NoLiveCoding -NoAnalytics -NoShaderCompile -corelimit=2 -stdout -FullStdOutLogOutput > "$1.log" 2>&1
