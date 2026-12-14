/* SPDX-License-Identifier: ISC */
#include "verify_sidecar.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "objdb.h"

static int hex(unsigned char c)
{
    if (c >= '0' && c <= '9') return c-'0';
    if (c >= 'a' && c <= 'f') return c-'a'+10;
    return -1;
}

int verify_sidecar_read(const char *target, VerifySidecar *out)
{
    char path[OBJ_PATH_MAX];
    int n = snprintf(path,sizeof(path),"%s.ns2verify",target);
    if (n<0 || (size_t)n>=sizeof(path)) return 0;
    struct stat st;
    if (lstat(path,&st)!=0) return errno==ENOENT ? 0 : -1;
    if (!S_ISREG(st.st_mode)) return -1;
    char data[110];
    int fd=open(path,O_RDONLY|O_NONBLOCK);
    if (fd<0) return -1;
    ssize_t used=0;
    bool ok=fstat(fd,&st)==0 && S_ISREG(st.st_mode) && st.st_size>0 &&
            st.st_size<(off_t)sizeof(data);
    while (ok && used<st.st_size) {
        ssize_t got=read(fd,data+used,(size_t)(st.st_size-used));
        if (got<0 && errno==EINTR) continue;
        if (got<=0) ok=false;
        else used+=got;
    }
    char extra;
    if (ok && read(fd,&extra,1)!=0) ok=false;
    if (close(fd)!=0 || !ok) return -1;
    static const char magic[]="NS2USB-VERIFY-1\n";
    if ((size_t)used<sizeof(magic)+65 || memcmp(data,magic,sizeof(magic)-1)!=0)
        return -1;
    const char *p=data+sizeof(magic)-1,*end=data+used;
    uint64_t size=0;
    int digits=0;
    while (p<end && *p>='0' && *p<='9') {
        unsigned digit=(unsigned)(*p++-'0');
        if (size>((uint64_t)INT64_MAX-digit)/10) return -1;
        size=size*10+digit;
        ++digits;
    }
    if (!digits || end-p!=66 || *p++!='\n') return -1;
    for (int i=0;i<VERIFY_SHA_LEN;i++) {
        int a=hex((unsigned char)*p++),b=hex((unsigned char)*p++);
        if (a<0 || b<0) return -1;
        out->sha[i]=(unsigned char)(a*16+b);
    }
    if (*p!='\n') return -1;
    out->size=size;
    return 1;
}

bool verify_hash_start(VerifyHash *ctx)
{
#ifdef __SWITCH__
    sha256ContextCreate(ctx);
    return true;
#else
    *ctx=EVP_MD_CTX_new();
    return *ctx && EVP_DigestInit_ex(*ctx,EVP_sha256(),NULL)==1;
#endif
}
bool verify_hash_update(VerifyHash *ctx,const void *buf,size_t len)
{
#ifdef __SWITCH__
    sha256ContextUpdate(ctx,buf,len);
    return true;
#else
    return EVP_DigestUpdate(*ctx,buf,len)==1;
#endif
}
bool verify_hash_end(VerifyHash *ctx,unsigned char out[VERIFY_SHA_LEN])
{
#ifdef __SWITCH__
    sha256ContextGetHash(ctx,out);
    return true;
#else
    unsigned len=0;
    return EVP_DigestFinal_ex(*ctx,out,&len)==1 && len==VERIFY_SHA_LEN;
#endif
}
void verify_hash_close(VerifyHash *ctx)
{
#ifdef __SWITCH__
    (void)ctx;
#else
    EVP_MD_CTX_free(*ctx);
    *ctx=NULL;
#endif
}
