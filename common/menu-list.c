#ifndef MENU_REFRESH_HOST_TEST
#include "common.h"
#endif
#include "menu-refresh.h"
#include <stdatomic.h>
#include <errno.h>
#ifdef __SWITCH2__
#include "../switch2/org_menu.h"
#endif

static menu_s s_menu[2];
static menu_s s_menuFileassoc[2];
static bool s_curMenu, s_curMenuFileassoc;

menu_s* menuGetCurrent(void) {
    return &s_menu[s_curMenu];
}

menu_s* menuFileassocGetCurrent(void) {
    return &s_menuFileassoc[s_curMenuFileassoc];
}

menuEntry_s* menuCreateEntry(MenuEntryType type) {
    menuEntry_s* me = (menuEntry_s*)malloc(sizeof(menuEntry_s));
    if (!me) return NULL;
    menuEntryInit(me, type);
    return me;
}

void menuDeleteEntry(menuEntry_s* me, bool skip_icongfx) {
    menuEntryFree(me, skip_icongfx);
    free(me);
}

static void _menuAddEntry(menu_s *m, menuEntry_s* me) {
    me->menu = m;
    if (m->lastEntry)
    {
        m->lastEntry->next = me;
        m->lastEntry = me;
    } else
    {
        m->firstEntry = me;
        m->lastEntry = me;
    }
    m->xPos = 0;
    m->slideSpeed = 0;
    m->gridTop = 0;
    m->nEntries ++;
}

static void menuAddEntry(menuEntry_s* me) {
    _menuAddEntry(&s_menu[!s_curMenu], me);
}

void menuFileassocAddEntry(menuEntry_s* me) {
    _menuAddEntry(&s_menuFileassoc[!s_curMenuFileassoc], me);
}

static void menuAddEntryToFront(menuEntry_s* me) {
    menu_s* m = &s_menu[!s_curMenu];
    me->menu = m;
    if (m->lastEntry)
    {
        me->next = m->firstEntry;
        m->firstEntry = me;
    } else
    {
        m->firstEntry = me;
        m->lastEntry = me;
    }
    m->xPos = 0;
    m->slideSpeed = 0;
    m->gridTop = 0;
    m->nEntries ++;
}

static void _menuClear(menu_s* m) {
    menuEntry_s *cur, *next;
    for (cur = m->firstEntry; cur; cur = next)
    {
        next = cur->next;
        menuDeleteEntry(cur, 0);
    }
    memset(m, 0, sizeof(*m));
}

static void menuClear(void) {
    _menuClear(&s_menu[!s_curMenu]);
}

static void menuFileassocClear(void) {
    _menuClear(&s_menuFileassoc[!s_curMenuFileassoc]);
}

static int menuEntryCmp(const void *p1, const void *p2) {
    const menuEntry_s* lhs = *(menuEntry_s**)p1;
    const menuEntry_s* rhs = *(menuEntry_s**)p2;

    bool lhs_folder = lhs->type == ENTRY_TYPE_FOLDER;
    bool rhs_folder = rhs->type == ENTRY_TYPE_FOLDER;
    if (lhs_folder != rhs_folder) return lhs_folder ? -1 : 1;
    int by_name = strcasecmp(lhs->name, rhs->name);
    return by_name ? by_name : strcmp(lhs->path, rhs->path);
}

static void menuSort(void) {
    int i;
    menu_s* m = &s_menu[!s_curMenu];
    int nEntries = m->nEntries;
    if (nEntries==0) return;
    int nEntriesStar = 0, nEntriesNoStar = 0;

    menuEntry_s** list = (menuEntry_s**)calloc(nEntries, sizeof(menuEntry_s*));
    if(list == NULL) return;
    menuEntry_s** listStar = (menuEntry_s**)calloc(nEntries, sizeof(menuEntry_s*));
    if(listStar == NULL) {
        free(list);
        return;
    }

    menuEntry_s* p = m->firstEntry;
    for(i = 0; i < nEntries; ++i) {
        if (p->starred)
            listStar[nEntriesStar++] = p;
        else
            list[nEntriesNoStar++] = p;
        p = p->next;
    }

    qsort(listStar, nEntriesStar, sizeof(menuEntry_s*), menuEntryCmp);
    qsort(list, nEntriesNoStar, sizeof(menuEntry_s*), menuEntryCmp);

    menuEntry_s** pp = &m->firstEntry;
    for(i = 0; i < nEntriesStar; ++i) {
        *pp = listStar[i];
        pp = &(*pp)->next;
    }
    for(i = 0; i < nEntriesNoStar; ++i) {
        *pp = list[i];
        pp = &(*pp)->next;
    }
    m->lastEntry = nEntriesNoStar ? list[nEntriesNoStar-1] : listStar[nEntriesStar-1];
    *pp = NULL;

    free(list);
    free(listStar);
}

