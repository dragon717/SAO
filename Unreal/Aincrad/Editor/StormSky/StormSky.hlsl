// CameraVectorWS points towards each eye. LocalEye is in simulation metres.
float3 ray=-EyeRay.yxz;
float2 p=LocalEye.xy+ray.xy*(max(1.,21.-LocalEye.z)/max(.115,ray.z));
float radius=length(p);
float turn=.823*sqrt(radius+1.1)-.175*PhaseSec;
float sn,cs;
sincos(turn,sn,cs);
float2 uv=float2(cs*p.x-sn*p.y,sn*p.x+cs*p.y)*.020;
float3 wide=Texture2DSample(Bank,BankSampler,uv).rgb;
float3 fold=Texture2DSample(Bank,BankSampler,uv*2.79+float2(.019*PhaseSec,.35)+wide.rg*.13).rgb;
float hole=(1.-smoothstep(2.,12.+wide.g*3.,radius))*(1.-smoothstep(18.,30.,PhaseSec));
float density=smoothstep(.19,.72,wide.r*.56+fold.r*.27+wide.g*.17+Weather.x*.25-hole*.78);
float coverage=smoothstep(.055,.26,ray.z)*(1.-smoothstep(84.,141.,radius))*Weather.x;
float rim=saturate(.51+wide.b*.66+fold.b*.34-wide.r*.74);
float3 cloud=lerp(float3(.027,.046,.081),float3(.34,.40,.48),rim*rim)*(1.-Weather.y*.23);
float glow=Weather.z*(1.-smoothstep(2.,19.,length(p-float2(3.,5.))))*fold.g;
cloud+=float3(.39,.58,.88)*glow;
return lerp(Base,cloud,coverage*density);
