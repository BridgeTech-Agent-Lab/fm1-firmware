/* Original synthetic stimuli. All offsets count mono samples from block start. */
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

/* A second, trivial instrument makes event scheduling observable without DSP. */
typedef struct {
    float level;
    unsigned events;
} StepVoice;

static const FmParameter step_param = { 17, "level", "linear", 0, 1, 0 };

static void step_event(void *state, const FmEvent *event)
{
    StepVoice *step = state;
    step->level = event->value;
    step->events++;
}

static void step_render(void *state, float *mono, size_t frames)
{
    const StepVoice *step = state;
    for (size_t i = 0; i < frames; i++)
        mono[i] = step->level;
}

static FmInstrument step_instrument(StepVoice *state)
{
    return (FmInstrument){ state, &step_param, 1, step_event, step_render };
}

static void scheduler(void)
{
    StepVoice step = { 0 };
    FmInstrument instrument = step_instrument(&step);
    const FmEvent events[] = {
        { 0, FM_PARAMETER, 17, 0.25f }, { 2, FM_NOTE_ON, 20, 1 },
        { 2, FM_NOTE_OFF, 20, 0 }, { 4, FM_NOTE_ON, 60, 0.75f },
        { 6, FM_NOTE_OFF, 60, 0 }
    };
    const float expected[] = { 0.25f, 0.25f, 0, 0, 0.75f, 0.75f, 0 };
    float output[COUNT(expected)];
    CHECK(fm_render_block(&instrument, output, COUNT(output), events, COUNT(events)));
    CHECK(step.events == COUNT(events));
    for (size_t i = 0; i < COUNT(output); i++)
        CHECK(output[i] == expected[i]);
}

static void rejected(size_t frames, const FmEvent *events, size_t count)
{
    StepVoice step = { 0.25f, 0 };
    FmInstrument instrument = step_instrument(&step);
    float output[FM_MAX_FRAMES + 1];
    for (size_t i = 0; i < COUNT(output); i++)
        output[i] = -7;
    CHECK(!fm_render_block(&instrument, output, frames, events, count));
    CHECK(step.events == 0 && step.level == 0.25f);
    for (size_t i = 0; i < COUNT(output); i++)
        CHECK(output[i] == -7);
}

static void atomic_rejection(void)
{
    const FmEvent invalid[] = {
        { 0, FM_NOTE_OFF, 1, 0 },       /* offset precedes valid prefix */
        { 8, FM_NOTE_OFF, 1, 0 },       /* frame just outside block */
        { 3, (FmEventType)99, 1, 0 },
        { 3, FM_NOTE_ON, 128, 1 }, { 3, FM_NOTE_ON, 1, 0 },
        { 3, FM_NOTE_ON, 1, 1.01f }, { 3, FM_NOTE_OFF, 1, 0.5f },
        { 3, FM_PARAMETER, 18, 0 }, { 3, FM_PARAMETER, 17, -0.01f },
        { 3, FM_PARAMETER, 17, 1.01f }, { 3, FM_PARAMETER, 17, NAN },
        { 3, FM_NOTE_ON, 1, INFINITY }
    };
    for (size_t i = 0; i < COUNT(invalid); i++) {
        const FmEvent pair[] = { { 1, FM_NOTE_ON, 1, 1 }, invalid[i] };
        rejected(8, pair, COUNT(pair));
    }
    FmEvent too_many[FM_MAX_EVENTS + 1];
    for (size_t i = 0; i < COUNT(too_many); i++)
        too_many[i] = (FmEvent){ 0, FM_PARAMETER, 17, 0.5f };
    rejected(8, too_many, COUNT(too_many));
    rejected(8, NULL, 1);
    rejected(0, NULL, 0);
    rejected(FM_MAX_FRAMES + 1, NULL, 0);
}

static void finite_bounded(const float *samples, size_t n)
{
    for (size_t i = 0; i < n; i++)
        CHECK(isfinite(samples[i]) && fabsf(samples[i]) <= 1);
}

