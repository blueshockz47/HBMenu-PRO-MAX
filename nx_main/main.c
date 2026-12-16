#include <switch.h>


#include <string.h>
#include <stdio.h>
#include <physfs.h>

#include "../common/common.h"
#ifdef __SWITCH2__
#include "../switch2/liquid_glass.h"
#include "../switch2/org_menu.h"
#include "../switch2/transfer.h"
#ifdef HB_PRISM_V2
#include "../switch2/prism_ui.h"
#include "../common/menu-refresh.h"
bool menuPrismFrame(void);
bool menuPrismInputPending(void);
#endif
#endif
#include "nx_graphics.h"
#include "nx_touch.h"

#ifdef __SWITCH2__
#include <switch2/runtime/dynlink.h>

// The string that explains a program's load result, or StrId_Max for a
// result without one. The loader writes the details, such as a missing
// library's name, to sdmc:/kaihen/nro-cleanup.txt.
static StrId loadResultExplanation(Result result) {
    switch (result) {
    case DYNLINK_RESULT_NOT_LINKED:         return StrId_LoadResult_NotLinked;
    case DYNLINK_RESULT_LIBRARY_NOT_FOUND:  return StrId_LoadResult_LibraryNotFound;
    case DYNLINK_RESULT_LIBRARY_NOT_LOADED: return StrId_LoadResult_LibraryNotLoaded;
    case DYNLINK_RESULT_UNDEFINED_SYMBOL:   return StrId_LoadResult_UndefinedSymbol;
    case DYNLINK_RESULT_BAD_RELOCATION:     return StrId_LoadResult_BadRelocation;
    case DYNLINK_RESULT_PRELOAD_NOT_LOADED: return StrId_LoadResult_PreloadNotLoaded;
    case DYNLINK_RESULT_NO_RUNTIME_LIBRARY: return StrId_LoadResult_NoRuntimeLibrary;
    default:                                return StrId_Max;
    }
}
#endif

// Define the desired framebuffer resolution (here we set it to 720p).
#ifdef __SWITCH2__
// Switch 2 draws at the window's size, which follows the console's default
// resolution (switch2/ouncevk_platform.c); graphicsInit does not use these.
#define FB_WIDTH  1920
#define FB_HEIGHT 1080
#else
#define FB_WIDTH  1280
#define FB_HEIGHT 720
#endif

uint8_t* g_framebuf;
u32 g_framebuf_width;

PadState g_pad;
PadRepeater g_pad_repeater;

bool menuUpdateErrorScreen(void);

#ifdef PERF_LOG
u64 g_tickdiff_frame=0;
#endif

#ifdef ENABLE_AUDIO
void audio_initialize(void);
void audio_exit(void);
#endif

extern u32 __nx_applet_exit_mode;

