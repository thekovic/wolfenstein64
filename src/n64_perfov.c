/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 daevangelion; see n64_perfov_font.h for the MIT notice. */
/* Adapted from the h2n64 overlay: hidden sampling, windowed pages and a CI4 font. */
#include "wl_def.h"
#include "n64_perfov.h"
#include "n64_perfov_font.h"
#include <rdp.h>
#include <inttypes.h>
#include <stdarg.h>

enum { WINDOW = 32, FONT_W = 128, FONT_H = 32, COLS = 49, ROWS = 17 };
enum { PANEL_X = 10, PANEL_Y = 10, PAD = 4 };
enum { PAGE_TIME, PAGE_GAME, PAGE_MEMORY, PAGES };
enum { FRAME = POV_ZONES, CPU, CLOCK, PIPE, CMD, TMEM, METRICS };

uint8_t perfov_visible;
uint16_t perfov_claimed;
uint32_t perfov_ticks[POV_ZONES];
unsigned perfov_objects;

static unsigned page, nframe, nrows;
static bool font_ready, dirty;
static uint64_t last_frame_us;
static uint32_t last_draw, max_draw;
static unsigned last_rects;
static struct {
    uint64_t sum;
    uint32_t min, max;
} window[METRICS];
static struct {
    uint32_t mean, min, max;
} published[METRICS];
static struct {
    unsigned episode, map, x, y, angle, actors, statics, doors, objects, channels;
    bool in_view, music, synth_fx;
} game;
static unsigned heap_used, heap_free, heap_low;
static char rows[ROWS][COLS + 1];
static uint8_t font_tex[FONT_W * FONT_H / 2] __attribute__((aligned(16)));
static uint16_t font_pal[16] __attribute__((aligned(16))) = { 0, 0xffff };

bool PerfOverlayPad(uint16_t held, uint16_t pressed)
{
    perfov_claimed &= held;
    if (perfov_visible)
        perfov_claimed |= held & POV_PAGE_BITS;

    /* One diagonal, not a direction used for movement. Require both edges so
       extending an already-held movement button cannot toggle the panel. */
    if ((pressed & POV_CHORD) == POV_CHORD)
    {
        perfov_claimed |= POV_CHORD;
        perfov_visible = !perfov_visible;
        if (perfov_visible)
        {
            perfov_claimed |= held & POV_PAGE_BITS;
            nframe = 0;
            last_frame_us = 0;
            last_draw = max_draw = last_rects = 0;
            heap_low = UINT32_MAX;
            memset(perfov_ticks, 0, sizeof perfov_ticks);
            memset(window, 0, sizeof window);
            memset(published, 0, sizeof published);
        }
        dirty = true;
        return true;
    }
    if (perfov_visible)
    {
        unsigned turn = pressed & POV_PAGE_BITS;
        if (turn == POV_LEFT || turn == POV_RIGHT)
        {
            page = (page + (turn == POV_LEFT ? PAGES - 1 : 1)) % PAGES;
            dirty = true;
            return true;
        }
    }
    return false;
}

static void ResetRdpCounters(void)
{
    *DP_STATUS = DP_WSTATUS_RESET_CLOCK_COUNTER | DP_WSTATUS_RESET_PIPE_COUNTER |
                 DP_WSTATUS_RESET_CMD_COUNTER | DP_WSTATUS_RESET_TMEM_COUNTER;
}

static void SampleGame(bool in_view)
{
    game.in_view = in_view;
    game.channels = 0;
    for (int i = 0; i < N_CHANNELS; ++i)
        game.channels += channelSoundPos[i].valid;
    game.music = SD_MusicPlaying();
    game.synth_fx = SD_SoundPlaying() != 0;
    if (!in_view)
        return;

    extern int objcount; /* PlayLoop's live actor list count, including the player. */
    game.episode = gamestate.episode + 1;
    game.map = gamestate.mapon + 1;
    game.x = player->x;
    game.y = player->y;
    game.angle = player->angle;
    game.actors = objcount;
    game.statics = 0;
    for (const statobj_t *s = statobjlist; s != laststatobj; ++s)
        game.statics += s->shapenum != -1;
    game.doors = lastdoorobj - doorobjlist;
    game.objects = perfov_objects;
}

static void Accumulate(unsigned id, uint32_t value)
{
    window[id].sum += value;
    if (!nframe || value < window[id].min)
        window[id].min = value;
    if (!nframe || value > window[id].max)
        window[id].max = value;
}

/* Present is synchronous: the RDP has completed this frame when detach_wait
   returns. Each hardware counter covers completion to completion, not work
   attributed to a single display list. ares only emulates the clock. */