static FmInstrument init_voice(Boaro *voice, unsigned rate)
{
    CHECK(boaro_init(voice, rate));
    CHECK(boaro_active_note(voice) == -1);
    return boaro_instrument(voice);
}

static void partition_and_replay(void)
{
    const FmEvent events[] = {
        { 15, FM_NOTE_ON, 40, 1 }, { 33, FM_NOTE_ON, 52, 0.5f },
        { 64, FM_PARAMETER, BOARO_FILTER, 0.8f }, { 64, FM_NOTE_OFF, 52, 0 },
        { 127, FM_PARAMETER, BOARO_MASTER, 0.75f },
        { 254, FM_NOTE_OFF, 40, 0 }
    };
    const size_t ends[] = { 1, 15, 34, 64, 128, 254, 256 };
    float whole[256], replay[256], split[256];
    Boaro voice;
    FmInstrument instrument = init_voice(&voice, 48000);
    CHECK(fm_render_block(&instrument, whole, COUNT(whole), events, COUNT(events)));
    finite_bounded(whole, COUNT(whole));
    instrument = init_voice(&voice, 48000);
    CHECK(fm_render_block(&instrument, replay, COUNT(replay), events, COUNT(events)));
    CHECK(memcmp(whole, replay, sizeof(whole)) == 0);
    instrument = init_voice(&voice, 48000);
    size_t start = 0, event = 0;
    for (size_t i = 0; i < COUNT(ends); i++) {
        FmEvent local[COUNT(events)];
        size_t count = 0;
        while (event < COUNT(events) && events[event].offset < ends[i]) {
            local[count] = events[event++];
            local[count++].offset -= start;
        }
        CHECK(fm_render_block(&instrument, split + start, ends[i] - start, local, count));
        start = ends[i];
    }
    CHECK(event == COUNT(events) && memcmp(whole, split, sizeof(whole)) == 0);
}

static void keys_and_release(void)
{
    const FmEvent keys[] = {
        { 0, FM_NOTE_ON, 40, 0.5f }, { 0, FM_NOTE_ON, 52, 1 },
        { 0, FM_NOTE_ON, 40, 1 }, { 0, FM_NOTE_OFF, 41, 0 },
        { 0, FM_NOTE_OFF, 40, 0 }, { 0, FM_NOTE_OFF, 40, 0 },
        { 0, FM_NOTE_OFF, 52, 0 }
    };
    const int expected[] = { 40, 52, 40, 40, 52, 52, -1 };
    float block[256];
    Boaro voice;
    FmInstrument inst = init_voice(&voice, 48000);
    CHECK(fm_render_block(&inst, block, COUNT(block), NULL, 0));
    for (size_t i = 0; i < COUNT(block); i++)
        CHECK(block[i] == 0);
    for (size_t i = 0; i < COUNT(keys); i++) {
        CHECK(fm_render_block(&inst, block, COUNT(block), keys + i, 1));
        CHECK(boaro_active_note(&voice) == expected[i]);
        finite_bounded(block, COUNT(block));
        double peak = 0;
        for (size_t j = 0; j < COUNT(block); j++)
            peak = fmax(peak, fabs(block[j]));
        CHECK(peak > 0.0001);     /* Includes first release block at default MASTER. */
    }
    for (size_t i = 0; i < 7; i++)
        CHECK(fm_render_block(&inst, block, COUNT(block), NULL, 0));
    for (size_t i = 0; i < COUNT(block); i++)
        CHECK(block[i] == 0);     /* beyond the provisional 30 ms release */
}

