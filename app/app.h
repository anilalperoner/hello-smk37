/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Anıl Öner */
/* hello-smk37: the smallest fm1-base app that reads every control of the M-VAVE SMK-37 Pro (BOARD=smk37).
 * This header is the app's half of the contract with the platform (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#if !BOARD_SMK37
#error "hello-smk37 is made for the SMK-37: build it with BOARD=smk37 (./build.sh)"
#endif

#define APP_NAME "HELLO SMK-37"
#define APP_SPLASH_RGB RGB(80, 200, 255)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */

/* the store: the app's settings, the panel calibration (the platform's), Bluetooth's (unused: built without it).
 * Every object in the SMK's store window 0x9D000..0xBAFFF (felucca-bsp boards/smk37/smk_board.h), an A/B pair each.
 * Never put anything outside that window. */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0x9D000u, 0x9F000u, 0xA1000u}
#define APP_GAIN(m) (m)                  /* K1 MASTER sets the gain itself (app.c): the position is the gain */

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen */

/* the host simulator's checks (host/plat_host.c "expect") */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
