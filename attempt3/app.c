/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"

#include <stddef.h>

typedef struct {
    double phase;
    double frequency;
    double envelope;
    int note;
    int gate;
    uint8_t held[128];
    uint32_t held_count;
} BoaroOscillator;

static BoaroOscillator voice;

static const double semitone_ratio[12] = {
    1.0000000000, 1.0594630944, 1.1224620483, 1.1892071150,
    1.2599210499, 1.3348398542, 1.4142135624, 1.4983070779,
    1.5874010520, 1.6817928305, 1.7817974363, 1.8877486254
};

static double note_frequency(int note)
{
    int octave = note / 12;
    double frequency = 16.3515978313 * semitone_ratio[note % 12];
    while (octave-- > 0)
        frequency *= 2.0;
    return frequency;
}

static void note_event(int on, int note)
{
    if (note < 0 || note > 127)
        return;

    if (on) {
        if (voice.held_count < sizeof voice.held)
            voice.held[voice.held_count++] = (uint8_t)note;
        voice.note = note;
        voice.frequency = note_frequency(note);
        voice.gate = 1;
    } else {
        size_t index = 0;
        while (index < voice.held_count && voice.held[index] != note)
            ++index;
        if (index < voice.held_count) {
            --voice.held_count;
            for (; index < voice.held_count; ++index)
                voice.held[index] = voice.held[index + 1];
        }
        if (voice.held_count) {
            voice.note = voice.held[voice.held_count - 1];
            voice.frequency = note_frequency(voice.note);
        } else {
            voice.note = -1;
            voice.gate = 0;
        }
    }
}

static void drain_midi(void)
{
    uint32_t packet;
    int port;
    while (plat_midi_in(&packet, &port)) {
        (void)port;
        uint16_t status = (uint16_t)((packet >> 8) & 0xF0u);
        int note = (int)((packet >> 16) & 0x7Fu);
        int velocity = (int)((packet >> 24) & 0x7Fu);
        if (status == 0x90u && velocity)
            note_event(1, note);
        else if (status == 0x80u || (status == 0x90u && !velocity))
            note_event(0, note);
    }
}

void app_init(void)
{
    memset(&voice, 0, sizeof voice);
    voice.note = -1;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const double sample_rate = 44100.0;
    const double master = master_q12 / 4096.0;
    drain_midi();

    for (uint32_t i = 0; i < n; ++i) {
        double increment = voice.frequency / sample_rate;
        double saw = 2.0 * voice.phase - 1.0;
        voice.phase += increment;
        if (voice.phase >= 1.0)
            voice.phase -= 1.0;

        if (voice.gate)
            voice.envelope += (1.0 - voice.envelope) * (1.0 / (0.005 * sample_rate));
        else
            voice.envelope *= 1.0 - (1.0 / (0.030 * sample_rate));

        double output = saw * voice.envelope * master * 0.25;
        double scaled = output * 8388607.0;
        int32_t sample = (int32_t)(scaled >= 0.0 ? scaled + 0.5 : scaled - 0.5);
        lr[2 * i] = sample;
        lr[2 * i + 1] = sample;
    }
}

void app_panic(void) { app_init(); }
void app_ui_init(void) { lcd_fill(0, 0, 240, 240, C_BLACK); }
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
    if (same_text(what, "note"))
        *got = voice.note;
    else if (same_text(what, "held"))
        *got = (int)voice.held_count;
    else if (same_text(what, "app_name"))
        *got = 9;
    else
        return 0;
    return 1;
}
