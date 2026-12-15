/* Team-authored host timelines. All offsets and window sizes count frames. */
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

enum { RATE = 16000, WINDOW = 1024 };

static FmInstrument start(Boaro *voice, unsigned rate)
{
    CHECK(boaro_init(voice, rate));
    return boaro_instrument(voice);
}

static void play(const FmInstrument *inst, const FmEvent *events, size_t count,
                 float *audio, size_t frames, size_t block)
{
    size_t next = 0;
    for (size_t pos = 0; pos < frames; pos += block) {
        size_t n = frames - pos;
        if (n > block) n = block;
        FmEvent batch[FM_MAX_EVENTS];
        size_t used = 0;
        while (next < count && events[next].offset < pos + n) {
            CHECK(used < COUNT(batch) && events[next].offset >= pos);
            batch[used] = events[next++];
            batch[used++].offset -= pos;
        }
        CHECK(fm_render_block(inst, audio + pos, n, batch, used));
    }
    CHECK(next == count);
    for (size_t i = 0; i < frames; ++i)
        CHECK(isfinite(audio[i]) && fabsf(audio[i]) <= 1.0f);
}

static void parameter(const FmInstrument *inst, uint16_t id, float value)
{
    const FmEvent e = { 0, FM_PARAMETER, id, value };
    float sample;
    play(inst, &e, 1, &sample, 1, 1);
}

static float current(const Boaro *voice, uint16_t id)
{
    float value;
    CHECK(boaro_get_parameter(voice, id, &value));
    return value;
}

static double rms(const float *audio, size_t n)
{
    double sum = 0;
    for (size_t i = 0; i < n; ++i)
        sum += (double)audio[i] * audio[i];
    return sqrt(sum / n);
}

static double brightness(const float *audio, size_t n)
{
    double energy = 0, difference = 0;
    for (size_t i = 1; i < n; ++i) {
        double d = (double)audio[i] - audio[i - 1];
        difference += d * d;
        energy += (double)audio[i] * audio[i];
    }
    CHECK(energy > 0);
    return difference / energy;
}

static void recalls(void)
{
    Boaro voice;
    FmInstrument inst = start(&voice, RATE);
    CHECK(BOARO_PATCH_VERSION == 2 && current(&voice, BOARO_MODE) == BOARO_VARIABLE);
    for (size_t i = 0; i < inst.parameter_count; ++i)
        CHECK(current(&voice, inst.parameters[i].id) == inst.parameters[i].initial);
    parameter(&inst, BOARO_MODE, 1.5f);
    CHECK(current(&voice, BOARO_MODE) == BOARO_TUBA);
    parameter(&inst, BOARO_MODE, BOARO_VARIABLE);
    parameter(&inst, BOARO_CUTOFF, 0.33f);
    parameter(&inst, BOARO_RANGE, -1);
    parameter(&inst, BOARO_AMP_SUSTAIN, 0.7f);
    parameter(&inst, BOARO_GLIDE_MS, 375);
    parameter(&inst, BOARO_FILTER, 0.625f);
    parameter(&inst, BOARO_MASTER, 0.375f);
    parameter(&inst, BOARO_GLIDE, 1);
    parameter(&inst, BOARO_DECAY, 1);
    parameter(&inst, BOARO_OCTAVE, 1);
    for (int mode = BOARO_TORO; mode <= BOARO_BASS; ++mode) {
        parameter(&inst, BOARO_MODE, (float)mode);
        CHECK(current(&voice, BOARO_MODE) == mode);
        for (size_t i = 0; i < inst.parameter_count; ++i) {
            const FmParameter *p = &inst.parameters[i];
            if (p->id < BOARO_EMPHASIS || p->id > BOARO_CONTOUR_DECAY_MS)
                continue;
            float before = current(&voice, p->id);
            parameter(&inst, p->id, before == p->maximum ? p->minimum : p->maximum);
            CHECK(current(&voice, p->id) == before);
        }
        CHECK(current(&voice, BOARO_FILTER) == 0.625f && current(&voice, BOARO_MASTER) == 0.375f);
        CHECK(current(&voice, BOARO_GLIDE) == 1 && current(&voice, BOARO_DECAY) == 1);
        CHECK(current(&voice, BOARO_OCTAVE) == 1);
    }
    parameter(&inst, BOARO_FILTER, 0.875f);
    parameter(&inst, BOARO_MODE, BOARO_VARIABLE);
    CHECK(current(&voice, BOARO_CUTOFF) == 0.33f && current(&voice, BOARO_RANGE) == -1);
    CHECK(current(&voice, BOARO_AMP_SUSTAIN) == 0.7f && current(&voice, BOARO_GLIDE_MS) == 375);
    CHECK(current(&voice, BOARO_FILTER) == 0.875f && current(&voice, BOARO_MASTER) == 0.375f);
    const FmEvent invalid[] = {
        { 0, FM_PARAMETER, BOARO_MODE, BOARO_TUBA }, { 1, FM_PARAMETER, BOARO_CUTOFF, NAN }
    };
    float untouched[] = { 3, 4 };
    CHECK(!fm_render_block(&inst, untouched, COUNT(untouched), invalid, COUNT(invalid)));
    CHECK(current(&voice, BOARO_MODE) == BOARO_VARIABLE && untouched[0] == 3 && untouched[1] == 4);
}