int main(int argc, char **argv)
{
    bool error_screen=0;
    Result lastret=0;
    Result rc=0;
    char msg[768];
    char errormsg[256];//Can't use StrId for these error messages since it would be unavailable if textInit fails.

    #ifdef PERF_LOG
    u64 start_tick=0;
    #endif

    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&g_pad);
    padRepeaterInitialize(&g_pad_repeater, 20, 10);
    hidSetNpadHandheldActivationMode(HidNpadHandheldActivationMode_Single);
    touchInit();

    memset(errormsg, 0, sizeof(errormsg));

    appletLockExit();
    appletSetScreenShotPermission(AppletScreenShotPermission_Enable);

    ColorSetId theme = ColorSetId_Light;
    rc = setsysInitialize();
    if (R_SUCCEEDED(rc)) {
        setsysGetColorSetId(&theme);
        setsysExit();
    }

    if (R_SUCCEEDED(rc)) {
        rc = textInit();
        if (R_FAILED(rc)) {
            snprintf(errormsg, sizeof(errormsg)-1, "Error: textInit() failed: 2%03d-%04d", R_MODULE(rc), R_DESCRIPTION(rc));
        }
    }

    if (R_SUCCEEDED(rc)) {
        menuStartupPath();
#ifdef __SWITCH2__
        #ifdef HB_PRISM_V2
        prismUiInit();
#else
        glassPaletteLoad();
#endif
#endif
    }

    if (R_SUCCEEDED(rc)) {
        if (!PHYSFS_init(argv[0])) {
            rc = 1;
            snprintf(errormsg, sizeof(errormsg)-1, "Error: PHYSFS_init() failed: %s", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        }
    }

    if (R_SUCCEEDED(rc)) {
        rc = assetsInit();
        if (R_FAILED(rc)) {
            snprintf(errormsg, sizeof(errormsg)-1, "Error: assetsInit() failed: 2%03d-%04d", R_MODULE(rc), R_DESCRIPTION(rc));
        }
    }

    if (R_SUCCEEDED(rc)) themeStartup((ThemePreset)theme);

    if (R_SUCCEEDED(rc)) powerInit();

    if (R_SUCCEEDED(rc)) {
        rc = netloaderInit();
        if (R_FAILED(rc)) {
            snprintf(errormsg, sizeof(errormsg)-1, "Error: netloaderInit() failed: 2%03d-%04d", R_MODULE(rc), R_DESCRIPTION(rc));
        }
    }

    if (R_SUCCEEDED(rc) && !workerInit()) {
        rc = 1;
        snprintf(errormsg, sizeof(errormsg)-1, "Error: workerInit() failed.");
    }

    if (R_SUCCEEDED(rc) && !statusInit()) {
        rc = 1;
        snprintf(errormsg, sizeof(errormsg)-1, "Error: statusInit() failed.");
    }

    if (R_SUCCEEDED(rc)) menuStartup();

    if (R_SUCCEEDED(rc)) {
        if (!launchInit()) {
            rc = 2;
            snprintf(errormsg, sizeof(errormsg)-1, "Error: launchInit() failed.");
        }
    }

    if (R_SUCCEEDED(rc) && !fontInitialize()) {
        rc = 3;
        snprintf(errormsg, sizeof(errormsg)-1, "Error: fontInitialize() failed.");
    }

    #ifdef ENABLE_AUDIO
    if (R_SUCCEEDED(rc)) audio_initialize();
    #endif

    if (R_SUCCEEDED(rc)) {
        lastret = envGetLastLoadResult();

        if (R_FAILED(lastret)) {
            memset(msg, 0, sizeof(msg));
            snprintf(msg, sizeof(msg)-1, "%s\n2%03d-%04d", textGetString(StrId_LastLoadResult), R_MODULE(lastret), R_DESCRIPTION(lastret));

            #ifdef __SWITCH2__
            const StrId explanation = loadResultExplanation(lastret);
            if (explanation != StrId_Max) {
                const size_t used = strlen(msg);
                snprintf(msg + used, sizeof(msg) - 1 - used, "\n\n%s\nDetails: sdmc:/kaihen/nro-cleanup.txt", textGetString(explanation));
                // The box draws no text at all if the text does not fit.
                menuCreateMsgBox(900, 420, msg);
            }
            else
            #endif
            menuCreateMsgBox(780, 300, msg);
        }
    }

    if (errormsg[0]) error_screen = 1;

    if (!error_screen) {
        graphicsInit(FB_WIDTH, FB_HEIGHT);
    }
    else {
        consoleInit(NULL);
        printf("%s\n", errormsg);
#ifdef __SWITCH2__
        printf("Press the B button to exit.\n");
#else
        printf("Press the + button to exit.\n");
#endif
    }

    while (appletMainLoop())
    {
        // Scan the gamepad. This should be done once for each frame
        padUpdate(&g_pad);
        padRepeaterUpdate(&g_pad_repeater, padGetButtons(&g_pad) & (
            HidNpadButton_AnyLeft | HidNpadButton_AnyUp | HidNpadButton_AnyRight | HidNpadButton_AnyDown | HidNpadButton_ZL | HidNpadButton_ZR
        ));

        if (!error_screen) {
            if (!uiUpdate()) break;
            g_framebuf = graphicsFrameBegin(&g_framebuf_width);
            #ifdef PERF_LOG
            start_tick = armGetSystemTick();
            #endif
            #ifndef __SWITCH2__ // Switch 2 clears in the GPU render pass
            memset(g_framebuf, 237, g_framebuf_width * FB_HEIGHT);
            #endif
            menuLoop();
        }
        else {
            if (menuUpdateErrorScreen()) break;
        }

        if (!error_screen) {
            graphicsFrameEnd();


            #ifdef PERF_LOG
            g_tickdiff_frame = armGetSystemTick() - start_tick;
            #endif
        }
        else {
            consoleUpdate(NULL);
        }
    }

#ifdef HB_PRISM_V2
    menuRefreshCancel();
    prismUiShutdown();
#endif
    if (!error_screen) {
        graphicsExit();
    }
    else {
        consoleExit(NULL);
        __nx_applet_exit_mode = 1;
    }

    #ifdef ENABLE_AUDIO
    audio_exit();
    #endif

    fontExit();
#ifdef __SWITCH2__
    hbTransferShutdown();
#endif
    launchExit();
    netloaderSignalExit();
    statusExit();
    workerExit();
    netloaderExit();
    powerExit();
    assetsExit();
    PHYSFS_deinit();

    appletUnlockExit();

    return 0;
}

