#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef void (*XRCallback)(int32_t type,uint64_t id,int32_t phase,const float *data);
void XRStart(void *layer, XRCallback cb);
void XRPoll(void);
void XRVoice(int32_t enabled);
void XRStop(void);
#ifdef __cplusplus
}
#endif
