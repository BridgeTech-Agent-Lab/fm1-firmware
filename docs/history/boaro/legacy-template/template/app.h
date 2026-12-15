/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* BoarO: the minimal FM-1 firmware voice. The app consumes MIDI note and CC
 * input, renders a monophonic two-oscillator voice with a filter, loudness and
 * filter envelopes, and exposes its state to the host tests. */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "BOARO"
#define APP_SPLASH_RGB RGB(90, 160, 220)
#define APP_BLOCK 256u
#define APP_HOST_EXPECT

enum { OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u}

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
int app_expect(const char *what, int *got);