void menuReorder (void) {
    menuRefreshCancel();
    s_curMenu = !s_curMenu;
    menuSort();
    s_curMenu = !s_curMenu;
    menuClear();
}

int menuScan(const char* target) {
    /* target may point into the live menu but never into refresh scratch. */
    menuRefreshCancel();
    int pos;
    char dirsep[8];

    if (chdir(target) < 0) return 1;
    if (getcwd(s_menu[!s_curMenu].dirname, PATH_MAX+1) == NULL)
        return 1;

    memset(dirsep, 0, sizeof(dirsep));
    dirsep[0] = '/';

    //While cwd will not have '/' at the end normally, it will have it when cwd is the root dir ("sdmc:/"). Don't add '/' to the path below when it's already present.
    pos = strlen(s_menu[!s_curMenu].dirname);
    if (pos > 0) {
        if (s_menu[!s_curMenu].dirname[pos-1] == '/') dirsep[0] = 0;
    }

    DIR* dir;
    struct dirent* dp;
    char tmp_path[PATH_MAX+1];
    dir = opendir(s_menu[!s_curMenu].dirname);
    if (!dir) return 2;

    while ((dp = readdir(dir)))
    {
        menuEntry_s* me = NULL;
        bool shortcut = false;
        if (dp->d_name[0]=='.')
            continue;

        bool entrytype=0;

        memset(tmp_path, 0, sizeof(tmp_path));
        snprintf(tmp_path, sizeof(tmp_path)-1, "%s%s%s", s_menu[!s_curMenu].dirname, dirsep, dp->d_name);

        #ifdef _DIRENT_HAVE_D_TYPE
        if (dp->d_type == DT_UNKNOWN)
            continue;
        entrytype = dp->d_type != DT_REG;
        #else
        struct stat tmpstat;

        if(stat(tmp_path, &tmpstat)==-1)
            continue;

        entrytype = (tmpstat.st_mode & S_IFMT) != S_IFREG;
        #endif

        if (entrytype)
            me = menuCreateEntry(ENTRY_TYPE_FOLDER);
        else
        {
            const char* ext = getExtension(dp->d_name);
            if (strcasecmp(ext, ".nro")==0/* || (shortcut = strcasecmp(ext, ".xml")==0)*/)
                me = menuCreateEntry(ENTRY_TYPE_FILE);

            if (!me)
                me = menuCreateEntry(ENTRY_TYPE_FILE_OTHER);
        }

        if (!me)
            continue;

        strncpy(me->path, tmp_path, sizeof(me->path)-1);
        me->path[sizeof(me->path)-1] = 0;

        if (menuEntryLoad(me, dp->d_name, shortcut, true))
            menuAddEntry(me);
        else
            menuDeleteEntry(me, 0);
    }

    closedir(dir);
    menuSort();

    // Swap the menu and clear the previous menu
    s_curMenu = !s_curMenu;
    menuClear();
#ifdef __SWITCH2__
    menuOrgInvalidate();
#endif
    return 0;
}

