/* SPDX-License-Identifier: ISC */
#define _DEFAULT_SOURCE
#define MENU_REFRESH_HOST_TEST
#include <assert.h>
#include <stdbool.h>
#include <limits.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <threads.h>
#include <unistd.h>

typedef enum {ENTRY_TYPE_FOLDER, ENTRY_TYPE_FILE, ENTRY_TYPE_FILE_OTHER, ENTRY_TYPE_THEME} MenuEntryType;
typedef struct Menu menu_s;
typedef struct Entry menuEntry_s;
struct Entry {
    menu_s *menu;
    menuEntry_s *next;
    MenuEntryType type;
    char path[PATH_MAX+8], name[256];
    bool starred;
};
struct Menu {
    menuEntry_s *firstEntry, *lastEntry;
    int xPos, slideSpeed, gridTop, nEntries;
    char dirname[PATH_MAX+1];
};
static int loaded;
static bool idle = true;
static thrd_t main_thread;
static void menuEntryInit(menuEntry_s *e, MenuEntryType t) { memset(e, 0, sizeof(*e)); e->type=t; }
static void menuEntryFree(menuEntry_s *e, bool skip) { (void)e; (void)skip; }
static const char *getExtension(const char *n) { const char *p=strrchr(n,'.'); return p ? p : ""; }
static bool menuTransportIdle(void) { return idle; }
static bool menuEntryLoad(menuEntry_s *e, const char *n, bool shortcut, bool exists) {
    (void)shortcut;
    (void)exists;
    assert(thrd_equal(thrd_current(),main_thread));
    snprintf(e->name,sizeof(e->name),"%s",n);
    e->starred=true;
    ++loaded;
    return e->type != ENTRY_TYPE_FILE_OTHER;
}
static void menuEntryFileassocLoad(const char *p) { (void)p; }
enum { StrId_DefaultThemeName };
static const char *textGetString(int id) { (void)id; return "Default"; }
#include "../common/menu-list.c"

static void fixture(const char *dir, int count) {
    for (int i=0; i<count; ++i) {
        char file[PATH_MAX];
        snprintf(file,sizeof(file),"%s/app%02d.nro",dir,i);
        FILE *f=fopen(file,"wb");
        assert(f && fclose(f)==0);
    }
}
static void drain(void) {
    int state=1;
    struct timespec nap={.tv_nsec=1000000};
    for (int i=0; i<500 && state==1; ++i) {
        int before=loaded;
        state=menuRefreshPoll();
        assert(loaded-before<=3);
        if (state==1) thrd_sleep(&nap,NULL);
    }
    assert(state==0 && !menuRefreshBusy());
}
int main(void) {
    main_thread=thrd_current();
    char tmp[]="/tmp/hb-prism-scan-XXXXXX";
    assert(mkdtemp(tmp));
    assert(!menuRefreshBegin()); /* no initial list */
    assert(!menuRefreshBeginPath("relative"));
    fixture(tmp,8);
    assert(menuRefreshBeginPath(tmp));
    assert(menuGetCurrent()->nEntries==0);
    assert(!menuRefreshBeginPath(tmp));
    drain();
    assert(menuGetCurrent()->nEntries==8);
    assert(strcmp(menuGetCurrent()->lastEntry->name,"app07.nro")==0);
    fixture(tmp,12);
    assert(menuRefreshBegin());
    assert(menuGetCurrent()->nEntries==8);
    drain();
    assert(menuGetCurrent()->nEntries==12);
    assert(menuRefreshBegin());
    idle=false;
    assert(menuRefreshPoll()==-1 && !menuRefreshBusy());
    assert(!menuRefreshBegin());
    idle=true;
    assert(menuRefreshBeginPath("/nonexistent-prism-test"));
    struct timespec nap={.tv_nsec=1000000};
    int state=1;
    for(int i=0; i<500 && state==1; ++i) {state=menuRefreshPoll(); thrd_sleep(&nap,NULL);}
    assert(state==-1 && menuGetCurrent()->nEntries==12);
    assert(menuRefreshBegin());
    menuRefreshCancel();
    assert(menuGetCurrent()->nEntries==12);
    assert(chdir("/") == 0);
    for(int i=0; i<12; ++i) {
        char p[PATH_MAX];
        snprintf(p,sizeof(p),"%s/app%02d.nro",tmp,i);
        assert(unlink(p)==0);
    }
    assert(rmdir(tmp)==0);
    _menuClear(menuGetCurrent());
    puts("Prism asynchronous refresh checks passed.");
    return 0;
}
