/***************************************************************************
 *             __________               __   ___.
 *   Open      \______   \ ____   ____ |  | _\_ |__   _______  ___
 *   Source     |       _//  _ \_/ ___\|  |/ /| __ \ /  _ \  \/  /
 *   Jukebox    |    |   (  <_> )  \___|    < | \_\ (  <_> > <  <
 *   Firmware   |____|_  /\____/ \___  >__|_ \|___  /\____/__/\_ \
 *                     \/            \/     \/    \/            \/
 *
 * Copyright (C) 2026
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ****************************************************************************/

/* The lock screen (PLAN.md §4.8), shown while the keys are locked:
 *
 *              [ album cover ]
 *              Come Together
 *              The Beatles
 *              Abbey Road
 *              FLAC · 921 kbps · 44.1 kHz
 *
 * Press Power or double-press Centre to unlock
 *
 * The cover is the playing track's own: the Rockbox clef marks an album with
 * no art, and the clef square stands alone when nothing is playing. The keys
 * are locked, not the player: the track readout is the one from Now Playing,
 * minus the progress band. Called from action.c's softlock handling, so it
 * reads buttons directly rather than through get_action(). */

#include "config.h"
#include <stdio.h>
#include <string.h>
#include "action.h"
#include "appevents.h"
#include "audio.h"
#include "button.h"
#include "font.h"
#include "kernel.h"
#include "lang.h"
#include "language.h"
#include "lcd.h"
#include "metadata.h"
#include "misc.h"
#include "viewport.h"
#include "ui.h"

#define DOUBLE_TAP  (HZ / 2)
#define LOCK_ART_MAX  120   /* the cover: as big as Now Playing lets it be */
#define LOCK_ART_MIN   64   /* smaller than this, leave the room empty */
#define LOCK_ART_GAP    12  /* air between the cover and the first line */
#define LOCK_LINE_H UI_LINE_H  /* one line of the track readout */

/* the cover, then the playing track as text, centred as a block in the room
   above the unlock hint */
static void draw(struct viewport *vp)
{
    struct viewport *last = lcd_set_viewport(vp);
    const int body = ui_font(UI_FONT_BODY), small = ui_font(UI_FONT_SMALL);
    const int row = ui_font(UI_FONT_ROW);
    const int row_h = font_get(row)->height;
    const int tw = vp->width - 2 * UI_MARGIN;
    char name[64], file[64];

    ui_fill_rect(0, 0, vp->width, vp->height, UI_COL_BG);

    const int hint_y = vp->height - font_get(small)->height - 4;
    struct mp3entry *id3 = audio_status() ? audio_current_track() : NULL;

    const char *title = NULL, *artist = NULL, *album = NULL, *fmt = NULL;
    if (id3)
    {
        title = ui_track_title(id3, name, sizeof name);
        artist = id3->artist && *id3->artist ? id3->artist :
                 id3->albumartist && *id3->albumartist ? id3->albumartist : NULL;
        album = id3->album && *id3->album ? id3->album : NULL;
        if (ui_file_line(id3, file, sizeof file))
            fmt = file;
    }
    int lines = (title != NULL) + (artist != NULL) + (album != NULL)
              + (fmt != NULL);
    int text_h = lines ? LOCK_ART_GAP + (lines - 1) * LOCK_LINE_H + row_h : 0;

    /* the cover takes what is left above the readout; it is dropped only
       when the track has so many lines that no square would fit */
    int art = MIN(LOCK_ART_MAX,
                  hint_y - 2 * UI_MARGIN - text_h);
    if (art < LOCK_ART_MIN)
        art = 0;

    int y = MAX((hint_y - art - text_h) / 2, UI_MARGIN);

    if (art)
    {
        const struct bitmap *bm = id3 ? ui_art_current(art) : NULL;
        int x = (vp->width - art) / 2;
        if (bm)
            ui_art_draw(bm, x, y, art, 0);
        else
            ui_art_placeholder(x, y, art, 0);
        y += art + LOCK_ART_GAP;
    }

    /* the playing track, one line each */
    if (title)
        ui_text(UI_MARGIN, y, row, UI_COL_TEXT, title, tw, 0);
    if (artist)
        ui_text(UI_MARGIN, y + LOCK_LINE_H, body, UI_COL_TEXT2, artist, tw, 0);
    if (album)
        ui_text(UI_MARGIN, y + 2 * LOCK_LINE_H, body, UI_COL_TEXT2, album, tw, 0);
    if (fmt)
        ui_text(UI_MARGIN, y + (lines - 1) * LOCK_LINE_H, small, UI_COL_MUTED,
                fmt, tw, 0);

    ui_text(UI_MARGIN, hint_y, small, UI_COL_MUTED, str(LANG_NEWUI_UNLOCK_HINT),
            vp->width - 2 * UI_MARGIN, 0);
    lcd_update_viewport();
    lcd_set_viewport(last);
}

/* a value that changes when the screen should be redrawn: the track, or the
   fact that nothing is playing */
static unsigned long state(void)
{
    struct mp3entry *id3 = audio_status() ? audio_current_track() : NULL;
    unsigned long h = id3 ? 1 : 0;
    if (id3)
        for (const char *p = id3->path; *p; p++)
            h = h * 33 + (unsigned char)*p;
    return h;
}

/* The screen below the lock screen, put back on unlock: Power locks from
 * any screen, and not all of them redraw on ACTION_REDRAW */
static fb_data saved[LCD_WIDTH * LCD_HEIGHT];
static int saved_bar_w; /* Home narrows the bar; the lock screen has it whole */

static void save_screen(bool restore)
{
    struct viewport *last = lcd_set_viewport(NULL);
    for (int y = 0; y < LCD_HEIGHT; y++)
    {
        fb_data *row = FBADDR(0, y), *copy = saved + y * LCD_WIDTH;
        if (restore)
            memcpy(row, copy, LCD_WIDTH * sizeof(fb_data));
        else
            memcpy(copy, row, LCD_WIDTH * sizeof(fb_data));
    }
    if (restore)
        lcd_update();
    lcd_set_viewport(last);
}

static int leave(int ret)
{
    if (!ret)
        save_screen(true);
    ui_status_width(saved_bar_w);
    return ret;
}

int ui_lock_screen(void)
{
    struct viewport vp;
    viewport_set_defaults(&vp, SCREEN_MAIN);
    lcd_scroll_stop();
    button_clear_queue();

    unsigned long shown = state();
    long last_tap = current_tick - 2 * DOUBLE_TAP;
    save_screen(false);
    saved_bar_w = ui_status_get_width();
    ui_status_width(0);
    draw(&vp);

    while (true)
    {
        send_event(GUI_EVENT_ACTIONUPDATE, NULL); /* status bar */
        int button = button_get_w_tmo(HZ / 2);

        if (IS_SYSEVENT(button))
            return leave(button);
        if (button & BUTTON_MULTIMEDIA) /* headphone keys work while locked */
            default_event_handler(button);
        if (button == (BUTTON_POWER | BUTTON_REL))
            return leave(0);
        if (button == (BUTTON_PLAY | BUTTON_REL))
        {
            if (TIME_BEFORE(current_tick, last_tap + DOUBLE_TAP))
                return leave(0);
            last_tap = current_tick;
        }

        if (button == BUTTON_NONE)
        {
            unsigned long now = state();
            if (now != shown)
            {
                shown = now;
                draw(&vp);
            }
        }
    }
}
