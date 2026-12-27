#!/bin/bash
set -eu
E="$1"
P="$2"
H="$(cd "$(dirname "$0")" && pwd)"
D="$P/Intermediate/Build/VisionOS/arm64/UnrealGame/Development/Aincrad"
T="$PWD"
export TMPDIR="$T" CLANG_MODULE_CACHE_PATH="$T/cache"
M="$E/Source/Runtime/Apple/MetalRHI/Private"
sed 's/UE_IS_ENGINE_MODULE 0/UE_IS_ENGINE_MODULE 1/;s/UE_MODULE_NAME "Aincrad"/UE_MODULE_NAME "MetalRHI"/' "$D/Definitions.h" > defs.h
sed -E '/^-include |^"|^-MD |^-o |^-fobjc-arc/d' "$D/Walk.cpp.o.rsp" > compile.rsp
cat >> compile.rsp <<END

-include "$T/defs.h"
-IRuntime/Apple/MetalRHI/Public
-IRuntime/Apple/MetalRHI/Private
-IRuntime/Projects/Public -IRuntime/RHI/Internal -IRuntime/RHICore/Internal -IRuntime/RHICore/Public
-IThirdParty/MetalCPP
-IThirdParty/Apple/MetalShaderConverter/include
-IThirdParty/Apple/MetalShaderConverter/include/metal_irconverter
-fno-color-diagnostics
-DPROJECTS_API= -DMETALRHI_API=
-DRHICORE_API=

END
python3 - "$M" <<'PY'
import pathlib,sys
m=pathlib.Path(sys.argv[1])
s=(m/'MetalViewport.cpp').read_text()
key='cp_drawable_encode_present(VisionOSParams.SwiftDrawable, (__bridge id<MTLCommandBuffer>)FinalCommandBuffer->GetMTLCmdBuffer());'
assert s.count(key)==1
pathlib.Path('Viewport.cpp').write_text('extern "C" void SAOEncodeHover(void*,void*,void*,void*);\n'+s.replace("if (VisionOSParams.PresentChoice == MetalRHIVisionOS::EPresentChoice::DoNotPresent)", "if (!VisionOSParams.SwiftDrawable || VisionOSParams.PresentChoice == MetalRHIVisionOS::EPresentChoice::DoNotPresent) SAOEncodeHover(nullptr,nullptr,nullptr,nullptr);\n\tif (VisionOSParams.PresentChoice == MetalRHIVisionOS::EPresentChoice::DoNotPresent)").replace(key,'SAOEncodeHover((__bridge void*)VisionOSParams.SwiftDrawable, (void*)FinalCommandBuffer->GetMTLCmdBuffer(), (void*)MyLastCompleteFrame->Texture.get(), (void*)MyLastCompleteDepth->Texture.get());\n\t\t\t'+key))
files=sorted(m.rglob('*.cpp'))
assert len(files)==52
for i in range(3):
 pathlib.Path(f'u{i}.mm').write_text(''.join('#include "'+('Viewport.cpp' if f.name=='MetalViewport.cpp' else str(f))+'"\n' for f in files[i*18:i*18+18]))
PY
cd "$E/Source"
pids=()
for i in 0 1 2; do
xcrun --sdk xros clang++ @"$T/compile.rsp" "$T/u$i.mm" -o "$T/u$i.o" > "$T/log$i" 2>&1 &
pids+=("$!")
done
for i in "${pids[@]}"; do wait "$i" || { cat "$T"/log* >&2; exit 1; }; done
cd "$T"
xcrun --sdk xros metal -target air64-apple-xros26.0 -c "$H/Handle.metal" -o Handle.air
xcrun --sdk xros metallib Handle.air -o Handle.metallib
xxd -i Handle.metallib > Shader.inc
xcrun --sdk xros clang++ -target arm64-apple-xros26.0 -std=c++20 -fobjc-arc -I"$T" -I"$P/Source/AincradOptics/Public" -c "$H/Hover.mm" -o Hover.o
sed -E '/^"|^-MD |^-o /d' "$D/../AincradOptics/SpatialLens.cpp.o.rsp" > Lens.rsp
cd "$E/Source"
xcrun --sdk xros clang++ -DSAO_SYSTEM_HOVER=1 -I"$P/Source/AincradOptics/Public" @"$T/Lens.rsp" "$P/Source/AincradOptics/Private/SpatialLens.cpp" -o "$T/Lens.o"
cd "$T"
python3 - <<'PY'
import pathlib,re
p=pathlib.Path('Launch.rsp')
s=p.read_text()
for before,after in [('MetalRHI/Module.MetalRHI.1.cpp.o','u0.o'),('MetalRHI/Module.MetalRHI.2.cpp.o','u1.o'),('MetalRHI/Module.MetalRHI.3.cpp.o','u2.o'),('AincradOptics/SpatialLens.cpp.o','Lens.o')]:
 s,n=re.subn(r'^"[^"\n]+/'+re.escape(before)+r'"$',lambda m:'"'+str(pathlib.Path(after).resolve())+'"',s,flags=re.M)
 if n!=1:raise SystemExit('Unexpected UE link input '+before)
p.write_text(s+'\n"'+str(pathlib.Path('Hover.o').resolve())+'"\n')
PY
