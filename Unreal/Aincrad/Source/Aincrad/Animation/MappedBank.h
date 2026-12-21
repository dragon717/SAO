#pragma once
#include "MotionBank.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace ain::motion {
class MappedBank final{
    void* p=MAP_FAILED;
    size_t length=0;
    Bank bank;
public:
    MappedBank()=default;
    MappedBank(const MappedBank&)=delete;
    MappedBank& operator=(const MappedBank&)=delete;
    ~MappedBank(){release();}
    void release(){bank={};if(p!=MAP_FAILED)::munmap(p,length);p=MAP_FAILED;length=0;}
    bool open(const char* file){
        release();
        const int fd=::open(file,O_RDONLY|O_CLOEXEC);
        if(fd<0)return false;
        struct stat s{};
        if(!::fstat(fd,&s)&&S_ISREG(s.st_mode)&&s.st_size>=64&&uint64_t(s.st_size)<=UINT32_MAX){
            length=size_t(s.st_size);
            p=::mmap(nullptr,length,PROT_READ,MAP_PRIVATE,fd,0);
        }
        ::close(fd);
        if(p==MAP_FAILED||!bank.attach(p,length)){release();return false;}
        return true;
    }
    const Bank& view()const{return bank;}
    size_t bytes()const{return length;}
};
}