static void held(int mode, float filter, float master, float *window)
{
    const FmEvent e[] = {
        { 0, FM_PARAMETER, BOARO_MASTER, master }, { 0, FM_NOTE_ON, 48, 1 },
        { 57, FM_PARAMETER, BOARO_MODE, (float)mode }, { 199, FM_PARAMETER, BOARO_FILTER, filter }
    };
    Boaro voice;
    FmInstrument inst = start(&voice, RATE);
    float warm[4096];
    play(&inst, e, COUNT(e), warm, COUNT(warm), 127);
    play(&inst, NULL, 0, window, WINDOW, 127);
    CHECK(boaro_active_note(&voice) == 48);
}

static void voices_and_globals(void)
{
    float bright[4][WINDOW], dark[WINDOW], scaled[WINDOW], muted[WINDOW];
    double minimum_ratio = INFINITY, minimum_distance = INFINITY;
    for (int mode = BOARO_VARIABLE; mode <= BOARO_BASS; ++mode) {
        held(mode, 1, 1, bright[mode]);
        held(mode, 0, 1, dark);
        held(mode, 1, 0.25f, scaled);
        held(mode, 1, 0, muted);
        CHECK(rms(bright[mode], WINDOW) > 0.001);
        double ratio = brightness(bright[mode], WINDOW) / brightness(dark, WINDOW);
        minimum_ratio = fmin(minimum_ratio, ratio);
        CHECK(ratio > 1.5);
        for (size_t i = 0; i < WINDOW; ++i) {
            CHECK(scaled[i] == bright[mode][i] * 0.25f);
            CHECK(muted[i] == 0);
        }
        for (int other = BOARO_VARIABLE; other < mode; ++other) {
            float delta[WINDOW];
            for (size_t i = 0; i < WINDOW; ++i)
                delta[i] = bright[mode][i] - bright[other][i];
            minimum_distance = fmin(minimum_distance, rms(delta, WINDOW));
        }
    }
    CHECK(minimum_distance > 0.01);
    printf("  Four modes: minimum bright/dark ratio %.2f, minimum pairwise RMS difference %.4f\n",
           minimum_ratio, minimum_distance);
}

/* Isolate oscillator A. Its settled waveform has one rising crossing/cycle. */
static double pitch(const float *audio, size_t n)
{
    size_t first = 0, last = 0, crossings = 0;
    for (size_t i = 1; i < n; ++i) {
        if (audio[i - 1] <= 0 && audio[i] > 0) {
            if (!crossings) first = i;
            last = i;
            ++crossings;
        }
    }
    CHECK(crossings >= 3);
    return (double)RATE * (crossings - 1) / (last - first);
}

