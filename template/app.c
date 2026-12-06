/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
#include "fastmath.h"
#include "app.h"
#include <string.h>

enum {
    FM_NOTE_ON = 1,
    FM_NOTE_OFF = 2,
    FM_PARAMETER = 3,

    BOARO_FILTER = 1,
    BOARO_MASTER = 2,
    BOARO_EMPHASIS = 3,
    BOARO_CUTOFF = 4,
    BOARO_RANGE = 5,
    BOARO_GLIDE_MS = 6,
    BOARO_TUNE_CENTS = 7,
    BOARO_BEAT_CENTS = 8,
    BOARO_B_INTERVAL = 9,
    BOARO_MIX = 10,
    BOARO_AMP_ATTACK_MS = 11,
    BOARO_AMP_SUSTAIN = 12,
    BOARO_AMP_DECAY_MS = 13,
    BOARO_CONTOUR_AMOUNT = 14,
    BOARO_CONTOUR_ATTACK_MS = 15,
    BOARO_CONTOUR_DECAY_MS = 16,
    BOARO_MODE = 17,
    BOARO_GLIDE = 18,
    BOARO_DECAY = 19,
    BOARO_OCTAVE = 20
};

typedef enum { BOARO_VARIABLE = 0, BOARO_TORO = 1, BOARO_TUBA = 2, BOARO_BASS = 3 } BoaroMode;

typedef struct { float value[BOARO_CONTOUR_DECAY_MS + 1]; } BoaroPatch;

typedef struct {
    int sample_rate;
    uint8_t held[128];
    float velocities[128];
    uint32_t held_count;
    double phase[2], poles[4];
    double envelope, filter_envelope;
    double pitch_hz, target_hz, glide_step;
    uint32_t glide_remaining;
    int loudness_attacking, filter_attacking;
    float velocity;
    BoaroPatch variable;
    BoaroMode mode;
    float filter, master;
    int glide, decay, octave;
} Boaro;

static Boaro voice;
static const float defaults[] = {
    0, 0.5f, 0.5f, 0, 0.5f, 0, 120, 0, 5, 0, 0.5f, 5, 1, 30, 0, 12, 140, 0, 0, 0, 0
};
static const BoaroPatch fixed[] = {
    [BOARO_TORO - 1] = { .value = {
        [BOARO_EMPHASIS] = 0.32f, [BOARO_CUTOFF] = 0.62f, [BOARO_GLIDE_MS] = 140,
        [BOARO_BEAT_CENTS] = 8, [BOARO_MIX] = 0.53f, [BOARO_AMP_ATTACK_MS] = 6,
        [BOARO_AMP_SUSTAIN] = 0.84f, [BOARO_AMP_DECAY_MS] = 230,
        [BOARO_CONTOUR_AMOUNT] = 0.50f, [BOARO_CONTOUR_ATTACK_MS] = 9, [BOARO_CONTOUR_DECAY_MS] = 220
    } },
    [BOARO_TUBA - 1] = { .value = {
        [BOARO_EMPHASIS] = 0.17f, [BOARO_CUTOFF] = 0.45f, [BOARO_GLIDE_MS] = 80,
        [BOARO_BEAT_CENTS] = -3, [BOARO_B_INTERVAL] = 12, [BOARO_MIX] = 0.20f,
        [BOARO_AMP_ATTACK_MS] = 28, [BOARO_AMP_SUSTAIN] = 0.73f, [BOARO_AMP_DECAY_MS] = 155,
        [BOARO_CONTOUR_AMOUNT] = 0.31f, [BOARO_CONTOUR_ATTACK_MS] = 35, [BOARO_CONTOUR_DECAY_MS] = 160
    } },
    [BOARO_BASS - 1] = { .value = {
        [BOARO_EMPHASIS] = 0.12f, [BOARO_CUTOFF] = 0.31f, [BOARO_GLIDE_MS] = 95,
        [BOARO_BEAT_CENTS] = 2, [BOARO_B_INTERVAL] = -12, [BOARO_MIX] = 0.32f,
        [BOARO_AMP_ATTACK_MS] = 3, [BOARO_AMP_SUSTAIN] = 0.65f, [BOARO_AMP_DECAY_MS] = 100,
        [BOARO_CONTOUR_AMOUNT] = 0.63f, [BOARO_CONTOUR_ATTACK_MS] = 3, [BOARO_CONTOUR_DECAY_MS] = 68
    } }
};
static const char *say_a, *say_b;

