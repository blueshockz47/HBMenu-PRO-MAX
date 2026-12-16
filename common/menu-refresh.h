#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Main thread only. Do not start during transfers or while changing theme. */
bool menuRefreshBegin(void);
bool menuRefreshBeginPath(const char *absolute_path);
bool menuRefreshBusy(void);
/* 1 pending, 0 idle/committed, -1 failed (live menu unchanged). */
int menuRefreshPoll(void);
void menuRefreshCancel(void);
#ifdef __cplusplus
}
#endif
