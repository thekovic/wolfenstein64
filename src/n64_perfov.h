/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 daevangelion; see n64_perfov_font.h for the MIT notice. */
#ifndef N64_PERFOV_H
#define N64_PERFOV_H

#include <libdragon.h>

enum {
    POV_LOGIC, POV_VIEW, POV_HUD, POV_BLIT, POV_AUDIO, POV_OPL,
    POV_FB_WAIT, POV_RDP_WAIT, POV_IDLE, POV_DRAW, POV_ZONES
};

enum {
    POV_UP = 0x0800, POV_DOWN = 0x0400, POV_LEFT = 0x0200, POV_RIGHT = 0x0100,
    POV_CHORD = POV_UP | POV_RIGHT, POV_PAGE_BITS = POV_LEFT | POV_RIGHT
};

extern uint8_t perfov_visible;
extern uint16_t perfov_claimed;
extern uint32_t perfov_ticks[POV_ZONES];
extern unsigned perfov_objects;

/* A hidden zone does not read the clock or touch its accumulator. */
#define PERFOV_BEGIN(zone) \
    uint32_t pov_start_##zone = perfov_visible ? TICKS_READ() : 0
#define PERFOV_END(zone) do { \
    if (perfov_visible) perfov_ticks[zone] += TICKS_READ() - pov_start_##zone; \
} while (0)

/* Returns true when the current picture needs to be repainted. */
bool PerfOverlayPad(uint16_t held, uint16_t pressed);
void PerfOverlayDraw(void);
void PerfOverlayComplete(void);

#endif
