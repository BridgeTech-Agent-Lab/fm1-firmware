#include "products/boaro/boaro.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Absolute sample frames in a team-authored, half-second mono fixture. */
enum { RATE = 48000, FRAMES = RATE / 2, BLOCK = 64 };
static const FmEvent sequence[] = {
    {480,   FM_NOTE_ON,   45,           0.8f},
    {6421,  FM_NOTE_ON,   52,           0.7f},
    {9600,  FM_PARAMETER, BOARO_FILTER, 0.8f},
    {12511, FM_NOTE_OFF,  52,           0.0f},
    {16000, FM_PARAMETER, BOARO_MASTER, 0.4f},
    {19199, FM_NOTE_OFF,  45,           0.0f}
};
#define EVENT_COUNT (sizeof sequence / sizeof sequence[0])

static void little_endian(unsigned long value, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; ++i) {
        putchar((int)(value & 255u));
        value >>= 8;
    }
}

static void wav_header(void)
{
    fwrite("RIFF", 1, 4, stdout);
    little_endian(36 + 2 * FRAMES, 4);
    fwrite("WAVEfmt ", 1, 8, stdout);
    little_endian(16, 4);             /* PCM format header length */
    little_endian(1, 2);              /* integer PCM */
    little_endian(1, 2);              /* mono */
    little_endian(RATE, 4);
    little_endian(2 * RATE, 4);       /* byte rate */
    little_endian(2, 2);              /* bytes per frame */
    little_endian(16, 2);
    fwrite("data", 1, 4, stdout);
    little_endian(2 * FRAMES, 4);
}

int main(void)
{
    Boaro voice;
    if (!boaro_init(&voice, RATE)) {
        fputs("Probe initialization failed\n", stderr);
        return EXIT_FAILURE;
    }
    FmInstrument instrument = boaro_instrument(&voice);
    size_t next = 0;
    double energy = 0.0;
    double peak = 0.0;
    wav_header();
    for (size_t start = 0; start < FRAMES; start += BLOCK) {
        size_t frames = FRAMES - start;
        if (frames > BLOCK) frames = BLOCK;
        FmEvent events[EVENT_COUNT];
        size_t count = 0;
        while (next < EVENT_COUNT && sequence[next].offset < start + frames) {
            events[count] = sequence[next++];
            events[count++].offset -= start;
        }
        float mono[BLOCK];
        if (!fm_render_block(&instrument, mono, frames, events, count)) {
            fprintf(stderr, "Rejected fixture at frame %zu\n", start);
            return EXIT_FAILURE;
        }
        for (size_t i = 0; i < frames; ++i) {
            const double sample = mono[i];
            if (!isfinite(sample) || fabs(sample) > 1.0) {
                fprintf(stderr, "Output out of range at frame %zu\n", start + i);
                return EXIT_FAILURE;
            }
            energy += sample * sample;
            peak = fmax(peak, fabs(sample));
            little_endian((uint16_t)lround(sample * 32767.0), 2);
        }
    }
    if (fflush(stdout) == EOF || ferror(stdout)) {
        fputs("Could not write WAV stream\n", stderr);
        return EXIT_FAILURE;
    }
    fprintf(stderr, "%u frames at %u Hz, peak %.6f, RMS %.6f\n",
            (unsigned)FRAMES, (unsigned)RATE, peak, sqrt(energy / FRAMES));
    return EXIT_SUCCESS;
}