int themeMenuScan(const char* target) {
    menuRefreshCancel();
    menuClear();
    if (chdir(target) < 0) return 1;
    if (getcwd(s_menu[!s_curMenu].dirname, PATH_MAX+1) == NULL)
        return 1;
    DIR* dir;
    struct dirent* dp;
    char tmp_path[PATH_MAX+1];
    dir = opendir(s_menu[!s_curMenu].dirname);
    if (!dir) return 2;

    while ((dp = readdir(dir)))
    {
        menuEntry_s* me = NULL;

        bool shortcut = false;
        if (dp->d_name[0]=='.')
            continue;

        memset(tmp_path, 0, sizeof(tmp_path));
        snprintf(tmp_path, sizeof(tmp_path)-1, "%s/%s", s_menu[!s_curMenu].dirname, dp->d_name);

        bool entrytype=0;

        #ifdef _DIRENT_HAVE_D_TYPE
        if (dp->d_type == DT_UNKNOWN)
            continue;
        entrytype = dp->d_type != DT_REG;
        #else
        struct stat tmpstat;

        if(stat(tmp_path, &tmpstat)==-1)
            continue;

        entrytype = (tmpstat.st_mode & S_IFMT) != S_IFREG;
        #endif

        const char* ext = getExtension(dp->d_name);
        if (entrytype || strcasecmp(ext, ".cfg")==0 || strcasecmp(ext, ".romfs")==0 || strcasecmp(ext, ".zip")==0)
            me = menuCreateEntry(ENTRY_TYPE_THEME);

        if (!me)
            continue;

        strncpy(me->path, tmp_path, sizeof(me->path)-1);
        me->path[sizeof(me->path)-1] = 0;
        if (menuEntryLoad(me, dp->d_name, shortcut, true))
            menuAddEntry(me);
        else
            menuDeleteEntry(me, 0);
    }

    closedir(dir);
    menuSort();

    menuEntry_s* me = menuCreateEntry(ENTRY_TYPE_THEME);

    if(me) {
        if(menuEntryLoad(me, textGetString(StrId_DefaultThemeName), false, false))//Create Default theme Menu Entry
            menuAddEntryToFront(me);
        else
            menuDeleteEntry(me, 0);
    }
    // Swap the menu and clear the previous menu
    s_curMenu = !s_curMenu;
    menuClear();
#ifdef __SWITCH2__
    menuOrgInvalidate();
#endif
    return 0;
}

int menuFileassocScan(const char* target) {
    menuRefreshCancel();
    menuFileassocClear();
    if (chdir(target) < 0) return 1;
    if (getcwd(s_menuFileassoc[!s_curMenuFileassoc].dirname, PATH_MAX+1) == NULL)
        return 1;
    DIR* dir;
    struct dirent* dp;
    char tmp_path[PATH_MAX+1];
    dir = opendir(s_menuFileassoc[!s_curMenuFileassoc].dirname);
    if (!dir) return 2;

    while ((dp = readdir(dir)))
    {
        if (dp->d_name[0]=='.')
            continue;

        memset(tmp_path, 0, sizeof(tmp_path));
        snprintf(tmp_path, sizeof(tmp_path)-1, "%s/%s", s_menuFileassoc[!s_curMenuFileassoc].dirname, dp->d_name);

        const char* ext = getExtension(dp->d_name);
        if (strcasecmp(ext, ".cfg")!=0)
            continue;

        menuEntryFileassocLoad(tmp_path);
    }

    closedir(dir);

    // Swap the menu and clear the previous menu
    s_curMenuFileassoc = !s_curMenuFileassoc;
    menuFileassocClear();
    return 0;
}

/* Only inventory runs off-main. libconfig/PhysFS, theme layout, icon buffers
 * and devkit graphics aliases are consumed exclusively on the main thread. */
enum { REFRESH_SCAN_MAX = 4096, REFRESH_LOAD_BATCH = 3 };
typedef struct {
    char *name;
    bool folder;
} RefreshRecord;
static struct {
    thrd_t thread;
    bool busy;
    bool joined;
    bool failed;
    atomic_bool done;
    atomic_bool cancel;
    char dirname[PATH_MAX+1];
    RefreshRecord records[REFRESH_SCAN_MAX];
    size_t count, next;
} s_refresh;

static bool refreshPath(char *out, size_t size, const char *name) {
    size_t n = strlen(s_refresh.dirname);
    int len = snprintf(out, size, "%s%s%s", s_refresh.dirname,
        n && s_refresh.dirname[n-1] == '/' ? "" : "/", name);
    return len >= 0 && (size_t)len < size;
}

