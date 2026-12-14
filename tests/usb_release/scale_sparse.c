/*
 * Host-only storage shim: writes all nonzero runs and represents exact
 * all-zero pages as sparse holes. Hash the entire published file separately.
 * The application, actual MTP parser, and USB pipe are unmodified.
 */
#define _GNU_SOURCE
#include "status.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

static int stage = -1;
static const unsigned char zero[4096];
int __real_open(const char *,int,...);
int __real_close(int);
int __real_fsync(int);
int __real_statvfs(const char *,struct statvfs *);
ssize_t __real_write(int,const void *,size_t);

int __wrap_open(const char *p,int flags,...)
{
    int fd;
    if (flags & O_CREAT) {
        va_list ap; va_start(ap,flags);
        const int mode=va_arg(ap,int);
        va_end(ap);
        fd=__real_open(p,flags,mode);
    } else fd=__real_open(p,flags);
    if (fd>=0 && strstr(p,"/.ns2usb-")) stage=fd;
    return fd;
}

ssize_t __wrap_write(int fd,const void *data,size_t len)
{
    if (fd!=stage) return __real_write(fd,data,len);
    const unsigned char *src=data;
    off_t base=lseek(fd,0,SEEK_CUR);
    if (base<0) return -1;
    for (size_t i=0;i<len;i+=sizeof(zero)) {
        const size_t page=len-i<sizeof(zero)?len-i:sizeof(zero);
        if (!memcmp(src+i,zero,page)) continue;
        size_t did=0;
        while (did<page) {
            ssize_t n=pwrite(fd,src+i+did,page-did,base+(off_t)i+(off_t)did);
            if (n<0 && errno==EINTR) continue;
            if (n<=0) return -1;
            did+=(size_t)n;
        }
    }
    if (lseek(fd,base+(off_t)len,SEEK_SET)<0) return -1;
    return (ssize_t)len;
}

int __wrap_fsync(int fd)
{
    if (fd==stage) {
        off_t end=lseek(fd,0,SEEK_CUR);
        if (end<0 || ftruncate(fd,end)!=0) return -1;
        app_status_t s;
        status_snapshot(&s);
        fprintf(stderr,"SCALE: finalizing=%d received=%" PRIu64 " written=%" PRIu64 "\n",
                s.state==ST_FINALIZING,s.received,s.done);
        fflush(stderr);
        const char *gate=getenv("NS2USB_SCALE_FLUSH_GATE");
        const struct timespec delay={.tv_nsec=10000000};
        for (unsigned attempt=0; access(gate,F_OK)!=0; ++attempt) {
            if (attempt>=1000) { errno=ETIMEDOUT; return -1; }
            nanosleep(&delay,NULL);
        }
    }
    return __real_fsync(fd);
}

int __wrap_close(int fd)
{
    if (fd==stage) stage=-1;
    return __real_close(fd);
}

int __wrap_statvfs(const char *p,struct statvfs *v)
{
    int rc=__real_statvfs(p,v);
    if (rc==0 && v->f_frsize!=0) {
        v->f_bavail=(UINT64_C(32)<<30)/v->f_frsize;
        v->f_blocks=v->f_bavail;
    }
    return rc;
}
