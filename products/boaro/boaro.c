#include "products/boaro/boaro.h"

#include <math.h>

/* Schema v1. The DSP defaults come from this same table. */
static const FmParameter parameters[] = {
    { BOARO_FILTER, "Filter", "normalized", 0.0f, 1.0f, 0.5f },
    { BOARO_MASTER, "MASTER", "linear gain", 0.0f, 1.0f, 0.5f },
    { BOARO_EMPHASIS, "Emphasis", "normalized", 0.0f, 1.0f, 0.0f }
};

static void apply_parameter(Boaro *voice, uint16_t id, float value)
{
    switch (id) {
    case BOARO_FILTER: {
        /* Original probe mapping: 80..4000 Hz, limited for low sample rates. */
        double cutoff = fmin(80.0 * pow(50.0, value), 0.40 * voice->sample_rate);
        voice->filter = value;
        voice->coefficient = 1.0 - exp(-6.283185307179586 * cutoff / voice->sample_rate);
        break;
    }
    case BOARO_MASTER:
        voice->master = value;
        break;
    case BOARO_EMPHASIS:
        voice->emphasis = value;
        break;
    }
}

bool boaro_init(Boaro *voice, unsigned sample_rate)
{
    if (!voice || sample_rate < 8000 || sample_rate > 96000)
        return false;

    *voice = (Boaro){ .sample_rate = sample_rate, .phase = { 0.0, 0.25 } };
    voice->attack_step = 1.0 / (0.005 * sample_rate);
    voice->release_step = 1.0 / (0.030 * sample_rate);
    for (size_t i = 0; i < sizeof parameters / sizeof parameters[0]; ++i)
        apply_parameter(voice, parameters[i].id, parameters[i].initial);
    return true;
}

int boaro_active_note(const Boaro *voice)
{
    return voice->held_count ? voice->held[voice->held_count - 1] : -1;
}

static void set_pitch(Boaro *voice, unsigned note)
{
    double hz = 440.0 * exp2(((double)note - 69.0) / 12.0);
    voice->increment[0] = fmin(0.45, hz / voice->sample_rate);
    /* The second saw is deliberately sharp by approximately five cents. */
    voice->increment[1] = fmin(0.45, 1.0028922878693671 * hz / voice->sample_rate);
    voice->velocity = voice->velocities[note];
}

static void apply_event(void *state, const FmEvent *event)
{
    Boaro *voice = state;
    if (event->type == FM_PARAMETER) {
        apply_parameter(voice, event->id, event->value);
        return;
    }

    /* Repeating a key promotes it. Releasing a non-held key has no effect. */
    int previous = boaro_active_note(voice);
    size_t index = 0;
    while (index < voice->held_count && voice->held[index] != event->id)
        ++index;
    if (index < voice->held_count) {
        --voice->held_count;
        for (; index < voice->held_count; ++index)
            voice->held[index] = voice->held[index + 1];
    }
    if (event->type == FM_NOTE_ON) {
        voice->held[voice->held_count++] = (uint8_t)event->id;
        voice->velocities[event->id] = event->value;
    }

    int next = boaro_active_note(voice);
    if (next >= 0 && (next != previous || event->type == FM_NOTE_ON))
        set_pitch(voice, (unsigned)next);
}

static double saw(double *phase, double increment)
{
    double sample = 2.0 * *phase - 1.0;
    *phase += increment;
    if (*phase >= 1.0)
        *phase -= 1.0;
    return sample;
}

static void render(void *state, float *mono, size_t frames)
{
    Boaro *voice = state;
    for (size_t i = 0; i < frames; ++i) {
        double a = saw(&voice->phase[0], voice->increment[0]);
        double b = saw(&voice->phase[1], voice->increment[1]);
        double input = 0.5 * (a + b) - 2.8 * voice->emphasis * voice->poles[3];
        /* Bounding excitation keeps every one-pole stage within [-1, 1]. */
        double stage = fmax(-1.0, fmin(1.0, input));
        for (size_t p = 0; p < 4; ++p) {
            voice->poles[p] += voice->coefficient * (stage - voice->poles[p]);
            stage = voice->poles[p];
        }

        /* Snap at the endpoint to absorb accumulated floating-point roundoff. */
        if (voice->held_count) {
            voice->envelope += voice->attack_step;
            if (voice->envelope >= 1.0 - 1e-12)
                voice->envelope = 1.0;
        } else {
            voice->envelope -= voice->release_step;
            if (voice->envelope <= 1e-12)
                voice->envelope = 0.0;
        }
        mono[i] = (float)(stage * voice->envelope * voice->velocity * voice->master);
    }
}

FmInstrument boaro_instrument(Boaro *voice)
{
    return (FmInstrument){
        .state = voice,
        .parameters = parameters,
        .parameter_count = sizeof parameters / sizeof parameters[0],
        .event = apply_event,
        .render = render
    };
}
