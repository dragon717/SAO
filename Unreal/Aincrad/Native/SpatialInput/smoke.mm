#include "XRInput.h"
static void receive(int32_t,uint64_t,int32_t,const float*) {}
int main(int argc,char **argv) {
    if(argc>1) XRStart(argv,receive);
    XRPoll(); XRVoice(0); XRStop(); return 0;
}