static int refreshInventory(void *unused) {
    (void)unused;
    DIR *dir = opendir(s_refresh.dirname);
    if (!dir) s_refresh.failed = true;
    if (dir) {
        while (!atomic_load_explicit(&s_refresh.cancel, memory_order_relaxed)) {
            errno = 0;
            struct dirent *entry = readdir(dir);
            if (!entry) {
                if (errno) s_refresh.failed = true;
                break;
            }
            if (entry->d_name[0] == '.') continue;
            bool folder;
#ifdef _DIRENT_HAVE_D_TYPE
            if (entry->d_type == DT_UNKNOWN) continue; /* same as menuScan */
            folder = entry->d_type != DT_REG;
#else
            char path[PATH_MAX+1];
            struct stat st;
            if (!refreshPath(path, sizeof(path), entry->d_name) || stat(path, &st) != 0) continue;
            folder = !S_ISREG(st.st_mode);
#endif
            if (s_refresh.count == REFRESH_SCAN_MAX) {
                s_refresh.failed = true;
                break;
            }
            size_t len = strlen(entry->d_name);
            char *name = malloc(len + 1);
            if (!name) {
                s_refresh.failed = true;
                break;
            }
            memcpy(name, entry->d_name, len + 1);
            s_refresh.records[s_refresh.count++] = (RefreshRecord){name, folder};
        }
        closedir(dir);
    }
    atomic_store_explicit(&s_refresh.done, true, memory_order_release);
    return 0;
}

bool menuRefreshBegin(void) {
    return menuRefreshBeginPath(menuGetCurrent()->dirname);
}

bool menuRefreshBeginPath(const char *current) {
    if (s_refresh.busy || !menuTransportIdle()) return false;
    if (!current || !*current || strlen(current) >= sizeof(s_refresh.dirname)) return false;
    /* Relative paths would resolve against a process cwd shared by all threads. */
    const char *colon = strchr(current, ':');
    if (*current != '/' && (!colon || colon[1] != '/')) return false;
    snprintf(s_refresh.dirname, sizeof(s_refresh.dirname), "%s", current);
    menuClear();
    s_refresh.count = s_refresh.next = 0;
    s_refresh.failed = s_refresh.joined = false;
    atomic_store(&s_refresh.cancel, false);
    atomic_store(&s_refresh.done, false);
    if (thrd_create(&s_refresh.thread, refreshInventory, NULL) != thrd_success) return false;
    s_refresh.busy = true;
    return true;
}

bool menuRefreshBusy(void) {
    return s_refresh.busy;
}

static void refreshCleanup(void) {
    for (size_t i = 0; i < s_refresh.count; ++i) {
        free(s_refresh.records[i].name);
        s_refresh.records[i].name = NULL;
    }
    s_refresh.busy = false;
    s_refresh.count = s_refresh.next = 0;
}

void menuRefreshCancel(void) {
    if (!s_refresh.busy) return;
    if (!s_refresh.joined) {
        int result;
        atomic_store(&s_refresh.cancel, true);
        thrd_join(s_refresh.thread, &result);
    }
    menuClear();
    refreshCleanup();
}

int menuRefreshPoll(void) {
    if (!s_refresh.busy) return 0;
    if (!menuTransportIdle()) {
        menuRefreshCancel();
        return -1;
    }
    if (!s_refresh.joined) {
        if (!atomic_load_explicit(&s_refresh.done, memory_order_acquire)) return 1;
        int result;
        thrd_join(s_refresh.thread, &result);
        s_refresh.joined = true;
        if (s_refresh.failed) {
            menuRefreshCancel();
            return -1;
        }
    }

    for (size_t i = 0; i < REFRESH_LOAD_BATCH && s_refresh.next < s_refresh.count; ++i) {
        const RefreshRecord *record = &s_refresh.records[s_refresh.next++];
        MenuEntryType type = record->folder ? ENTRY_TYPE_FOLDER :
            (strcasecmp(getExtension(record->name), ".nro")==0 ? ENTRY_TYPE_FILE : ENTRY_TYPE_FILE_OTHER);
        menuEntry_s *entry = menuCreateEntry(type);
        if (!entry) {
            menuRefreshCancel();
            return -1;
        }
        if (refreshPath(entry->path, sizeof(entry->path), record->name) &&
                menuEntryLoad(entry, record->name, false, true)) menuAddEntry(entry);
        else menuDeleteEntry(entry, false);
    }
    if (s_refresh.next < s_refresh.count) return 1;

    menu_s *next = &s_menu[!s_curMenu];
    if (chdir(s_refresh.dirname) != 0) {
        menuRefreshCancel();
        return -1;
    }
    snprintf(next->dirname, sizeof(next->dirname), "%s", s_refresh.dirname);
    menuSort();
    s_curMenu = !s_curMenu;
    menuClear();
    refreshCleanup();
#ifdef __SWITCH2__
    menuOrgInvalidate();
#endif
    return 0;
}
