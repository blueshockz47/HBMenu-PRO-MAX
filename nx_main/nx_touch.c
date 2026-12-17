#include "nx_touch.h"
#ifdef __SWITCH2__
#include "../switch2/glass_grid.h"
#include "../switch2/footer_layout.h"
#include "../switch2/transfer.h"
#include "../switch2/org_menu.h"
#ifdef HB_PRISM_V2
#include "../switch2/prism_ui.h"
#include "../switch2/prism_chrome.h"
#endif
#endif

#define TAP_MOVEMENT_GAP 20
#define VERTICAL_SWIPE_HORIZONTAL_PLAY 250
#define VERTICAL_SWIPE_MINIMUM_DISTANCE 300
#define HORIZONTAL_SWIPE_VERTICAL_PLAY 250
#define HORIZONTAL_SWIPE_MINIMUM_DISTANCE 300

#define distance(x1, y1, x2, y2) (int) sqrt(((x2 - x1) * (x2 - x1)) + ((y2 - y1) * (y2 - y1)))

struct touchInfo_s touchInfo;
#ifdef __SWITCH2__
static menu_s *gridTouchList;
static bool gridGesture, gridTouchCancelled;
static bool org_finger, org_tap, start_finger, transfer_finger;
static int org_x,org_y;
#ifdef HB_PRISM_V2
static bool prism_finger;
static PrismLayoutMode tap_mode;
#endif
#endif

void touchInit(void) {
    touchInfo.gestureInProgress = false;
    touchInfo.isTap = true;
    touchInfo.initMenuXPos = 0;
    touchInfo.initMenuIndex = 0;
    touchInfo.lastSlideSpeed = 0;
    hidInitializeTouchScreen();
}

void handleTappingOnApp(menu_s* menu, int px) {
    int i = 0;
    menuEntry_s *me = NULL;
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuList];

    for (me = menu->firstEntry, i = 0; me; me = me->next, i ++) {
        int entry_start_x = layoutobj->posStart[0] + i * layoutobj->posEnd[0];

        int screen_width = 1280;
        if (entry_start_x >= (screen_width - menu->xPos))
            break;

        if (px >= (entry_start_x + menu->xPos) && px <= (entry_start_x + menu->xPos) + layoutobj->size[0]) {
            launchMenuEntryTask(me);
            break;
        }
    }
}

void handleTappingOnOpenLaunch(menu_s* menu) {
    if (menuUseGlassGrid()) { menuHandleAButton(); return; }
    if (menu->nEntries > 0)
    {
        int i;
        menuEntry_s* me;
        for (i = 0, me = menu->firstEntry; i != menu->curEntry; i ++, me = me->next);
        launchMenuEntryTask(me);
    }
}

static inline bool checkInsideTextLayoutObject(ThemeLayoutId id, int x, int y) {
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[id];
    if (!layoutobj->visible) return false;

    return x > layoutobj->posFinal[0] && x < layoutobj->posFinal[0]+(layoutobj->touchSize[0] ? layoutobj->touchSize[0] : layoutobj->textSize[0]) && y > layoutobj->posFinal[1]-layoutobj->touchSize[1] && y < layoutobj->posFinal[1];
}

