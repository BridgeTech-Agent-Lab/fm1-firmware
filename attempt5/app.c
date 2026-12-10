/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"

#include <string.h>

static uint32_t rendered_frames;

void app_init(void)
{
    rendered_frames = 0;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    (void)master_q12;
    rendered_frames += n;
    for (uint32_t i = 0; i < n; ++i) {
        lr[2 * i] = 0;
        lr[2 * i + 1] = 0;
    }
}

void app_panic(void) { app_init(); }
void app_ui_init(void) { lcd_fill(0, 0, 240, 240, APP_SPLASH_RGB); }
void app_frame(void) {}
void app_input_only(void) {}
void app_say(const char *a, const char *b) { (void)a; (void)b; }

static int same_text(const char *a, const char *b)
{
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

int app_expect(const char *what, int *got)
{
    if (same_text(what, "app_name"))
        *got = 16;
    else if (same_text(what, "boot_probe"))
        *got = 1;
    else if (same_text(what, "rendered"))
        *got = rendered_frames > 0;
    else
        return 0;
    return 1;
}
