#include "framework/instrument.h"
#include "products/boaro/boaro.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #x); \
    exit(EXIT_FAILURE); \
} } while (0)

static void finite_bounded(const float *samples, size_t n)
{
    for (size_t i = 0; i < n; ++i)
        CHECK(isfinite(samples[i]) && fabsf(samples[i]) <= 1.0f);
}

static FmInstrument start(Boaro *voice, unsigned rate)
{
    CHECK(boaro_init(voice, rate));
    return boaro_instrument(voice);
}

static double rms(const float *samples, size_t n)
{
    double sum = 0;
    for (size_t i = 0; i < n; ++i)
        sum += (double)samples[i] * samples[i];
    return sqrt(sum / n);
}

static double brightness(const float *samples, size_t n)
{
    double energy = 0;
    double delta = 0;
    for (size_t i = 1; i < n; ++i) {
        double step = (double)samples[i] - samples[i - 1];
        delta += step * step;
        energy += (double)samples[i] * samples[i];
    }
    CHECK(energy > 0);
    return delta / energy;
}

static void note_handling(void)
{
    Boaro voice;
    FmInstrument inst = start(&voice, 48000);
    float block[256];

    CHECK(fm_render_block(&inst, block, COUNT(block), NULL, 0));
    CHECK(boaro_active_note(&voice) == -1);
    CHECK(!memcmp(block, (float[256]){0}, sizeof block));

    const FmEvent events[] = {
        { 0, FM_NOTE_ON, 40, 1 },
        { 0, FM_NOTE_ON, 52, 0.8f },
        { 0, FM_NOTE_OFF, 52, 0 },
        { 0, FM_NOTE_OFF, 40, 0 }
    };
    const int expected[] = { 40, 52, 40, -1 };
    for (size_t i = 0; i < COUNT(events); ++i) {
        CHECK(fm_render_block(&inst, block, COUNT(block), events + i, 1));
        CHECK(boaro_active_note(&voice) == expected[i]);
        finite_bounded(block, COUNT(block));
        CHECK(rms(block, COUNT(block)) > 0 || expected[i] < 0);
    }
}

static void oscillator_mixing(void)
{
    Boaro voice;
    FmInstrument inst = start(&voice, 48000);
    float a_only[2048], b_only[2048], mix[2048];
    const FmEvent on[] = { { 0, FM_NOTE_ON, 45, 1 } };

    CHECK(fm_render_block(&inst, a_only, COUNT(a_only), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_MIX, 0 }, { 0, FM_NOTE_ON, 45, 1 }
    }, 2));
    finite_bounded(a_only, COUNT(a_only));

    inst = start(&voice, 48000);
    CHECK(fm_render_block(&inst, b_only, COUNT(b_only), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_MIX, 1 }, { 0, FM_NOTE_ON, 45, 1 }
    }, 2));
    finite_bounded(b_only, COUNT(b_only));

    inst = start(&voice, 48000);
    CHECK(fm_render_block(&inst, mix, COUNT(mix), on, COUNT(on)));
    CHECK(rms(a_only, COUNT(a_only)) > 0);
    CHECK(rms(b_only, COUNT(b_only)) > 0);
    CHECK(brightness(a_only, COUNT(a_only)) != brightness(b_only, COUNT(b_only)));
    CHECK(brightness(mix, COUNT(mix)) > 0);
}

static void filter_and_envelopes(void)
{
    Boaro voice;
    FmInstrument inst = start(&voice, 48000);
    float dark[4096], bright[4096], shaped[4096];

    CHECK(fm_render_block(&inst, dark, COUNT(dark), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_FILTER, 0 },
        { 0, FM_PARAMETER, BOARO_CONTOUR_AMOUNT, 0 },
        { 0, FM_NOTE_ON, 45, 1 }
    }, 3));
    finite_bounded(dark, COUNT(dark));

    inst = start(&voice, 48000);
    CHECK(fm_render_block(&inst, bright, COUNT(bright), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_FILTER, 1 },
        { 0, FM_PARAMETER, BOARO_CONTOUR_AMOUNT, 1 },
        { 0, FM_NOTE_ON, 45, 1 }
    }, 3));
    finite_bounded(bright, COUNT(bright));

    inst = start(&voice, 48000);
    CHECK(fm_render_block(&inst, shaped, COUNT(shaped), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_AMP_ATTACK_MS, 40 },
        { 0, FM_PARAMETER, BOARO_AMP_DECAY_MS, 120 },
        { 0, FM_PARAMETER, BOARO_CONTOUR_ATTACK_MS, 40 },
        { 0, FM_PARAMETER, BOARO_CONTOUR_DECAY_MS, 120 },
        { 0, FM_NOTE_ON, 45, 1 },
        { 1024, FM_NOTE_OFF, 45, 0 }
    }, 6));
    finite_bounded(shaped, COUNT(shaped));

    CHECK(brightness(bright, COUNT(bright)) > brightness(dark, COUNT(dark)));
    CHECK(rms(shaped, 512) < rms(shaped + 2048, 512));
    CHECK(rms(shaped + 3072, 1024) < rms(shaped + 1024, 1024));
}

static void mono_glide(void)
{
    Boaro voice;
    FmInstrument inst = start(&voice, 48000);
    float glide[4096], hard[4096];

    CHECK(fm_render_block(&inst, glide, COUNT(glide), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_GLIDE, 1 },
        { 0, FM_PARAMETER, BOARO_GLIDE_MS, 200 },
        { 0, FM_NOTE_ON, 36, 1 },
        { 1024, FM_NOTE_ON, 48, 1 },
        { 2048, FM_NOTE_OFF, 48, 0 },
        { 3072, FM_NOTE_OFF, 36, 0 }
    }, 6));
    finite_bounded(glide, COUNT(glide));

    inst = start(&voice, 48000);
    CHECK(fm_render_block(&inst, hard, COUNT(hard), (FmEvent[]){
        { 0, FM_PARAMETER, BOARO_GLIDE, 0 },
        { 0, FM_NOTE_ON, 36, 1 },
        { 1024, FM_NOTE_ON, 48, 1 },
        { 2048, FM_NOTE_OFF, 48, 0 },
        { 3072, FM_NOTE_OFF, 36, 0 }
    }, 5));
    finite_bounded(hard, COUNT(hard));

    CHECK(rms(glide + 1024, 256) != rms(hard + 1024, 256));
    CHECK(boaro_active_note(&voice) == -1);
}

int main(void)
{
    note_handling();
    oscillator_mixing();
    filter_and_envelopes();
    mono_glide();
    puts("PASS: minimal BoarO voice host tests");
    return 0;
}