void PerfOverlayComplete(void)
{
    uint64_t now = get_ticks_us();
    const bool first = !last_frame_us;
    const bool in_view = perfov_ticks[POV_VIEW] != 0;
    if (!first)
    {
        // 24-bit RCP counters, displayed in microseconds.
        unsigned rcp_half_mhz = RCP_FREQUENCY / 500000;
        Accumulate(CLOCK, (*DP_CLOCK & 0xffffff) * 2 / rcp_half_mhz);
        Accumulate(PIPE, (*DP_PIPE_BUSY & 0xffffff) * 2 / rcp_half_mhz);
        Accumulate(CMD, (*DP_BUSY & 0xffffff) * 2 / rcp_half_mhz);
        Accumulate(TMEM, (*DP_TMEM_BUSY & 0xffffff) * 2 / rcp_half_mhz);
    }
    ResetRdpCounters();
    if (!first)
    {
        uint32_t wait = 0;
        for (unsigned i = 0; i < POV_ZONES; ++i)
        {
            uint32_t us = TICKS_TO_US((uint64_t)perfov_ticks[i]);
            Accumulate(i, us);
            if (i == POV_FB_WAIT || i == POV_RDP_WAIT || i == POV_IDLE)
                wait += us;
        }
        uint32_t interval = MIN(now - last_frame_us, UINT32_MAX);
        Accumulate(FRAME, interval);
        Accumulate(CPU, interval > wait ? interval - wait : 0);

        if (++nframe == WINDOW)
        {
            for (unsigned i = 0; i < METRICS; ++i)
            {
                published[i].mean = (window[i].sum + WINDOW / 2) / WINDOW;
                published[i].min = window[i].min;
                published[i].max = window[i].max;
                window[i].sum = 0;
            }
            nframe = 0;
            dirty = true;
        }
    }
    else
        dirty = true;

    last_frame_us = now;
    memset(perfov_ticks, 0, sizeof perfov_ticks);
    heap_stats_t heap;
    sys_get_heap_stats(&heap);
    unsigned free = heap.total - heap.used;
    if (free < heap_low)
        heap_low = free;
    if (!nframe)
    {
        SampleGame(in_view);
        heap_used = heap.used;
        heap_free = free;
    }
    else if (game.in_view != in_view)
    {
        SampleGame(in_view);
        dirty = true;
    }
}

