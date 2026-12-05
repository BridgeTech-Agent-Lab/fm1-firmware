#include "products/boaro/boaro.h"

#include <math.h>

bool boaro_init(Boaro *voice, unsigned sample_rate)
{
    if (!voice || sample_rate < 8000 || sample_rate > 96000)
        return false;

    *voice = (Boaro){ .sample_rate = sample_rate, .phase = { 0.0, 0.25 } };
    boaro_controls_init(voice);
    return true;
}

int boaro_active_note(const Boaro *voice)
{
    return voice->held_count ? voice->held[voice->held_count - 1] : -1;
}

static double note_hz(const Boaro *voice, int note)
{
    const float *p = boaro_patch(voice)->value;
    double octaves = (note - 69.0) / 12.0 + p[BOARO_TUNE_CENTS] / 1200.0;
    return 440.0 * exp2(octaves + p[BOARO_RANGE] + voice->octave);
}

static void set_pitch(Boaro *voice, double hz, unsigned glide_frames)
{
    voice->target_hz = hz;
    voice->glide_remaining = glide_frames;
    if (glide_frames)
        voice->glide_step = (hz - voice->pitch_hz) / glide_frames;
    else
        voice->pitch_hz = hz;
}

static void apply_event(void *state, const FmEvent *event)
{
    Boaro *voice = state;
    int previous = boaro_active_note(voice);
    if (event->type == FM_PARAMETER) {
        if (boaro_set_parameter(voice, event->id, event->value) && previous >= 0) {
            double hz = note_hz(voice, previous);
            /* Tuning, register and turning Glide off take effect on the held key. */
            if (hz != voice->target_hz || (!voice->glide && voice->glide_remaining))
                set_pitch(voice, hz, 0);
        }
        return;
    }

    /* Repeating a key promotes it. Removing it first leaves room even when
     * all 128 distinct MIDI notes are held. */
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
    if (next < 0) {
        voice->loudness_attacking = false;
        voice->filter_attacking = false;
        set_pitch(voice, voice->pitch_hz, 0); /* Finish the tail at the current pitch. */
        return;
    }
    voice->velocity = voice->velocities[next];
    if (next == previous)
        return;

    unsigned glide_frames = 0;
    if (previous < 0) {
        voice->loudness_attacking = true;
        voice->filter_attacking = true;
    } else if (voice->glide) {
        double ms = boaro_patch(voice)->value[BOARO_GLIDE_MS];
        glide_frames = (unsigned)lround(voice->sample_rate * ms / 1000.0);
    }
    set_pitch(voice, note_hz(voice, next), glide_frames);
}

/* Smooth the discontinuity over one sample on each side of the wrap (PolyBLEP). */
static double saw(double *phase, double increment)
{
    double sample = 2.0 * *phase - 1.0;
    if (*phase < increment) {
        double t = 1.0 - *phase / increment;
        sample += t * t;
    } else if (*phase > 1.0 - increment) {
        double t = 1.0 + (*phase - 1.0) / increment;
        sample -= t * t;
    }
    *phase += increment;
    if (*phase >= 1.0)
        *phase -= 1.0;
    return sample;
}

/* Linear full-scale contour rates. Snap roundoff at the segment endpoints. */
static double approach(double value, double target, double step)
{
    if (fabs(target - value) <= step + 1e-12)
        return target;
    return value + copysign(step, target - value);
}

static double contour(double level, bool *attacking, double attack_step,
                      double settled_level, double decay_step)
{
    if (*attacking) {
        level = approach(level, 1.0, attack_step);
        if (level == 1.0)
            *attacking = false;
        return level;
    }
    return approach(level, settled_level, decay_step);
}

static void render(void *state, float *mono, size_t frames)
{
    Boaro *voice = state;
    const float *p = boaro_patch(voice)->value;
    double rate = voice->sample_rate;
    double b_ratio = exp2(p[BOARO_B_INTERVAL] / 12.0 + p[BOARO_BEAT_CENTS] / 1200.0);
    double base_hz = 80.0 * pow(50.0, voice->filter) * exp2(4.0 * (p[BOARO_CUTOFF] - 0.5));
    double amp_attack = 1000.0 / (rate * p[BOARO_AMP_ATTACK_MS]);
    double decay_ms = voice->held_count || voice->decay ? p[BOARO_AMP_DECAY_MS] : 30.0;
    double amp_decay = 1000.0 / (rate * decay_ms);
    double sustain = voice->held_count ? p[BOARO_AMP_SUSTAIN] : 0.0;
    double filter_attack = 1000.0 / (rate * p[BOARO_CONTOUR_ATTACK_MS]);
    double filter_decay = 1000.0 / (rate * p[BOARO_CONTOUR_DECAY_MS]);

    for (size_t i = 0; i < frames; ++i) {
        if (voice->glide_remaining) {
            voice->pitch_hz += voice->glide_step;
            if (--voice->glide_remaining == 0)
                voice->pitch_hz = voice->target_hz;
        }
        double increment = voice->pitch_hz / rate;
        double a = saw(&voice->phase[0], fmin(0.45, increment));
        double b = saw(&voice->phase[1], fmin(0.45, b_ratio * increment));
        double mix = (1.0 - p[BOARO_MIX]) * a + p[BOARO_MIX] * b;

        voice->filter_envelope = contour(voice->filter_envelope, &voice->filter_attacking,
                                         filter_attack, 0.0, filter_decay);
        double cutoff = base_hz * exp2(3.0 * p[BOARO_CONTOUR_AMOUNT] * voice->filter_envelope);
        cutoff = fmax(20.0, fmin(0.40 * rate, cutoff));
        double coefficient = -expm1(-6.283185307179586 * cutoff / rate);
        double input = mix - 2.8 * p[BOARO_EMPHASIS] * voice->poles[3];
        /* Bounded excitation and convex one-pole updates keep the stages in [-1, 1]. */
        double stage = fmax(-1.0, fmin(1.0, input));
        for (size_t pole = 0; pole < 4; ++pole) {
            voice->poles[pole] += coefficient * (stage - voice->poles[pole]);
            stage = voice->poles[pole];
        }

        voice->envelope = contour(voice->envelope, &voice->loudness_attacking,
                                  amp_attack, sustain, amp_decay);
        mono[i] = (float)(stage * voice->envelope * voice->velocity * voice->master);
    }
}

FmInstrument boaro_instrument(Boaro *voice)
{
    return (FmInstrument){
        .state = voice,
        .parameters = boaro_parameters,
        .parameter_count = sizeof boaro_parameters / sizeof boaro_parameters[0],
        .event = apply_event,
        .render = render
    };
}