static void glides_and_octaves(void)
{
    enum { CHANGE = 2400, END = 10000 };
    float audio[END];
    const float times[] = { 300, 300, 75 };
    for (size_t trial = 0; trial < COUNT(times); ++trial) {
        const FmEvent e[] = {
            { 0, FM_PARAMETER, BOARO_MIX, 0 }, { 0, FM_PARAMETER, BOARO_FILTER, 1 },
            { 0, FM_PARAMETER, BOARO_GLIDE_MS, times[trial] },
            { 0, FM_PARAMETER, BOARO_GLIDE, trial != 0 },
            { 0, FM_NOTE_ON, 57, 1 }, { CHANGE, FM_NOTE_ON, 69, 1 }
        };
        Boaro voice;
        FmInstrument inst = start(&voice, RATE);
        play(&inst, e, COUNT(e), audio, COUNT(audio), 111);
        CHECK(fabs(pitch(audio + CHANGE - 600, 600) - 220) < 3);
        double early = pitch(audio + CHANGE + 80, 480);
        double middle = pitch(audio + CHANGE + 2160, 480);
        if (trial == 1) {
            CHECK(early > 220 && early < 270);
            CHECK(middle > 295 && middle < 365);
        } else if (trial == 2) {
            CHECK(early > 255 && early < 305 && fabs(middle - 440) < 5);
        } else {
            CHECK(fabs(early - 440) < 5 && fabs(middle - 440) < 5);
        }
        CHECK(fabs(pitch(audio + CHANGE + 5000, 600) - 440) < 5);
        if (trial == 1) printf("  300 ms glide, early/mid pitch %.1f/%.1f Hz\n", early, middle);
    }
    const FmEvent range[] = {
        { 0, FM_PARAMETER, BOARO_RANGE, -1 }, { 0, FM_PARAMETER, BOARO_MIX, 0 },
        { 0, FM_NOTE_ON, 69, 1 }, { CHANGE, FM_PARAMETER, BOARO_OCTAVE, 1 },
        { 2 * CHANGE, FM_PARAMETER, BOARO_RANGE, 0 }
    };
    Boaro voice;
    FmInstrument inst = start(&voice, RATE);
    play(&inst, range, COUNT(range), audio, COUNT(audio), 64);
    CHECK(fabs(pitch(audio + 1200, 600) - 220) < 3);
    CHECK(fabs(pitch(audio + CHANGE + 1200, 600) - 440) < 5);
    CHECK(fabs(pitch(audio + 2 * CHANGE + 1200, 600) - 880) < 12);
}

static void oscillator_controls(void)
{
    const FmEvent e[] = {
        { 0, FM_PARAMETER, BOARO_B_INTERVAL, 12 }, { 0, FM_PARAMETER, BOARO_BEAT_CENTS, 0 },
        { 0, FM_PARAMETER, BOARO_MIX, 0 }, { 0, FM_PARAMETER, BOARO_FILTER, 1 },
        { 0, FM_NOTE_ON, 57, 1 }, { 1600, FM_PARAMETER, BOARO_MIX, 1 },
        { 3200, FM_PARAMETER, BOARO_TUNE_CENTS, 100 }, { 4800, FM_PARAMETER, BOARO_BEAT_CENTS, -40 }
    };
    Boaro voice;
    FmInstrument inst = start(&voice, RATE);
    float audio[6400];
    play(&inst, e, COUNT(e), audio, COUNT(audio), 123);
    CHECK(fabs(pitch(audio + 512, WINDOW) - 220.0) < 2);
    CHECK(fabs(pitch(audio + 2112, WINDOW) - 440.0) < 2);
    CHECK(fabs(pitch(audio + 3712, WINDOW) - 466.16) < 2);
    CHECK(fabs(pitch(audio + 5312, WINDOW) - 455.52) < 2);
}

