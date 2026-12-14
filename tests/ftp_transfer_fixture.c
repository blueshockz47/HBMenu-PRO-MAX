/* SPDX-License-Identifier: GPL-3.0-or-later
 * Local loopback fixture for the production Zilla FTP protocol engine.
 */
#include "../switch2/third_party/zilla_ftpd/ftp.h"
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
static volatile sig_atomic_t run=1;
static void stop(int unused){(void)unused;run=0;}
void console_init(void){}
void console_set_status(const char *fmt,...){(void)fmt;}
void console_print(const char *fmt,...){(void)fmt;}
void debug_print(const char *fmt,...){(void)fmt;}
void console_render(void){}
int main(void){
    signal(SIGTERM,stop);signal(SIGINT,stop);
    ftp_set_transfer_password("fixture-only-password");
    const uint32_t loopback=htonl(INADDR_LOOPBACK);
    const struct sockaddr_in local={.sin_family=AF_INET,.sin_port=htons(5000),.sin_addr={.s_addr=loopback}};
    int occupied=socket(AF_INET,SOCK_STREAM,0),reuse=1;
    if(occupied<0||setsockopt(occupied,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse))||
       bind(occupied,(const struct sockaddr *)&local,sizeof(local))||listen(occupied,1))return 3;
    if(ftp_init_on_ipv4(loopback)!=-1||errno!=EADDRINUSE)return 4;
    close(occupied);
    if(ftp_init_on_ipv4(loopback))return 2;
    ftp_exit();
    if(ftp_init_on_ipv4(loopback))return 5;
    const struct timespec tick={.tv_nsec=1000000};
    while(run&&ftp_loop()==LOOP_CONTINUE)nanosleep(&tick,0);
    ftp_exit();
    return 0;
}