static void Row(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void Row(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(rows[nrows++], sizeof rows[0], fmt, ap);
    va_end(ap);
}

static void Metric(const char *name, unsigned id)
{
    Row("%-14s %9" PRIu32 " %9" PRIu32 " %9" PRIu32,
        name, published[id].mean, published[id].min, published[id].max);
}

static void MakeRows(void)
{
    static const char *const titles[PAGES] = { "TIME", "GAME", "MEMORY" };
    nrows = 0;
    Row("%u/%u %s   D-PAD L/R PAGE  UP+RIGHT CLOSE", page + 1, (unsigned)PAGES, titles[page]);
    switch (page)
    {
    case PAGE_TIME:
        if (!published[FRAME].mean)
        {
            Row("WAITING FOR 32 PRESENTED FRAMES");
            break;
        }
        unsigned fps = 10000000u / published[FRAME].mean;
        Row("FPS %u.%u       MEAN / MIN / MAX IN US", fps / 10, fps % 10);
        Metric("FRAME", FRAME);
        Metric("CPU EST.", CPU);
        Metric("VI/FB WAIT", POV_FB_WAIT);
        Metric("RDP WAIT", POV_RDP_WAIT);
        Metric("TIC IDLE", POV_IDLE);
        Metric("GAME LOGIC", POV_LOGIC);
        Metric("3D VIEW", POV_VIEW);
        Metric("HUD/2D", POV_HUD);
        Metric("PRESENT/BLIT", POV_BLIT);
        Metric("AUDIO MIX", POV_AUDIO);
        Metric("  OPL SYNTH", POV_OPL);
        Metric("RDP CLOCK", CLOCK);
        Metric("  PIPE BUSY", PIPE);
        Metric("  CMD BUSY", CMD);
        Metric("  TMEM BUSY", TMEM);
        break;
    case PAGE_GAME:
        if (!last_frame_us)
        {
            Row("WAITING FOR FRAME");
            break;
        }
        if (game.in_view)
        {
#ifdef SPEAR
            Row("MAP %u", game.map);
#else
            Row("E%uM%u", game.episode, game.map);
#endif
            Row("POS %u.%02u, %u.%02u TILES   ANGLE %u DEG",
                game.x >> TILESHIFT, (game.x & (unsigned)(TILEGLOBAL - 1)) * 100 >> TILESHIFT,
                game.y >> TILESHIFT, (game.y & (unsigned)(TILEGLOBAL - 1)) * 100 >> TILESHIFT,
                game.angle);
            Row("LIVE ACTORS  %u   STATICS  %u   DOORS  %u", game.actors, game.statics, game.doors);
            Row("VISIBLE OBJECTS  %u", game.objects);
        }
        else
            Row("NO 3D VIEW");
        Row("DIGITAL SOUND CHANNELS  %u/%u", game.channels, (unsigned)N_CHANNELS);
        Row("OPL MUSIC %s   SYNTH FX %s", game.music ? "ON" : "OFF", game.synth_fx ? "ON" : "OFF");
        break;
    case PAGE_MEMORY:
        if (!last_frame_us)
        {
            Row("WAITING FOR FRAME");
            break;
        }
        Row("HEAP USED        %u KIB", heap_used / 1024);
        Row("HEAP FREE        %u KIB", heap_free / 1024);
        Row("LOW SINCE SHOWN  %u KIB", heap_low / 1024);
        break;
    }
    dirty = false;
}

static void BuildFont(void)
{
    for (unsigned g = 0; g < PEROV_FONT_COUNT; ++g)
        for (unsigned y = 0; y < PEROV_GLYPH_H; ++y)
            for (unsigned x = 0; x < 5; ++x)
                if ((perfov_font[g][y] >> (4 - x)) & 1)
                {
                    unsigned px = (g & 15) * 8 + x, py = (g >> 4) * 8 + y;
                    font_tex[(py * FONT_W + px) / 2] |= px & 1 ? 1 : 16;
                }
    data_cache_hit_writeback(font_tex, sizeof font_tex);
    data_cache_hit_writeback(font_pal, sizeof font_pal);
    font_ready = true;
}

static unsigned DrawRow(const char *text, unsigned row)
{
    int x = PANEL_X + PAD, y = PANEL_Y + PAD + row * PEROV_CELL_H;
    unsigned rects = 0;
    for (; *text; ++text, x += PEROV_CELL_W)
    {
        unsigned g = perfov_glyph_index(*text);
        if (g)
        {
            rdpq_texture_rectangle(TILE0, x, y, x + PEROV_CELL_W, y + PEROV_CELL_H,
                (g & 15) * 8, (g >> 4) * 8);
            ++rects;
        }
    }
    return rects;
}

void PerfOverlayDraw(void)
{
    uint32_t start = TICKS_READ();
    if (!font_ready)
        BuildFont();
    if (dirty)
        MakeRows();
    surface_t font = surface_make_linear(font_tex, FMT_CI4, FONT_W, FONT_H);

    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_set_prim_color(RGBA32(0, 0, 0, 150));
    rdpq_fill_rectangle(PANEL_X, PANEL_Y, PANEL_X + PAD * 2 + COLS * PEROV_CELL_W,
        PANEL_Y + PAD * 2 + (nrows + 2) * PEROV_CELL_H);

    rdpq_mode_blender(0);
    rdpq_mode_combiner(RDPQ_COMBINER_TEX_FLAT);
    rdpq_mode_alphacompare(1);
    rdpq_mode_tlut(TLUT_RGBA16);
    rdpq_tex_upload_tlut(font_pal, 0, 16);
    rdpq_tex_upload(TILE0, &font, NULL);
    rdpq_set_prim_color(RGBA32(66, 255, 255, 255));
    unsigned rects = DrawRow(rows[0], 0);
    rdpq_set_prim_color(RGBA32(255, 255, 255, 255));
    for (unsigned i = 1; i < nrows; ++i)
        rects += DrawRow(rows[i], i);

    char footer[COLS + 1];
    snprintf(footer, sizeof footer, "OVL %u RECTS   DRAW US LAST/AVG/PEAK", last_rects);
    rects += DrawRow(footer, nrows);
    snprintf(footer, sizeof footer, "%" PRIu32 " / %" PRIu32 " / %" PRIu32,
        last_draw, published[POV_DRAW].mean, max_draw);
    last_rects = rects + DrawRow(footer, nrows + 1);
    perfov_ticks[POV_DRAW] = TICKS_READ() - start;
    last_draw = TICKS_TO_US((uint64_t)perfov_ticks[POV_DRAW]);
    if (last_draw > max_draw)
        max_draw = last_draw;
}