static void contours(void)
{
    enum { OFF = 4000, END = 6400 };
    float dry[END], wet[END];
    Boaro voice;
    for (int enabled = 0; enabled <= 1; ++enabled) {
        FmInstrument inst = start(&voice, RATE);
        const FmEvent e[] = {
            { 0, FM_PARAMETER, BOARO_MIX, 0 }, { 0, FM_PARAMETER, BOARO_CUTOFF, 0.3f },
            { 0, FM_PARAMETER, BOARO_AMP_SUSTAIN, 1 }, { 0, FM_PARAMETER, BOARO_AMP_ATTACK_MS, 1 },
            { 0, FM_PARAMETER, BOARO_AMP_DECAY_MS, 500 }, { 0, FM_PARAMETER, BOARO_DECAY, (float)enabled },
            { 0, FM_PARAMETER, BOARO_CONTOUR_AMOUNT, (float)enabled },
            { 0, FM_PARAMETER, BOARO_CONTOUR_ATTACK_MS, 40 },
            { 0, FM_PARAMETER, BOARO_CONTOUR_DECAY_MS, 100 },
            { 0, FM_NOTE_ON, 57, 1 }, { OFF, FM_NOTE_OFF, 57, 0 }
        };
        play(&inst, e, COUNT(e), enabled ? wet : dry, END, 257);
    }
    double peak = brightness(wet + 496, 240) / brightness(dry + 496, 240);
    double settled = brightness(wet + 3200, 512) / brightness(dry + 3200, 512);
    CHECK(peak > 1.2 && fabs(settled - 1.0) < 0.03);
    CHECK(rms(dry + OFF + 1600, 512) == 0 && rms(wet + OFF + 1600, 512) > 0.005);

    for (int slow = 0; slow <= 1; ++slow) {
        FmInstrument inst = start(&voice, RATE);
        const FmEvent e[] = {
            { 0, FM_PARAMETER, BOARO_MIX, 0 },
            { 0, FM_PARAMETER, BOARO_AMP_ATTACK_MS, slow ? 200 : 2 },
            { 0, FM_PARAMETER, BOARO_AMP_SUSTAIN, 1 }, { 0, FM_NOTE_ON, 57, 1 }
        };
        play(&inst, e, COUNT(e), slow ? wet : dry, END, 257);
    }
    CHECK(rms(wet + 240, 240) < rms(dry + 240, 240) * 0.3);
    CHECK(fabs(rms(wet + 4000, 512) / rms(dry + 4000, 512) - 1.0) < 0.01);
    FmInstrument inst = start(&voice, RATE);
    const FmEvent sustain[] = {
        { 0, FM_PARAMETER, BOARO_MIX, 0 }, { 0, FM_PARAMETER, BOARO_AMP_ATTACK_MS, 2 },
        { 0, FM_PARAMETER, BOARO_AMP_SUSTAIN, 0.25f },
        { 0, FM_PARAMETER, BOARO_AMP_DECAY_MS, 100 }, { 0, FM_NOTE_ON, 57, 1 }
    };
    play(&inst, sustain, COUNT(sustain), wet, END, 257);
    CHECK(fabs(rms(wet + 4000, 512) / rms(dry + 4000, 512) - 0.25) < 0.01);
    printf("  Filter contour bright/dry %.2f at attack peak, %.2f after decay\n", peak, settled);
}

static void replay_and_bounds(void)
{
    const FmEvent timeline[] = {
        { 0, FM_NOTE_ON, 42, 1 }, { 17, FM_NOTE_ON, 54, 0.7f },
        { 19, FM_PARAMETER, BOARO_MODE, BOARO_TORO }, { 37, FM_NOTE_ON, 42, 0.75f },
        { 220, FM_PARAMETER, BOARO_MODE, BOARO_TUBA }, { 220, FM_NOTE_OFF, 42, 0 },
        { 447, FM_PARAMETER, BOARO_MODE, BOARO_BASS }, { 449, FM_PARAMETER, BOARO_FILTER, 0.125f },
        { 513, FM_PARAMETER, BOARO_MODE, BOARO_VARIABLE }, { 514, FM_NOTE_OFF, 54, 0 }
    };
    Boaro voice;
    float whole[4096], split[4096];
    FmInstrument inst = start(&voice, RATE);
    play(&inst, timeline, COUNT(timeline), whole, COUNT(whole), FM_MAX_FRAMES);
    CHECK(boaro_active_note(&voice) == -1 && rms(whole + 2000, 512) == 0);
    inst = start(&voice, RATE);
    play(&inst, timeline, COUNT(timeline), split, COUNT(split), 37);
    CHECK(memcmp(whole, split, sizeof whole) == 0);

    const unsigned rates[] = { 8000, 96000 };
    for (size_t r = 0; r < COUNT(rates); ++r) {
        inst = start(&voice, rates[r]);
        for (int high = 0; high <= 1; ++high) {
            for (size_t i = 0; i < inst.parameter_count; ++i) {
                const FmParameter *p = &inst.parameters[i];
                if (p->id != BOARO_MODE)
                    parameter(&inst, p->id, high ? p->maximum : p->minimum);
            }
            const FmEvent e[] = {
                { 0, FM_PARAMETER, BOARO_MASTER, 1 }, { 0, FM_NOTE_ON, 0, 1 },
                { 511, FM_NOTE_ON, 127, 1 }, { 1777, FM_NOTE_OFF, 127, 0 },
                { 3073, FM_NOTE_OFF, 0, 0 }
            };
            play(&inst, e, COUNT(e), whole, COUNT(whole), 64);
            CHECK(boaro_active_note(&voice) == -1);
        }
    }
}

static void stored_filter(void)
{
    float samples[2][4096];
    for (int high = 0; high <= 1; ++high) {
        Boaro voice;
        FmInstrument inst = start(&voice, RATE);
        const FmEvent e[] = {
            { 0, FM_PARAMETER, BOARO_FILTER, 0.5f }, { 0, FM_NOTE_ON, 48, 1 },
            { 100, FM_PARAMETER, BOARO_CUTOFF, high ? 0.85f : 0.15f }
        };
        play(&inst, e, COUNT(e), samples[high], COUNT(samples[high]), 193);
        CHECK(current(&voice, BOARO_FILTER) == 0.5f);
    }
    CHECK(memcmp(samples[0], samples[1], 100 * sizeof(float)) == 0);
    CHECK(brightness(samples[1] + 3072, WINDOW) > 1.5 * brightness(samples[0] + 3072, WINDOW));
}

