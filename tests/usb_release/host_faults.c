/* Integration hooks below the real responder. Never linked into an NRO. */
#include "status.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

static int stage_fd = -1;
static bool failed_once, close_completed;
int __real_open(const char *, int, ...);
int __real_close(int);
int __real_fsync(int);
int __real_stat(const char *,struct stat *);
int __real_rename(const char *,const char *);
ssize_t __real_write(int,const void *,size_t);
static bool stage(const char *p){return strstr(p,"/.ns2usb-")!=NULL;}
static bool mode_is(const char *s){
    const char *mode=getenv("MTP_TEST_FAULT");
    return mode && strcmp(mode,s)==0;
}
static void sleep_ms(long ms){
    struct timespec t={.tv_sec=ms/1000,.tv_nsec=(ms%1000)*1000000};
    while(nanosleep(&t,&t)<0 && errno==EINTR){}
}
int __wrap_open(const char *p,int flags,...){
    int fd;
    if(flags&O_CREAT){
        va_list ap;va_start(ap,flags);int mode=va_arg(ap,int);va_end(ap);
        fd=__real_open(p,flags,mode);
    }else fd=__real_open(p,flags);
    if(fd>=0 && stage(p)){stage_fd=fd;failed_once=false;close_completed=false;}
    return fd;
}
ssize_t __wrap_write(int fd,const void *data,size_t n){
    if(fd!=stage_fd)return __real_write(fd,data,n);
    if(mode_is("write") && !failed_once){failed_once=true;errno=ENOSPC;return -1;}
    if(mode_is("delay"))sleep_ms(90);
    if(mode_is("sparse") && n>2){
        const unsigned char *b=data;
        if(__real_write(fd,b,1)!=1||lseek(fd,(off_t)n-2,SEEK_CUR)<0||
           __real_write(fd,b+n-1,1)!=1)return -1;
        return (ssize_t)n;
    }
    return __real_write(fd,data,n);
}
int __wrap_fsync(int fd){
    if(fd==stage_fd){
        app_status_t s;
        status_snapshot(&s);
        assert(s.state==ST_FINALIZING && s.done==s.received && s.done==s.total);
        assert(!s.files_to_switch);
        if(mode_is("flush")){errno=EIO;return -1;}
        if(mode_is("delay")){
            fputs("TEST: waiting for flush release\n",stderr);fflush(stderr);
            const char *release=getenv("MTP_TEST_RELEASE");
            assert(release);
            for(unsigned i=0;i<500 && access(release,F_OK);i++)sleep_ms(10);
            assert(access(release,F_OK)==0);
        }
    }
    return __real_fsync(fd);
}
int __wrap_close(int fd){
    if(fd!=stage_fd)return __real_close(fd);
    stage_fd=-1;
    int r=__real_close(fd);
    close_completed=(r==0);
    if(mode_is("close")){errno=EIO;return -1;}
    return r;
}
int __wrap_stat(const char *p,struct stat *st){
    int r=__real_stat(p,st);
    if(r==0 && stage(p)){
        assert(close_completed && stage_fd==-1);
        if(mode_is("size"))st->st_size++;
    }
    return r;
}
int __wrap_rename(const char *from,const char *to){
    if(stage(from)){
        assert(close_completed && stage_fd==-1);
        if(mode_is("publish")){errno=ENOSPC;return -1;}
    }
    return __real_rename(from,to);
}
int __real_statvfs(const char *,struct statvfs *);
int __wrap_statvfs(const char *p,struct statvfs *v){
    int r=__real_statvfs(p,v);
    if(r==0 && mode_is("sparse"))v->f_bavail=(UINT64_C(16)<<30)/v->f_frsize;
    return r;
}