u64 menuGetKeysDown(void) {
    u64 keys = padGetButtonsDown(&g_pad);
    keys |= padRepeaterGetButtons(&g_pad_repeater);
    return keys;
}

//This is implemented here due to the hid code.
#ifdef __SWITCH2__
#include "../switch2/glass_grid.h"
#include "../switch2/org_menu.h"
#endif
bool menuUpdate(void) {
    bool exitflag = 0;
    menu_s* menu = menuGetCurrent();
    u64 down = menuGetKeysDown();
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListTiles];
    int entries_count = layoutobj->posEnd[0];

#ifdef HB_PRISM_V2
    if(menuPrismFrame())return false;
    menu=menuGetCurrent();
    if(prismUiModal()){
        handleTouch(menu);
        if(!prismUiModal())return false;
        if(down&HidNpadButton_B)prismUiInput(menu,PRISM_INPUT_BACK);
        else if(down&HidNpadButton_A)prismUiInput(menu,PRISM_INPUT_OK);
        else if(down&HidNpadButton_AnyUp)prismUiInput(menu,PRISM_INPUT_UP);
        else if(down&HidNpadButton_AnyDown)prismUiInput(menu,PRISM_INPUT_DOWN);
        else if(down&HidNpadButton_AnyLeft)prismUiInput(menu,PRISM_INPUT_LEFT);
        else if(down&HidNpadButton_AnyRight)prismUiInput(menu,PRISM_INPUT_RIGHT);
        return false;
    }
#endif
#ifdef __SWITCH2__
    if(padGetButtonsDown(&g_pad)&HidNpadButton_Plus){
        menuOpenFtpShortcut();
        return false;
    }
    if(hbTransferShowing()){
        handleTouch(menu);
        if(hbTransferShowing()){
            if(down&HidNpadButton_A)hbTransferInput(HB_TRANSFER_ACTIVATE);
            else if(down&HidNpadButton_B)hbTransferInput(HB_TRANSFER_BACK);
            else if(down&HidNpadButton_Y)hbTransferInput(HB_TRANSFER_CANCEL);
        }
        return exitflag;
    }
    if (menuUseGlassGrid() && menuStartIsOpen()) {
        handleTouch(menu);
        if(!menuStartIsOpen())return exitflag;
        const u64 triggers=HidNpadButton_ZL|HidNpadButton_ZR;
        if(((padGetButtons(&g_pad)&triggers)==triggers)&&(padGetButtonsDown(&g_pad)&triggers))
            menuStartInput(menu,START_CANCEL);
        else if(down&HidNpadButton_B)menuStartInput(menu,START_CANCEL);
        else if(down&HidNpadButton_A)menuStartInput(menu,START_ACCEPT);
        else if(down&HidNpadButton_AnyUp)menuStartInput(menu,START_UP);
        else if(down&HidNpadButton_AnyDown)menuStartInput(menu,START_DOWN);
        else if(down&HidNpadButton_AnyLeft)menuStartInput(menu,START_LEFT);
        else if(down&HidNpadButton_AnyRight)menuStartInput(menu,START_RIGHT);
        return exitflag;
    }
    if (menuUseGlassGrid() && menuOrgPickerOpen()) {
        handleTouch(menu);
        if(!menuOrgPickerOpen())return exitflag;
        if(down&HidNpadButton_B)menuOrgPickerInput(menu,ORG_CANCEL);
        else if(down&HidNpadButton_A)menuOrgPickerInput(menu,ORG_ACCEPT);
        else if(down&HidNpadButton_AnyUp)menuOrgPickerInput(menu,ORG_UP);
        else if(down&HidNpadButton_AnyDown)menuOrgPickerInput(menu,ORG_DOWN);
        return exitflag;
    }
#endif
    handleTouch(menu);
#ifdef HB_PRISM_V2
    if(menuPrismInputPending()||menuGetCurrent()!=menu||prismUiModal())return exitflag;
#endif