/* Compare a synthetic Variable sweep at fixed and increasing emphasis. Only
 * the order of the two gestures is shared with the documented reference. */
static void emphasis_and_filter(void)
{
    float low[8192], high[8192];
    for (int raised = 0; raised <= 1; ++raised) {
        Boaro voice;
        FmInstrument inst = start(&voice, RATE);
        const FmEvent e[] = {
            { 0, FM_PARAMETER, BOARO_FILTER, 1 }, { 0, FM_PARAMETER, BOARO_EMPHASIS, 0.21f },
            { 0, FM_NOTE_ON, 45, 1 }, { 1600, FM_PARAMETER, BOARO_EMPHASIS, raised ? 1 : 0.21f },
            { 4096, FM_PARAMETER, BOARO_FILTER, 0 }
        };
        play(&inst, e, COUNT(e), raised ? high : low, COUNT(low), 73);
    }
    const size_t window = 3072;
    float delta[WINDOW];
    for (size_t i = 0; i < WINDOW; ++i)
        delta[i] = high[window + i] - low[window + i];
    CHECK(memcmp(low, high, 1600 * sizeof(float)) == 0);
    CHECK(rms(delta, WINDOW) > 0.005);
    CHECK(brightness(high + window, WINDOW) > 1.5 * brightness(high + 7168, WINDOW));
}

static void pickup_after_recall(void)
{
    Boaro voice;
    FmInstrument inst = start(&voice, RATE);
    BoaroPickup knob = { 0 };
    FmEvent event;
    float block[8];

    parameter(&inst, BOARO_FILTER, 0.625f);
    CHECK(!boaro_pickup_sample(&knob, &voice, BOARO_FILTER, 0.2f, 0, &event));
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_FILTER, 0.9f, 3, &event));
    CHECK(event.offset == 3 && event.type == FM_PARAMETER && event.id == BOARO_FILTER);
    CHECK(event.value == 0.625f);
    play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    if (boaro_pickup_sample(&knob, &voice, BOARO_FILTER, 0.9f, 0, &event)) {
        CHECK(event.value == 0.625f);
        play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    }
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_FILTER, 0.91f, 0, &event));
    CHECK(event.value > 0.625f && event.value < 0.68f);
    play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    float target = current(&voice, BOARO_FILTER);

    parameter(&inst, BOARO_MODE, BOARO_TUBA);
    CHECK(!boaro_pickup_sample(&knob, &voice, BOARO_FILTER, 0.125f, 0, &event));
    CHECK(current(&voice, BOARO_FILTER) == target);
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_FILTER, 0.85f, 1, &event));
    CHECK(event.value == target);
    play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    CHECK(!boaro_pickup_sample(&knob, &voice, BOARO_CUTOFF, 0.0f, 0, &event));
    CHECK(!boaro_pickup_sample(&knob, &voice, BOARO_MASTER, NAN, 0, &event));

    /* A coarse crossing close to the end stop must not turn the last
     * millimeter of MASTER travel into a sudden jump to full volume. */
    parameter(&inst, BOARO_MASTER, 0.25f);
    CHECK(!boaro_pickup_sample(&knob, &voice, BOARO_MASTER, 0.1f, 0, &event));
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_MASTER, 0.999f, 0, &event));
    CHECK(event.value == 0.25f);
    play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_MASTER, 1, 0, &event));
    CHECK(event.value >= 0.25f && event.value < 0.252f);
    play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_MASTER, 0, 0, &event));
    CHECK(event.value == 0);
    play(&inst, &event, 1, block, COUNT(block), COUNT(block));
    CHECK(boaro_pickup_sample(&knob, &voice, BOARO_MASTER, 1, 0, &event));
    CHECK(event.value == 1);
}

int main(void)
{
    recalls();
    voices_and_globals();
    stored_filter();
    emphasis_and_filter();
    glides_and_octaves();
    oscillator_controls();
    contours();
    pickup_after_recall();
    replay_and_bounds();
    puts("PASS: 9 Phase 2 host test groups");
    return EXIT_SUCCESS;
}
