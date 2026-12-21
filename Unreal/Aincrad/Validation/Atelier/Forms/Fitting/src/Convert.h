#pragma once
#include "Kinematics.h"
#include "MotionBank.h"
namespace rehearsal {
namespace mo=ain::motion;
inline mo::Float3 vec32(V v){return {float(v.x),float(v.y),float(v.z)};}
inline mo::Transform packed(Xform x){return {vec32(x.p),{float(x.r.v.x),float(x.r.v.y),float(x.r.v.z),float(x.r.w)}};}
inline Xform unpack(mo::Transform t){return {Q{t.r.w,{t.r.x,t.r.y,t.r.z}}.normalized(),{t.p.x,t.p.y,t.p.z}};}
}