#ifdef __SWITCH2__
    if(menuUseGlassGrid()&&(menuOrgPickerOpen()||menuStartIsOpen()))return exitflag;
    if(menuUseGlassGrid() && !menuIsMsgBoxOpen()){
        const u64 triggers=HidNpadButton_ZL|HidNpadButton_ZR;
        if(((padGetButtons(&g_pad)&triggers)==triggers)&&(padGetButtonsDown(&g_pad)&triggers)){
            menuStartToggle();return exitflag;
        }
        const u64 bumpers=HidNpadButton_L|HidNpadButton_R;
        if((padGetButtons(&g_pad)&bumpers)==bumpers && (down&bumpers)){
            #ifdef HB_PRISM_V2
            prismUiCycleTheme();
#else
            glassPaletteCycle();
#endif
            return exitflag;
        }
        if(down&HidNpadButton_StickL){menuOrgToggleFolders(menu);return exitflag;}
        if(down&HidNpadButton_StickR){
#ifdef HB_PRISM_V2
            prismUiCycleLayout(menu);
#else
            menuOrgOpenPicker(menu);
#endif
            return exitflag;
        }
#ifdef HB_PRISM_V2
        if((padGetButtons(&g_pad)&HidNpadButton_ZL)&&(down&HidNpadButton_X)){
            prismUiOpenApp(menu);return exitflag;
        }
        if(down&HidNpadButton_Minus){prismUiFind(menu);return exitflag;}
#endif
        if(down&HidNpadButton_L){menuOrgTabStep(menu,-1);return exitflag;}
        if(down&HidNpadButton_R){menuOrgTabStep(menu,+1);return exitflag;}
    }
#endif

    // A confirmation box takes only its two choices on Switch 2.
    if (menuIsConfirmMsgBoxOpen())
    {
        if (down & HidNpadButton_A)
            menuHandleAButton();
        else if (down & HidNpadButton_B)
            launchMenuBackTask();
#ifndef __SWITCH2__
        else if (down & HidNpadButton_Plus)
            exitflag = 1;
#endif
        return exitflag;
    }

#ifdef HB_PRISM_V2
    if(down&(HidNpadButton_X|HidNpadButton_A))prismUiAudioClick((down&HidNpadButton_A)!=0);
#endif
    if (down & HidNpadButton_Y)
    {
        launchMenuNetloaderTask();
    }
    else if (down & HidNpadButton_X)
    {
        menuHandleXButton();
    }
    else if (down & HidNpadButton_A)
    {
        menuHandleAButton();
    }
    else if (down & HidNpadButton_B)
    {
        launchMenuBackTask();
    }
    else if(down & HidNpadButton_Minus){
        if(!menuUseGlassGrid())themeMenuStartup();
    }
#ifndef __SWITCH2__
    else if (down & HidNpadButton_Plus)
    {
        exitflag = 1;
    }
#endif
    else
    {
#ifdef __SWITCH2__
        if (menuUseGlassGrid()) {
            int n=menuGridCount(menu);
            if(!n||menuIsMsgBoxOpen())return exitflag;
            int dx=0,dy=0;
#ifdef HB_PRISM_V2
            const PrismLayout plan=prismUiLayout();
            const int pageRows=plan.rows;
#else
            const int pageRows=GRID_ROWS;
#endif
            if(down&HidNpadButton_ZL)dy=-pageRows;
            else if(down&HidNpadButton_ZR)dy=pageRows;
            else if(down&HidNpadButton_AnyUp)dy=-1;
            else if(down&HidNpadButton_AnyDown)dy=1;
            else if(down&HidNpadButton_AnyLeft)dx=-1;
            else if(down&HidNpadButton_AnyRight)dx=1;
            #ifdef HB_PRISM_V2
            const int old=menu->curEntry;
            menu->curEntry=prismLayoutMove(&plan,n,old,dx,dy);
            menu->gridTop=prismLayoutReveal(&plan,n,menu->curEntry,menu->gridTop);
            if(old!=menu->curEntry)prismUiAudioClick(false);
#else
            menu->curEntry=gridMove(n,menu->curEntry,dx,dy);
            menu->gridTop=gridReveal(n,menu->curEntry,menu->gridTop);
#endif
            return exitflag;
        }
#endif
        if(menu->nEntries<=0)return exitflag;
        int move = 0;

        if (down & HidNpadButton_AnyLeft) move--;
        if (down & HidNpadButton_AnyRight) move++;
        if (down & (HidNpadButton_AnyDown | HidNpadButton_ZL)) move-=entries_count;
        if (down & (HidNpadButton_AnyUp | HidNpadButton_ZR)) move+=entries_count;

        int newEntry = menu->curEntry + move;
        if (newEntry < 0) newEntry = 0;
        if (newEntry >= menu->nEntries) newEntry = menu->nEntries-1;
        menu->curEntry = newEntry;
    }

    return exitflag;
}

bool menuUpdateErrorScreen(void) {
    bool exitflag = 0;
    u64 down = menuGetKeysDown();

#ifdef __SWITCH2__
    if (down & HidNpadButton_B)
#else
    if (down & HidNpadButton_Plus)
#endif
    {
        exitflag = 1;
    }

    return exitflag;
}