static void rate_and_control_extremes(void)
{
    const unsigned rates[] = { 8000, 96000 };
    Boaro voice;
    CHECK(!boaro_init(&voice, 7999));
    CHECK(!boaro_init(&voice, 96001));
    for (size_t r = 0; r < COUNT(rates); r++) {
        FmInstrument inst = init_voice(&voice, rates[r]);
        float block[FM_MAX_FRAMES];
        for (unsigned cutoff = 0; cutoff <= 1; cutoff++) {
            const FmEvent controls[] = {
                { 0, FM_PARAMETER, BOARO_FILTER, (float)cutoff },
                { 0, FM_PARAMETER, BOARO_MASTER, 1 },
                { 0, FM_PARAMETER, BOARO_EMPHASIS, 1 }
            };
            CHECK(fm_render_block(&inst, block, COUNT(block), controls, COUNT(controls)));
            finite_bounded(block, COUNT(block));
            FmEvent keys[128];
            for (size_t k = 0; k < COUNT(keys); k++)
                keys[k] = (FmEvent){ 8 * k, FM_NOTE_ON, (uint16_t)k, 1 };
            CHECK(fm_render_block(&inst, block, COUNT(block), keys, COUNT(keys)));
            CHECK(boaro_active_note(&voice) == 127);
            finite_bounded(block, COUNT(block));
            for (size_t k = 0; k < COUNT(keys); k++)
                keys[k] = (FmEvent){ 8 * k, FM_NOTE_OFF, (uint16_t)(127 - k), 0 };
            CHECK(fm_render_block(&inst, block, COUNT(block), keys, COUNT(keys)));
            CHECK(boaro_active_note(&voice) == -1);
            finite_bounded(block, COUNT(block));
        }
    }
}

enum { WINDOW = 4096 };

static void held_a4(float filter, float master, float *samples)
{
    const FmEvent onset[] = {
        { 0, FM_PARAMETER, BOARO_FILTER, filter },
        { 0, FM_PARAMETER, BOARO_MASTER, master },
        { 0, FM_NOTE_ON, 69, 1 }
    };
    Boaro voice;
    FmInstrument inst = init_voice(&voice, 48000);
    float attack[FM_MAX_FRAMES];
    CHECK(fm_render_block(&inst, attack, COUNT(attack), onset, COUNT(onset)));
    for (size_t i = 0; i < WINDOW; i += FM_MAX_FRAMES)
        CHECK(fm_render_block(&inst, samples + i, FM_MAX_FRAMES, NULL, 0));
    finite_bounded(samples, WINDOW);
}

/* First-difference energy divided by signal energy weights high frequencies. */
static double brightness(const float *samples)
{
    double sum = 0, change = 0;
    for (size_t i = 1; i < WINDOW; i++) {
        const double delta = samples[i] - samples[i - 1];
        sum += (double)samples[i] * samples[i];
        change += delta * delta;
    }
    CHECK(sum > 0);
    return change / sum;
}

static void signal_and_controls(void)
{
    float bright[WINDOW], dark[WINDOW], muted[WINDOW];
    held_a4(1, 1, bright);
    held_a4(0, 1, dark);
    held_a4(1, 0, muted);
    for (size_t i = 0; i < WINDOW; i++)
        CHECK(muted[i] == 0);
    const double bright_ratio = brightness(bright) / brightness(dark);
    CHECK(bright_ratio > 1.5);

    /* Compare one period throughout a settled window at 48 kHz. Search across
     * MIDI notes on either side of A4. This is a host regression tolerance. */
    double best_error = INFINITY;
    unsigned best_lag = 0;
    for (unsigned lag = 75; lag <= 150; lag++) {
        double error = 0;
        for (size_t i = 150; i < WINDOW; i++) {
            const double delta = bright[i] - bright[i - lag];
            error += delta * delta;
        }
        if (error < best_error) {
            best_error = error;
            best_lag = lag;
        }
    }
    CHECK(best_lag > 0);
    const double measured_hz = 48000.0 / best_lag;
    CHECK(fabs(measured_hz - 440) <= 0.02 * 440);
    printf("  A4 %.2f Hz, bright/dark normalized difference-energy ratio %.2f\n",
           measured_hz, bright_ratio);
}

int main(void)
{
    scheduler();
    atomic_rejection();
    partition_and_replay();
    keys_and_release();
    rate_and_control_extremes();
    signal_and_controls();
    puts("PASS: 6 host test groups");
    return 0;
}
