/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdbool.h>
enum { HB_TRANSFER_USB=1, HB_TRANSFER_FTP=2 };
enum { HB_TRANSFER_ACTIVATE, HB_TRANSFER_BACK, HB_TRANSFER_CANCEL };
bool hbTransferOpen(int kind);
bool hbTransferShowing(void);
void hbTransferInput(int action);
void hbTransferTouch(int x,int y);
void hbTransferDraw(void);
void hbTransferShutdown(void);
