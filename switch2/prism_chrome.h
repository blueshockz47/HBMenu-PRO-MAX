/* SPDX-License-Identifier: ISC */
#pragma once
#include "prism_layout.h"
#include "footer_layout.h"
#include "start_layout.h"

enum { PRISM_HEADER_BASELINE=34, PRISM_DOCK_LOGO_SIZE=31 };
static const PrismRect prismStarBounds={889,9,156,39};
static const PrismRect prismAppOptionsBounds={1053,9,198,39};
static const PrismRect prismSearchBounds={132,616,96,33};

// Align with the visual column even when the last row is only partly filled.
static inline int prismGridCountCenter(const PrismLayout *plan){
    const PrismRect column=prismLayoutCell(plan,0,prismMin(4,plan->columns-1),false).slot;
    return column.x+column.w/2;
}