void handleTouch(menu_s* menu) {
    ThemeLayoutObject *layoutobj = NULL;
    HidTouchScreenState touch = {0};
    hidGetTouchScreenStates(&touch, 1);

#ifdef __SWITCH2__
    if(menuOrgPickerOpen() || menuStartIsOpen() || hbTransferShowing() || org_finger
#ifdef HB_PRISM_V2
       || prismUiModal()
#endif
      ){
        touchInfo.gestureInProgress=false;
        if(!org_finger&&touch.count==1){
            org_finger=org_tap=true;start_finger=menuStartIsOpen();transfer_finger=hbTransferShowing();org_x=touch.touches[0].x;org_y=touch.touches[0].y;
#ifdef HB_PRISM_V2
            prism_finger=prismUiModal();
#endif
        }else if(org_finger&&touch.count){
            if(touch.count!=1||abs((int)touch.touches[0].x-org_x)>TAP_MOVEMENT_GAP||
               abs((int)touch.touches[0].y-org_y)>TAP_MOVEMENT_GAP)org_tap=false;
        }else if(org_finger){
            if(org_tap){
                if(transfer_finger&&hbTransferShowing())hbTransferTouch(org_x,org_y);
                else if(start_finger&&menuStartIsOpen())menuStartTouch(menu,org_x,org_y);
                #ifdef HB_PRISM_V2
                else if(prism_finger&&prismUiModal())prismUiTap(menu,org_x,org_y);
#endif
                else if(!start_finger&&menuOrgPickerOpen())menuOrgPickerTap(menu,org_x,org_y);
            }
            org_finger=false;
        }
        return;
    }
#endif
    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListTiles];
    int entries_count = layoutobj->posEnd[0];
    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuList];

    // On touch start.
    if (touch.count == 1 && !touchInfo.gestureInProgress) {
        touchInfo.gestureInProgress = true;
        touchInfo.firstTouch = touch.touches[0];
        touchInfo.prevTouch = touch.touches[0];
        touchInfo.isTap = true;
        touchInfo.initMenuXPos = menu->xPos;
        touchInfo.initMenuIndex = menu->curEntry;
        touchInfo.lastSlideSpeed = 0;
        menu->slideSpeed = 0;
#ifdef __SWITCH2__
        gridTouchList=menu;
        gridTouchCancelled=false;
        #ifdef HB_PRISM_V2
        const PrismLayout plan=prismUiLayout();tap_mode=plan.mode;
        gridGesture=menuUseGlassGrid()&&!menuIsMsgBoxOpen()&&prismContains(plan.area,touch.touches[0].x,touch.touches[0].y);
#else
        gridGesture=menuUseGlassGrid()&&!menuIsMsgBoxOpen()&&gridInBounds(touch.touches[0].x,touch.touches[0].y);
#endif
#endif
    }
    // On touch moving.
    else if (touch.count >= 1 && touchInfo.gestureInProgress) {
        touchInfo.lastSlideSpeed = ((int)(touch.touches[0].x - touchInfo.prevTouch.x));

        touchInfo.prevTouch = touch.touches[0];

        if (touchInfo.isTap && (abs(touchInfo.firstTouch.x - touch.touches[0].x) > TAP_MOVEMENT_GAP || abs(touchInfo.firstTouch.y - touch.touches[0].y) > TAP_MOVEMENT_GAP)) {
            touchInfo.isTap = false;
        }
#ifdef __SWITCH2__
        if (menuUseGlassGrid()) {
            if(touch.count>1) { touchInfo.isTap=false; gridTouchCancelled=true; }
            return;
        }
#endif
        if (!menuIsMsgBoxOpen() && touchInfo.firstTouch.y > layoutobj->posStart[1] && touchInfo.firstTouch.y < layoutobj->posStart[1]+layoutobj->size[1] && !touchInfo.isTap && menu->nEntries > entries_count) {

            if (!touchInfo.isTap) {
                menu->slideSpeed = touchInfo.lastSlideSpeed;
            }
        }
    }
    // On touch end.
    else if (touchInfo.gestureInProgress) {
        int x1 = touchInfo.firstTouch.x;
        int y1 = touchInfo.firstTouch.y;
        int x2 = touchInfo.prevTouch.x;
        int y2 = touchInfo.prevTouch.y;

#ifdef __SWITCH2__
        if(gridGesture){
            touchInfo.gestureInProgress=false;
            gridGesture=false;
            if(gridTouchCancelled || menu!=gridTouchList || !menuUseGlassGrid() || menuIsMsgBoxOpen() || !menuGridCount(menu))
                return;
            #ifdef HB_PRISM_V2
            const PrismLayout plan=prismUiLayout();
            if(tap_mode!=plan.mode)return;
#endif
            if(touchInfo.isTap){
#ifdef HB_PRISM_V2
                const int idx=prismLayoutHit(&plan,menuGridCount(menu),menu->gridTop,x2,y2);
#else
                const int idx=gridHit(menuGridCount(menu),menu->gridTop,x2,y2);
#endif
                if(idx>=0){
                    if(idx==menu->curEntry)menuHandleAButton();
                    else {
                        menu->curEntry=idx;
#ifdef HB_PRISM_V2
                        prismUiAudioClick(false);
#endif
                    }
                }
            }else{
                const int rows=gridSwipeRows(x1-x2,y1-y2);
                #ifdef HB_PRISM_V2
                if(rows)prismLayoutScroll(&plan,menuGridCount(menu),rows,&menu->curEntry,&menu->gridTop);
#else
                if(rows)gridScroll(menuGridCount(menu),rows,&menu->curEntry,&menu->gridTop);
#endif
            }
            return;
        }
#endif
#ifdef __SWITCH2__
        if(menuUseGlassGrid()&&!menuIsMsgBoxOpen()&&touchInfo.isTap&&menuOrgShelfTap(menu,x2,y2)){
            touchInfo.gestureInProgress=false;
            return;
        }
#endif
        if (!touchInfo.isTap) {
            menu->slideSpeed = touchInfo.lastSlideSpeed;
        }

        bool netloader_active = menuIsNetloaderActive();

        if (menuIsMsgBoxOpen() && !netloader_active) {
            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MsgBoxSeparator];
            MessageBox currMsgBox = menuGetCurrentMsgBox();
            int start_x = 1280 / 2 - currMsgBox.width / 2;
            int start_y = (720 / 2 - currMsgBox.height / 2) + currMsgBox.height;
            int end_x = start_x + currMsgBox.width;
            int end_y = start_y;
            start_y+= layoutobj->posStart[1];

            if (x1 > start_x && x1 < end_x && y1 > start_y && y1 < end_y && touchInfo.isTap) {
                // A confirmation box has its confirm choice on the left half.
                if (menuIsConfirmMsgBoxOpen() && x1 < start_x + (int)currMsgBox.width / 2)
                    menuConfirmMsgBox();
                else
                    menuCloseMsgBox();
            }
        } else if (touchInfo.isTap && !netloader_active) {
            // App Icons
            if (!menuUseGlassGrid() && y1 > layoutobj->posStart[1] && y1 < layoutobj->posStart[1]+layoutobj->size[1]) {
                handleTappingOnApp(menu, touchInfo.prevTouch.x);
            }
            // Bottom Buttons
            else {
                // The default grid has no hidden launch/back touch targets.
                // Its cards still launch normally and the controller keys stay mapped.
                if (!menuUseGlassGrid() && (checkInsideTextLayoutObject(ThemeLayoutId_ButtonB, x1, y1) || checkInsideTextLayoutObject(ThemeLayoutId_ButtonBText, x1, y1))) {
                    launchMenuBackTask();
                }
                else if (!menuUseGlassGrid() && menu->nEntries != 0 && (checkInsideTextLayoutObject(ThemeLayoutId_ButtonA, x1, y1) || checkInsideTextLayoutObject(ThemeLayoutId_ButtonAText, x1, y1))) {
                    handleTappingOnOpenLaunch(menu);
                }
                // Star Button
#ifdef __SWITCH2__
                else if (menuUseGlassGrid()) {
#ifdef HB_PRISM_V2
                    if(prismContains(prismAppOptionsBounds,x1,y1)&&prismContains(prismAppOptionsBounds,x2,y2)){
                        const menuEntry_s *selected=menuGridEntry(menu,menu->curEntry);
                        if(selected&&selected->type==ENTRY_TYPE_FILE)prismUiOpenApp(menu);
                    }else if(prismContains(prismSearchBounds,x1,y1)&&prismContains(prismSearchBounds,x2,y2))
                        prismUiFind(menu);
                    else if(prismContains(prismStarBounds,x1,y1)&&prismContains(prismStarBounds,x2,y2))
                        menuHandleXButton();
#else
                    if (footerXHit(x1,y1))menuHandleXButton();
#endif
                }
#endif
                else if (menu->nEntries != 0) {
                    int i;
                    menuEntry_s* me;
                    for (i = 0, me = menu->firstEntry; i != menu->curEntry; i ++, me = me->next);
                    if (me->type != ENTRY_TYPE_THEME && (checkInsideTextLayoutObject(ThemeLayoutId_ButtonX, x1, y1) || checkInsideTextLayoutObject(ThemeLayoutId_ButtonXText, x1, y1))) {
                        menuHandleXButton();
                    }
                }
            }
        }
        // Vertical Swipe
        else if (abs(x1 - x2) < VERTICAL_SWIPE_HORIZONTAL_PLAY && distance(x1, y1, x2, y2) > VERTICAL_SWIPE_MINIMUM_DISTANCE) {
            // Swipe up to go back
            if (y1 - y2 > 0) {
                launchMenuBackTask();
            }
            // Swipe down to go into netloader
            else if (y1 - y2 < 0) {
                launchMenuNetloaderTask();
            }
        }
        // Horizontal Swipe
        else if (y1 < layoutobj->posStart[1] && y2 < layoutobj->posStart[1]) {
            if (abs(y1 - y2) < HORIZONTAL_SWIPE_VERTICAL_PLAY && distance(x1, y1, x2, y2) > HORIZONTAL_SWIPE_MINIMUM_DISTANCE) {
                // Swipe left to go into theme-menu
                if (x1 - x2 > 0 && !menuUseGlassGrid()) {
                    themeMenuStartup();
                }
            }
        }

        touchInfo.gestureInProgress = false;
    }
}