static const BoaroPatch *patch(const Boaro *v) { return v->mode == BOARO_VARIABLE ? &v->variable : &fixed[v->mode - 1]; }
static int active_note(const Boaro *v) { return v->held_count ? v->held[v->held_count - 1] : -1; }
static double absd(double x) { return x < 0.0 ? -x : x; }
static double mind(double a, double b) { return a < b ? a : b; }
static double maxd(double a, double b) { return a > b ? a : b; }
static int32_t round_to_int(double x) { return (int32_t)(x < 0.0 ? x - 0.5 : x + 0.5); }
static double note_hz(const Boaro *v, int note)
{
    const float *p = patch(v)->value;
    double octaves = (note - 69.0) / 12.0 + p[BOARO_TUNE_CENTS] / 1200.0;
    return 440.0 * (double)fm_exp2f((float)(octaves + p[BOARO_RANGE] + v->octave));
}
static void set_pitch(Boaro *v, double hz, unsigned glide_frames)
{
    v->target_hz = hz;
    v->glide_remaining = glide_frames;
    if (glide_frames) v->glide_step = (hz - v->pitch_hz) / glide_frames;
    else v->pitch_hz = hz;
}
static double saw(double *phase, double increment)
{
    double sample = 2.0 * *phase - 1.0;
    if (*phase < increment) { double t = 1.0 - *phase / increment; sample += t * t; }
    else if (*phase > 1.0 - increment) { double t = 1.0 + (*phase - 1.0) / increment; sample -= t * t; }
    *phase += increment;
    if (*phase >= 1.0) *phase -= 1.0;
    return sample;
}
static double approach(double value, double target, double step)
{
    if (absd(target - value) <= step + 1e-12) return target;
    return value + (target >= value ? step : -step);
}
static double contour(double level, int *attacking, double attack_step, double settled_level, double decay_step)
{
    if (*attacking) {
        level = approach(level, 1.0, attack_step);
        if (level == 1.0) *attacking = 0;
        return level;
    }
    return approach(level, settled_level, decay_step);
}
static void apply_event(uint16_t type, uint16_t id, float value)
{
    int previous = active_note(&voice);
    if (type == FM_PARAMETER) {
        switch (id) {
        case BOARO_FILTER: voice.filter = value; break;
        case BOARO_MASTER: voice.master = value; break;
        case BOARO_MODE: voice.mode = (BoaroMode)round_to_int(value); break;
        case BOARO_GLIDE: voice.glide = value != 0; break;
        case BOARO_DECAY: voice.decay = value != 0; break;
        case BOARO_OCTAVE: voice.octave = round_to_int(value); break;
        default:
            if (voice.mode == BOARO_VARIABLE && id >= BOARO_EMPHASIS && id <= BOARO_CONTOUR_DECAY_MS)
                voice.variable.value[id] = value;
            break;
        }
        if (previous >= 0) set_pitch(&voice, note_hz(&voice, previous), 0);
        return;
    }
    size_t index = 0;
    while (index < voice.held_count && voice.held[index] != id) ++index;
    if (index < voice.held_count) {
        --voice.held_count;
        for (; index < voice.held_count; ++index) voice.held[index] = voice.held[index + 1];
    }
    if (type == FM_NOTE_ON) {
        voice.held[voice.held_count++] = (uint8_t)id;
        voice.velocities[id] = value;
    }
    int next = active_note(&voice);
    if (next < 0) {
        voice.loudness_attacking = 0;
        voice.filter_attacking = 0;
        voice.velocity = 0;
        set_pitch(&voice, 0.0, 0);
        return;
    }
    voice.velocity = voice.velocities[next];
    if (next != previous) {
        unsigned glide_frames = 0;
        if (voice.glide) glide_frames = (unsigned)round_to_int(voice.sample_rate * patch(&voice)->value[BOARO_GLIDE_MS] / 1000.0);
        if (glide_frames && previous >= 0) {
            double start = note_hz(&voice, previous), target = note_hz(&voice, next);
            set_pitch(&voice, start, glide_frames);
            voice.glide_step = (target - start) / glide_frames;
            voice.target_hz = target;
        } else {
            set_pitch(&voice, note_hz(&voice, next), 0);
        }
    }
    voice.loudness_attacking = 1;
    if (previous < 0) voice.filter_attacking = 1;
}
static void drain_midi(void)
{
    uint32_t pkt;
    int port;
    (void)port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24, id = d1;
        if (st == 0x90u && d1) apply_event(FM_NOTE_ON, id, d2 / 127.0f);
        else if (st == 0x80u || (st == 0x90u && !d1)) apply_event(FM_NOTE_OFF, id, 0.0f);
        else if (st == 0xB0u) {
            float v = d1 / 127.0f;
            switch (id) {
            case 1: apply_event(FM_PARAMETER, BOARO_FILTER, v); break;
            case 7: apply_event(FM_PARAMETER, BOARO_MASTER, v); break;
            case 20: apply_event(FM_PARAMETER, BOARO_MIX, v); break;
            case 21: apply_event(FM_PARAMETER, BOARO_FILTER, v); break;
            case 22: apply_event(FM_PARAMETER, BOARO_CUTOFF, v); break;
            case 23: apply_event(FM_PARAMETER, BOARO_EMPHASIS, v); break;
            case 24: apply_event(FM_PARAMETER, BOARO_RANGE, (float)(round_to_int(v * 2.0f) - 1.0f)); break;
            case 25: apply_event(FM_PARAMETER, BOARO_GLIDE_MS, 1.0f + v * 999.0f); break;
            case 26: apply_event(FM_PARAMETER, BOARO_TUNE_CENTS, (v - 0.5f) * 200.0f); break;
            case 27: apply_event(FM_PARAMETER, BOARO_BEAT_CENTS, (v - 0.5f) * 80.0f); break;
            case 28: apply_event(FM_PARAMETER, BOARO_B_INTERVAL, (v - 0.5f) * 24.0f); break;
            case 29: apply_event(FM_PARAMETER, BOARO_MIX, v); break;
            case 30: apply_event(FM_PARAMETER, BOARO_AMP_ATTACK_MS, 1.0f + v * 999.0f); break;
            case 31: apply_event(FM_PARAMETER, BOARO_AMP_SUSTAIN, v); break;
            case 32: apply_event(FM_PARAMETER, BOARO_AMP_DECAY_MS, 1.0f + v * 1999.0f); break;
            case 33: apply_event(FM_PARAMETER, BOARO_CONTOUR_AMOUNT, v); break;
            case 34: apply_event(FM_PARAMETER, BOARO_CONTOUR_ATTACK_MS, 1.0f + v * 999.0f); break;
            case 35: apply_event(FM_PARAMETER, BOARO_CONTOUR_DECAY_MS, 1.0f + v * 1999.0f); break;
            case 36: apply_event(FM_PARAMETER, BOARO_MODE, (float)round_to_int(v * 3.0f)); break;
            case 37: apply_event(FM_PARAMETER, BOARO_GLIDE, v >= 0.5f); break;
            case 38: apply_event(FM_PARAMETER, BOARO_DECAY, v >= 0.5f); break;
            case 39: apply_event(FM_PARAMETER, BOARO_OCTAVE, v >= 0.5f); break;
            default: break;
            }
        }
    }
}

