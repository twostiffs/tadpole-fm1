/* SPDX-License-Identifier: GPL-3.0-only */
/* TADPOLE: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"
#define APP_NAME "TADPOLE"
#define APP_SPLASH_RGB RGB(255, 214, 92)
#define APP_SPLASH
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms */
#define APP_CANVAS_PX (240u * 80u)
#define APP_USB_ROUTE                    /* the USB audio (the sound card's) is the engine's input */
#define APP_USB_STATS
#define APP_DIM_LEVELS                   /* the buttons' glow as bright as is asked (BUTTON LIGHT) */
#define APP_SYSEX                        /* plat_usb_session: is a computer on the cable, at power-on */
#define FM1B_ERASE_SLICED 1              /* a save's erase in ~1 ms windows, the sound on between them */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_NAMES, OBJ_JAM, OBJ_LONG = OBJ_JAM + 16, OBJ_NOBJ = OBJ_LONG + 16 };        /* OBJ_JAM: the loops' 16 slots, OBJ_LONG: the LONG each may have (jams.c) */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, \
    0xBC000u, 0xBE000u, 0xC0000u, 0xC2000u, 0xC4000u, 0xC6000u, 0xC8000u, 0xCA000u, \
    0xCC000u, 0xCE000u, 0xD0000u, 0xD2000u, 0xD4000u, 0xD6000u, 0xD8000u, 0xDA000u, \
    0x9C000u, 0x9E000u, 0xA0000u, 0xA2000u, 0xA4000u, 0xA6000u, 0xA8000u, 0xAA000u, \
    0xAC000u, 0xAE000u, 0xB0000u, 0xB2000u, 0xB4000u, 0xB6000u, 0xB8000u, 0xBA000u}
/* the backup over USB (fm1.toml backup = true): the settings and all presets, the presets' names (names.c), the loops' slots and their LONGs. Its version: 12 is v0.0.23's; 13 v0.0.25's; 14 v0.0.26's; 15 v0.0.27's; 16 v0.0.28's, with the filter's envelope and LONG; 17 v0.0.29's, with ACID's accents. A backup of
 * v0.0.23 or later is made into this one's as it is loaded, as after an update */
#define APP_BACKUP_OBJS {OBJ_SETTINGS, OBJ_NAMES, OBJ_JAM, OBJ_JAM + 1, OBJ_JAM + 2, OBJ_JAM + 3, OBJ_JAM + 4, OBJ_JAM + 5, OBJ_JAM + 6, OBJ_JAM + 7, \
    OBJ_JAM + 8, OBJ_JAM + 9, OBJ_JAM + 10, OBJ_JAM + 11, OBJ_JAM + 12, OBJ_JAM + 13, OBJ_JAM + 14, OBJ_JAM + 15, \
    OBJ_LONG, OBJ_LONG + 1, OBJ_LONG + 2, OBJ_LONG + 3, OBJ_LONG + 4, OBJ_LONG + 5, OBJ_LONG + 6, OBJ_LONG + 7, \
    OBJ_LONG + 8, OBJ_LONG + 9, OBJ_LONG + 10, OBJ_LONG + 11, OBJ_LONG + 12, OBJ_LONG + 13, OBJ_LONG + 14, OBJ_LONG + 15}
#define APP_BACKUP_MAGIC 0x42444154u     /* "TADB" */
#define APP_BACKUP_VERSION 17u
#define APP_BACKUP_VERSION_MIN 12u
#define APP_BACKUP_WHAT "replaces presets, loops"
#define APP_BACKUP_BUF fx_mem             /* where a restore keeps what comes in (app.c) */
int app_backup_playing(void);
void app_backup_flush(void);
void app_backup_hold(int on);
void app_backup_restored(void);
void app_splash(void);
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
#define APP_FONT_CACHE 6144u             /* the letters drawn lately, kept unpacked (font_pack) */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