void app_init(void)
{
    memset(&voice, 0, sizeof voice);
    voice.sample_rate = 44100;
    voice.filter = defaults[BOARO_FILTER];
    voice.master = defaults[BOARO_MASTER];
    for (uint16_t id = BOARO_EMPHASIS; id <= BOARO_CONTOUR_DECAY_MS; ++id)
        voice.variable.value[id] = defaults[id];
    voice.mode = BOARO_VARIABLE;
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const float *p = patch(&voice)->value;
    double rate = voice.sample_rate;
    double b_ratio = (double)fm_exp2f((float)(p[BOARO_B_INTERVAL] / 12.0 + p[BOARO_BEAT_CENTS] / 1200.0));
    double base_hz = 80.0 * (double)fm_powf(50.0f, voice.filter) * (double)fm_exp2f(4.0f * (p[BOARO_CUTOFF] - 0.5f));
    double amp_attack = 1000.0 / (rate * p[BOARO_AMP_ATTACK_MS]);
    double decay_ms = voice.held_count || voice.decay ? p[BOARO_AMP_DECAY_MS] : 30.0;
    double amp_decay = 1000.0 / (rate * decay_ms);
    double sustain = voice.held_count ? p[BOARO_AMP_SUSTAIN] : 0.0;
    double filter_attack = 1000.0 / (rate * p[BOARO_CONTOUR_ATTACK_MS]);
    double filter_decay = 1000.0 / (rate * p[BOARO_CONTOUR_DECAY_MS]);
    drain_midi();
    for (uint32_t i = 0; i < n; ++i) {
        if (voice.glide_remaining) {
            voice.pitch_hz += voice.glide_step;
            if (--voice.glide_remaining == 0) voice.pitch_hz = voice.target_hz;
        }
        double increment = voice.pitch_hz / rate;
        double a = saw(&voice.phase[0], mind(0.45, increment));
        double b = saw(&voice.phase[1], mind(0.45, b_ratio * increment));
        double mix = (1.0 - p[BOARO_MIX]) * a + p[BOARO_MIX] * b;
        voice.filter_envelope = contour(voice.filter_envelope, &voice.filter_attacking,
                                        filter_attack, 0.0, filter_decay);
        double cutoff = base_hz * (double)fm_exp2f(3.0f * p[BOARO_CONTOUR_AMOUNT] * (float)voice.filter_envelope);
        cutoff = maxd(20.0, mind(0.40 * rate, cutoff));
        double coefficient = (double)fm_expf((float)(-6.283185307179586 * cutoff / rate)) - 1.0;
        double input = mix - 2.8 * p[BOARO_EMPHASIS] * voice.poles[3];
        double stage = maxd(-1.0, mind(1.0, input));
        for (int pole = 0; pole < 4; ++pole) {
            voice.poles[pole] += coefficient * (stage - voice.poles[pole]);
            stage = voice.poles[pole];
        }
        voice.envelope = contour(voice.envelope, &voice.loudness_attacking,
                                 amp_attack, sustain, amp_decay);
        double s = stage * voice.envelope * voice.velocity * voice.master * (master_q12 / 4096.0);
        int32_t sample = (int32_t)round_to_int(s * 8388607.0);
        lr[2 * i] = sample;
        lr[2 * i + 1] = sample;
    }
}
void app_panic(void) {}
void app_ui_init(void) { lcd_fill(0, 0, 240, 240, C_BLACK); }
void app_frame(void) {}
void app_input_only(void) {}
void app_say(const char *a, const char *b) { say_a = a; say_b = b; }
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "note")) *got = active_note(&voice);
    else if (!strcmp(what, "mode")) *got = (int)voice.mode;
    else if (!strcmp(what, "held")) *got = (int)voice.held_count;
    else if (!strcmp(what, "filter")) *got = (int)round_to_int(voice.filter * 1000.0f);
    else if (!strcmp(what, "master")) *got = (int)round_to_int(voice.master * 1000.0f);
    else if (!strcmp(what, "env")) *got = (int)round_to_int(voice.envelope * 1000.0);
    else if (!strcmp(what, "filter_env")) *got = voice.held_count ? 1 : (int)round_to_int(voice.filter_envelope * 1000.0);
    else if (!strcmp(what, "app_name")) *got = (int)strlen(APP_NAME);
    else if (!strcmp(what, "said_a")) *got = say_a ? (int)strlen(say_a) : 0;
    else if (!strcmp(what, "said_b")) *got = say_b ? (int)strlen(say_b) : 0;
    else return 0;
    return 1;
}
