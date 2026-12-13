/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"

#include <stddef.h>
#include "touch.h"
#include "version.h"
#include "build_id.h"
#include "ui/boaro_ui_assets.h"
#include "ui/boaro_geddy_foot_assets.h"
#include "ui/boaro_splash_assets.h"

enum { BOARO_WAVEFORM_POINTS = 64 };

typedef struct {
    uint32_t phase;
    uint32_t phase_increment;
    uint32_t target_phase_increment;
    uint32_t phase_b;
    uint32_t phase_increment_b;
    uint32_t target_phase_increment_b;
    uint32_t glide_remaining;
    uint32_t envelope;
    uint32_t envelope_b;
    uint8_t envelope_stage;
    /* The Toro signal path has one VCF after the oscillator mixer. */
    int32_t filter_state[4];
    uint32_t filter_envelope;
    uint8_t filter_stage;
    uint32_t debug_filter_q16;
    uint32_t debug_filter_feedback_q16;
    uint32_t debug_filter_envelope;
    uint32_t debug_filter_output_peak;
    uint32_t debug_audio_output_peak;
    int note;
    int gate;
    uint8_t held[128];
    uint8_t held_source[128];
    uint8_t midi_held[128];
    uint32_t held_count;
    uint32_t touch_keys;
    int16_t touch_notes[NKEYS];
    uint32_t buttons;
    int32_t encoders[NE];
    int32_t page_values[2][NE];
    int8_t encoder_direction[NE];
    uint8_t encoder_run[NE];
    uint8_t encoder_idle[NE];
    int32_t variable_values[2][NE];
    uint8_t page;
    uint8_t mode;
    uint8_t glide;
    uint8_t decay;
    uint8_t performance_octave;
    uint8_t product_screen;
    uint8_t credits_page;
    uint8_t midi_channel;
    uint8_t midi_page;
    uint16_t glo_hold_frames;
    uint8_t glo_hold_triggered;
    uint16_t play_hold_frames;
    uint8_t play_hold_triggered;
    uint8_t geddy_foot;
    uint16_t settings_save_delay;
    uint8_t settings_save_pending;
    uint32_t led_buttons;
    uint32_t led_keys;
    uint16_t edit_hold_frames;
    uint8_t edit_hold_triggered;
    uint8_t developer_ui;
    uint8_t boot_sampled;
    uint8_t waveform[BOARO_WAVEFORM_POINTS];
    uint8_t waveform_write;
    uint8_t waveform_divider;
    uint32_t waveform_serial;
    uint32_t envelope_serial;
    uint32_t filter_serial;
} BoaroOscillator;

static BoaroOscillator voice;

enum { BOARO_PAGE_PITCH = 0, BOARO_PAGE_FILTER = 1 };
enum { BOARO_VARIABLE = 0, BOARO_TORO = 1, BOARO_TUBA = 2, BOARO_BASS = 3 };
enum { BOARO_BIPOLAR_MIN = -64, BOARO_BIPOLAR_MAX = 63 };
enum { BOARO_UNIPOLAR_MIN = 0, BOARO_UNIPOLAR_MAX = 127 };
enum { BOARO_PEDAL_LOW = 17 };
/* External MIDI follows BoarO's complete two-position pedal range rather
 * than the currently selected half-range: LOW is 17..43 and HIGH is 29..55.
 * Keeping this as one fixed union means a MIDI controller cannot reintroduce
 * the piano-wide high register that this instrument deliberately avoids. */
enum { BOARO_MIDI_LOW = BOARO_PEDAL_LOW, BOARO_MIDI_HIGH = 55 };
enum { BOARO_ENV_IDLE = 0, BOARO_ENV_ATTACK = 1, BOARO_ENV_SUSTAIN = 2, BOARO_ENV_DECAY_RELEASE = 3 };
enum { BOARO_FILTER_IDLE = 0, BOARO_FILTER_ATTACK = 1, BOARO_FILTER_DECAY = 2 };
enum { BOARO_AUDIO_RATE = 44100, BOARO_ENV_SCALE = 256, BOARO_ENV_MAX = 65535 * BOARO_ENV_SCALE };
enum { BOARO_EDIT_HOLD_FRAMES = 90 };
enum { BOARO_ENCODER_IDLE_RESET_FRAMES = 1 };
enum { BOARO_FIXED_FILTER_MIN_Q16 = 2048 };
enum { BOARO_DEFAULT_BIG_FILTER = 127 };
enum { BOARO_MIDI_CHANNEL_MIN = 0, BOARO_MIDI_CHANNEL_MAX = 15,
       BOARO_DEFAULT_MIDI_CHANNEL = 0 };
enum { BOARO_GLO_HOLD_FRAMES = 90 };
enum { BOARO_PLAY_HOLD_FRAMES = 90 };
enum { BOARO_SOURCE_TOUCH = 1, BOARO_SOURCE_MIDI = 2 };
enum { BOARO_SETTINGS_SAVE_DELAY_FRAMES = 30 };
/* fm1-base app_render() samples use a signed 24-bit render range. The
 * filtered BoarO signal is kept in a smaller internal range, so the final
 * master stage restores the eight-bit fractional headroom before handing it
 * to the platform. Keep one bit of margin below signed 24-bit full scale. */
enum { BOARO_OUTPUT_SHIFT = 4, BOARO_OUTPUT_INTERMEDIATE_MAX = 524287,
       BOARO_OUTPUT_MAX = 8388607 };

static const char *const mode_name[] = {"VARIABLE", "TORO", "TUBA", "BASS"};
static const char *const boaro_build_id = BOARO_BUILD_LABEL;
static const char *const envelope_stage_name[] = {"IDLE", "ATTACK", "SUSTAIN", "RELEASE"};
static const char *const page1_name[NE] = {"TUNE", "BEAT", "GLIDE", "B FREQ", "ATTACK", "SUSTAIN", "DECAY"};
static const char *const page2_name[NE] = {"CUTOFF", "FILTER", "B-MIX-A", "EMPHASIS", "CONTOUR", "F ATTACK", "F DECAY"};

/* Phase increments for C0 through B0 at the native FM-1 audio rate. */
static const uint32_t semitone_increment[12] = {
    1592507u, 1687203u, 1787529u, 1893821u,
    2006434u, 2125742u, 2252146u, 2386065u,
    2527948u, 2678268u, 2837526u, 3006254u
};

/* Stored encoder states. Page 2 role 1 is the global Big Filter and is
 * preserved across preset recall rather than owned by a fixed preset. */
static const int32_t preset_values[4][2][NE] = {
    [BOARO_VARIABLE] = {
        {0, 16, 18, 3, 0, 127, 25},
        {25, 127, 0, 51, 127, 64, 0}
    },
    [BOARO_TORO] = {
        {0, 13, 18, -39, 0, 86, 50},
        {64, 127, 0, 27, 50, 48, 24}
    },
    [BOARO_TUBA] = {
        {0, 13, 18, -39, 0, 86, 50},
        {16, 127, -64, 44, 67, 76, 75}
    },
    [BOARO_BASS] = {
        {0, 13, 18, -39, 0, 86, 50},
        {17, 127, 0, 29, 102, 27, 0}
    }
};

#define BOARO_SETTINGS_MAGIC 0x424F4152u /* "BOAR" */
#define BOARO_SETTINGS_VERSION 1u

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t mode;
    uint8_t midi_channel;
    int32_t variable_values[2][NE];
} boaro_settings_t;

static uint32_t note_phase_increment(int note)
{
    int octave = note / 12;
    return semitone_increment[note % 12] << octave;
}

static int32_t boaro_clamp(int32_t value, int32_t low, int32_t high)
{
    return value < low ? low : value > high ? high : value;
}

static int32_t boaro_output_sample(int32_t filtered, uint32_t master)
{
    int32_t sample = (filtered * (int32_t)master) >> 8;

    /* Bound before restoring the render-scale bits so an unstable resonance
     * cannot wrap the embedded 32-bit output arithmetic. */
    sample = boaro_clamp(sample, -BOARO_OUTPUT_INTERMEDIATE_MAX,
                         BOARO_OUTPUT_INTERMEDIATE_MAX);
    sample <<= BOARO_OUTPUT_SHIFT;
    return boaro_clamp(sample, -BOARO_OUTPUT_MAX, BOARO_OUTPUT_MAX);
}

static void copy_page_values(int32_t destination[2][NE], const int32_t source[2][NE])
{
    for (uint32_t page = 0; page < 2u; ++page)
        for (uint32_t role = 0; role < NE; ++role)
            destination[page][role] = source[page][role];
}

/* Multiply a Q0.32 phase increment by a Q0.16 fraction without requiring a
 * target 64-bit runtime helper. */
static uint32_t phase_increment_fraction(uint32_t value, uint32_t fraction)
{
    return (value >> 16) * fraction
        + (((value & 0xFFFFu) * fraction) >> 16);
}

/* Multiply a bounded signed value by a Q16 fraction without relying on
 * overflowing signed 32-bit arithmetic. The target has no 64-bit runtime
 * helper in this build, so split the value at the binary point instead. */
static int32_t filter_q16_multiply(int32_t value, uint32_t fraction)
{
    int negative = value < 0;
    uint32_t magnitude = negative
        ? (uint32_t)(-(value + 1)) + 1u : (uint32_t)value;
    uint32_t product = (magnitude >> 16) * fraction
        + (((magnitude & 0xFFFFu) * fraction) >> 16);

    return negative ? -(int32_t)product : (int32_t)product;
}

static uint32_t boaro_abs_sample(int32_t value)
{
    return value < 0 ? (uint32_t)(-(value + 1)) + 1u : (uint32_t)value;
}

static int32_t b_interval_q16(void)
{
    int32_t control = boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][3], -64, 63);

    /* The physical control is intentionally asymmetric: -4 semitones at the
     * bottom, +6 at its midpoint, and +26 at the top. */
    if (control <= 0)
        return -4 * 65536 + ((control + 64) * 10 * 65536) / 64;
    return 6 * 65536 + (control * 20 * 65536) / 63;
}

/* Tune is a shared oscillator offset: the panel's ±1.5-semitone range. */
static int32_t tune_interval_q16(void)
{
    int32_t control = boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][0], -64, 63);
    const int32_t range = 3 * 32768;

    return control <= 0 ? control * range / 64 : control * range / 63;
}

/* Beat is a fine frequency scale for oscillator B: the panel's ±2% range. */
static uint32_t beat_scale_q16(void)
{
    int32_t control = boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][1], -64, 63);
    const int32_t range = 1311; /* 2% of 65536, rounded */
    int32_t delta = control <= 0 ? control * range / 64 : control * range / 63;

    return (uint32_t)(65536 + delta);
}

static int32_t beat_basis_points(void)
{
    int32_t control = boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][1], -64, 63);

    return control <= 0 ? control * 200 / 64 : control * 200 / 63;
}

static int32_t q16_round_to_int(int32_t value)
{
    return value >= 0
        ? (value + 32768) / 65536
        : -((-value + 32768) / 65536);
}

static uint32_t note_phase_increment_fractional(int note, int32_t interval_q16)
{
    int32_t whole = interval_q16 / 65536;
    int32_t fraction = interval_q16 % 65536;
    int base;
    uint32_t lower, upper;

    if (fraction < 0) {
        --whole;
        fraction += 65536;
    }
    base = boaro_clamp(note + whole, 0, 127);
    lower = note_phase_increment(base);
    upper = base < 127 ? note_phase_increment(base + 1) : lower;
    return lower + phase_increment_fraction(upper - lower, (uint32_t)fraction);
}

static uint32_t envelope_time_step(uint32_t milliseconds)
{
    uint32_t samples = (milliseconds * BOARO_AUDIO_RATE + 999u) / 1000u;
    uint32_t step = BOARO_ENV_MAX / samples;
    return step ? step : 1u;
}

static void encoder_bounds(uint32_t page, uint32_t role, int32_t *low, int32_t *high)
{
    int bipolar = (page == BOARO_PAGE_PITCH && (role == 0u || role == 1u || role == 3u))
        || (page == BOARO_PAGE_FILTER && role == 2u);
    *low = bipolar ? BOARO_BIPOLAR_MIN : BOARO_UNIPOLAR_MIN;
    *high = bipolar ? BOARO_BIPOLAR_MAX : BOARO_UNIPOLAR_MAX;
}

static int settings_valid(const boaro_settings_t *saved)
{
    if (saved->magic != BOARO_SETTINGS_MAGIC
        || saved->version != BOARO_SETTINGS_VERSION
        || saved->mode > BOARO_BASS
        || saved->midi_channel > BOARO_MIDI_CHANNEL_MAX)
        return 0;
    for (uint32_t page = 0; page < 2u; ++page) {
        for (uint32_t role = 0; role < NE; ++role) {
            int32_t low, high;
            encoder_bounds(page, role, &low, &high);
            if (saved->variable_values[page][role] < low
                || saved->variable_values[page][role] > high)
                return 0;
        }
    }
    return 1;
}

static void settings_capture(boaro_settings_t *saved)
{
    if (voice.mode == BOARO_VARIABLE)
        copy_page_values(voice.variable_values, voice.page_values);
    saved->magic = BOARO_SETTINGS_MAGIC;
    saved->version = BOARO_SETTINGS_VERSION;
    saved->mode = voice.mode;
    saved->midi_channel = voice.midi_channel;
    copy_page_values(saved->variable_values, voice.variable_values);
    /* Big Filter is a global performance control, not part of the saved
     * Variable patch. Keep it out of the record even though it shares the
     * page-value matrix internally. */
    saved->variable_values[BOARO_PAGE_FILTER][1] = BOARO_DEFAULT_BIG_FILTER;
}

static void settings_save(void)
{
    boaro_settings_t saved;
    settings_capture(&saved);
    (void)plat_store_save(OBJ_SETTINGS, &saved, sizeof saved);
}

static void settings_save_deferred(void)
{
    voice.settings_save_pending = 1;
    voice.settings_save_delay = BOARO_SETTINGS_SAVE_DELAY_FRAMES;
}

static void drain_deferred_settings_save(void)
{
    if (!voice.settings_save_pending)
        return;
    if (voice.settings_save_delay) {
        --voice.settings_save_delay;
        return;
    }
    settings_save();
    voice.settings_save_pending = 0;
}

static void settings_load(void)
{
    boaro_settings_t saved;
    if (plat_store_load(OBJ_SETTINGS, &saved, sizeof saved) != (int)sizeof saved
        || !settings_valid(&saved))
        return;
    voice.mode = saved.mode;
    voice.midi_channel = saved.midi_channel;
    copy_page_values(voice.variable_values, saved.variable_values);
    if (voice.mode == BOARO_VARIABLE)
        copy_page_values(voice.page_values, voice.variable_values);
    else
        copy_page_values(voice.page_values, preset_values[voice.mode]);
    voice.page_values[BOARO_PAGE_FILTER][1] = BOARO_DEFAULT_BIG_FILTER;
    voice.page = voice.mode == BOARO_VARIABLE ? BOARO_PAGE_PITCH : BOARO_PAGE_FILTER;
}

static uint32_t glide_time_samples(void)
{
    uint32_t control = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_PITCH][2], 0, 127);
    uint32_t milliseconds = 1u + (control * 499u) / 127u;
    uint32_t samples = (milliseconds * BOARO_AUDIO_RATE + 999u) / 1000u;
    return samples ? samples : 1u;
}

static void set_pitch_target(int immediate)
{
    uint32_t target_a, target_b;
    int target_changed;

    if (voice.note < 0)
        return;

    target_a = note_phase_increment_fractional(voice.note, tune_interval_q16());
    target_b = phase_increment_fraction(
        note_phase_increment_fractional(voice.note, tune_interval_q16() + b_interval_q16()),
        beat_scale_q16());
    target_changed = voice.target_phase_increment != target_a
        || voice.target_phase_increment_b != target_b;
    voice.target_phase_increment = target_a;
    voice.target_phase_increment_b = target_b;
    if (immediate || !voice.glide || !voice.phase_increment) {
        voice.phase_increment = voice.target_phase_increment;
        voice.phase_increment_b = voice.target_phase_increment_b;
        voice.glide_remaining = 0;
    } else if (target_changed && (voice.phase_increment != voice.target_phase_increment
                                  || voice.phase_increment_b != voice.target_phase_increment_b)) {
        voice.glide_remaining = glide_time_samples();
    }
}

static uint32_t approach_increment(uint32_t current, uint32_t target, uint32_t remaining)
{
    uint32_t difference, step;

    if (current == target)
        return target;
    difference = current < target ? target - current : current - target;
    step = (difference + remaining - 1u) / remaining;
    if (!step)
        step = 1u;
    if (difference <= step)
        return target;
    return current < target ? current + step : current - step;
}

static void advance_pitch(void)
{
    if (!voice.glide_remaining) {
        voice.phase_increment = voice.target_phase_increment;
        voice.phase_increment_b = voice.target_phase_increment_b;
        return;
    }
    voice.phase_increment = approach_increment(
        voice.phase_increment, voice.target_phase_increment, voice.glide_remaining);
    voice.phase_increment_b = approach_increment(
        voice.phase_increment_b, voice.target_phase_increment_b, voice.glide_remaining);
    --voice.glide_remaining;
}

static void recall_mode(uint8_t mode)
{
    int32_t big_filter = voice.page_values[BOARO_PAGE_FILTER][1];

    if (voice.mode == BOARO_VARIABLE)
        copy_page_values(voice.variable_values, voice.page_values);
    voice.mode = mode;
    if (mode == BOARO_VARIABLE)
        copy_page_values(voice.page_values, voice.variable_values);
    else
        copy_page_values(voice.page_values, preset_values[mode]);
    voice.page_values[BOARO_PAGE_FILTER][1] = big_filter;
    voice.page = mode == BOARO_VARIABLE ? BOARO_PAGE_PITCH : BOARO_PAGE_FILTER;
    set_pitch_target(0);
}

static void select_mode(uint8_t mode)
{
    recall_mode(mode);
    /* Preset changes are the deliberate persistence boundary. Defer the
     * physical write until the encoder gesture settles so rapid patch
     * browsing cannot issue one flash write per detent. */
    settings_save_deferred();
}

static void cycle_mode_steps(int32_t steps)
{
    int next = ((int)voice.mode + steps) % (BOARO_BASS + 1);
    if (next < BOARO_VARIABLE)
        next += BOARO_BASS + 1;
    select_mode((uint8_t)next);
}

static void envelope_parameters(uint32_t *attack_step, uint32_t *sustain_level, uint32_t *decay_step)
{
    uint32_t attack = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][4], 0, 127);
    uint32_t sustain = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][5], 0, 127);
    uint32_t decay = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][6], 0, 127);
    uint32_t attack_ms = 5u + (attack * 555u) / 127u;
    uint32_t decay_ms = voice.decay
        ? 50u + (decay * 2750u) / 127u
        : 5u + (decay * 245u) / 127u;

    *attack_step = envelope_time_step(attack_ms);
    *sustain_level = sustain * 512u * BOARO_ENV_SCALE;
    *decay_step = envelope_time_step(decay_ms);
}

static void filter_parameters(uint32_t *attack_step, uint32_t *decay_step,
                              uint32_t *contour_amount)
{
    uint32_t attack = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_FILTER][5], 0, 127);
    uint32_t decay = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_FILTER][6], 0, 127);
    uint32_t amount = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_FILTER][4], 0, 127);
    uint32_t attack_ms = 5u + (attack * 51u) / 127u;
    uint32_t decay_ms = 50u + (decay * 2750u) / 127u;

    uint32_t attack_samples = (attack_ms * BOARO_AUDIO_RATE + 999u) / 1000u;
    uint32_t decay_samples = (decay_ms * BOARO_AUDIO_RATE + 999u) / 1000u;

    *attack_step = 65535u / attack_samples;
    *decay_step = 65535u / decay_samples;
    if (!*attack_step)
        *attack_step = 1u;
    if (!*decay_step)
        *decay_step = 1u;
    *contour_amount = amount * 65535u / 127u;
}

/* Cutoff and Big Filter are two controls for one VCF cutoff path. Variable
 * mode preserves the calibrated hardware interaction: Cutoff establishes the
 * main opening, while Big Filter uses at most half of the remaining headroom.
 * Fixed presets hide Cutoff, so Big Filter becomes a macro over the preset's
 * baseline opening. At Big Filter=127 that baseline is unchanged; at zero it
 * reaches the small non-zero minimum used by the hardware model. */
static uint32_t filter_manual_q16(void)
{
    uint32_t cutoff = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_FILTER][0], 0, 127);
    uint32_t big_filter = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_FILTER][1], 0, 127);
    uint32_t cutoff_q16 = cutoff * 65535u / 127u;
    uint32_t big_filter_q16 = big_filter * 65535u / 127u;
    if (voice.mode != BOARO_VARIABLE) {
        uint32_t fixed_baseline = cutoff_q16
            + ((65535u - cutoff_q16) >> 1);
        uint32_t baseline_q16 = 512u
            + (fixed_baseline * (32768u - 512u) >> 16);
        uint32_t big_scale_q16 = big_filter >= 127u
            ? 65536u : (big_filter * 65536u) / 127u;

        return BOARO_FIXED_FILTER_MIN_Q16
            + ((baseline_q16 - BOARO_FIXED_FILTER_MIN_Q16) * big_scale_q16 >> 16);
    }
    uint32_t variable_openness = cutoff_q16
        + (((65535u - cutoff_q16) * big_filter_q16) >> 17);
    uint32_t span = 32768u - 512u;

    return 512u + (variable_openness * span + 32767u) / 65536u;
}

/* Emphasis is resonance, not a linear level control. A squared response keeps
 * the lower range tame while allowing the top of the control to approach the
 * feedback gain needed for ladder-style self-oscillation. The gain is kept
 * separate from Big Filter: Big Filter changes cutoff headroom, not Q. The
 * eight-times ceiling is intentional: R44 reached audible resonance but did
 * not sustain oscillation on the hardware. */
static uint32_t filter_feedback_q16(void)
{
    uint32_t control = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_FILTER][3], 0, 127);
    /* Preserve the full visible encoder range while keeping the effective
     * resonance below the currently observed aliasing boundary. */
    uint32_t emphasis = (control * 104u) / 127u;
    uint32_t emphasis_q16 = emphasis * 65535u / 127u;
    uint32_t curve = (emphasis_q16 * emphasis_q16) >> 16;

    return curve * 8u;
}

/* Smooth the nonlinear transfer used by each ladder stage and its feedback
 * tap. The cubic section is identity-like at low levels, then transitions to
 * a bounded tail with a zero slope at the upper limit. */
static int32_t filter_ladder_shape(int32_t value)
{
    const uint32_t limit = 65535u;
    const uint32_t double_limit = limit * 2u;
    int negative = value < 0;
    uint32_t magnitude = negative
        ? (uint32_t)(-(value + 1)) + 1u : (uint32_t)value;
    uint32_t shaped;

    if (magnitude <= limit) {
        uint32_t square = (magnitude * magnitude) >> 16;
        uint32_t cubic = (square * magnitude) >> 16;
        shaped = magnitude - (cubic >> 3);
    } else if (magnitude < double_limit) {
        uint32_t offset = magnitude - limit;
        uint32_t offset_square = (offset * offset) >> 16;
        uint32_t tail = ((5u * offset) >> 3)
            - ((5u * offset_square) >> 4);
        shaped = (7u * limit) / 8u + tail;
    } else {
        shaped = (19u * limit) / 16u;
    }
    return negative ? -(int32_t)shaped : (int32_t)shaped;
}

/* Return numerator / denominator in Q16.16 without 64-bit division. Both
 * arguments are non-negative and numerator is no greater than denominator. */
static uint32_t ratio_q16(uint32_t numerator, uint32_t denominator)
{
    uint32_t result = 0;

    for (uint32_t bit = 0; bit < 16u; ++bit) {
        numerator <<= 1;
        result <<= 1;
        if (numerator >= denominator) {
            numerator -= denominator;
            result |= 1u;
        }
    }
    return result;
}

/* Fixed-point PolyBLEP correction for the saw discontinuity. The phase and
 * increment are Q0.32; the intermediate correction uses Q16.16. */
static int32_t poly_blep(uint32_t phase, uint32_t increment)
{
    const uint32_t one = 65536u;
    uint32_t x, square;
    int32_t correction;

    if (!increment)
        return 0;
    if (phase < increment) {
        x = ratio_q16(phase, increment);
        square = (x * x) >> 16;
        correction = (int32_t)(2u * x) - (int32_t)square - (int32_t)one;
        return correction >> 1;
    }
    if (phase > 0xFFFFFFFFu - increment) {
        x = ratio_q16(~phase + 1u, increment);
        square = (x * x) >> 16;
        correction = (int32_t)square - (int32_t)(2u * x) + (int32_t)one;
        return correction >> 1;
    }
    return 0;
}

static void note_event(int on, int note, uint8_t source)
{
    if (note < 0 || note > 127)
        return;

    if (on) {
        int was_gate = voice.gate;
        int was_releasing = voice.envelope_stage == BOARO_ENV_DECAY_RELEASE;
        if (!voice.gate) {
            voice.envelope = 0;
            voice.envelope_b = 0;
            voice.envelope_stage = BOARO_ENV_ATTACK;
            voice.filter_envelope = 0;
            voice.filter_stage = BOARO_FILTER_ATTACK;
        }
        if (voice.held_count < sizeof voice.held) {
            voice.held[voice.held_count++] = (uint8_t)note;
            voice.held_source[voice.held_count - 1u] = source;
        }
        voice.note = note;
        set_pitch_target(!was_gate && !was_releasing);
        voice.gate = 1;
    } else {
        size_t index = 0;
        while (index < voice.held_count
               && (voice.held[index] != note || voice.held_source[index] != source))
            ++index;
        if (index < voice.held_count) {
            --voice.held_count;
            for (; index < voice.held_count; ++index) {
                voice.held[index] = voice.held[index + 1];
                voice.held_source[index] = voice.held_source[index + 1];
            }
        }
        if (voice.held_count) {
            voice.note = voice.held[voice.held_count - 1];
            set_pitch_target(0);
        } else {
            voice.note = -1;
            voice.gate = 0;
            uint32_t decay = (uint32_t)boaro_clamp(voice.page_values[BOARO_PAGE_PITCH][6], 0, 127);
            if (voice.decay || decay) {
                voice.envelope_stage = BOARO_ENV_DECAY_RELEASE;
            } else {
                voice.envelope = 0;
                voice.envelope_b = 0;
                voice.envelope_stage = BOARO_ENV_IDLE;
            }
            if (voice.filter_envelope)
                voice.filter_stage = BOARO_FILTER_DECAY;
        }
    }
}

static void release_midi_notes(int immediate)
{
    for (uint32_t note = 0; note < 128u; ++note) {
        if (voice.midi_held[note]) {
            voice.midi_held[note] = 0;
            note_event(0, (int)note, BOARO_SOURCE_MIDI);
        }
    }
    if (immediate && !voice.held_count) {
        voice.note = -1;
        voice.gate = 0;
        voice.envelope = 0;
        voice.envelope_b = 0;
        voice.envelope_stage = BOARO_ENV_IDLE;
        voice.filter_envelope = 0;
        voice.filter_stage = BOARO_FILTER_IDLE;
        for (uint32_t stage = 0; stage < 4u; ++stage)
            voice.filter_state[stage] = 0;
    }
}

static int boaro_midi_note_allowed(int note)
{
    return note >= BOARO_MIDI_LOW && note <= BOARO_MIDI_HIGH;
}

static void panic_all_notes(void)
{
    voice.held_count = 0;
    voice.note = -1;
    voice.gate = 0;
    voice.glide_remaining = 0;
    voice.envelope = 0;
    voice.envelope_b = 0;
    voice.envelope_stage = BOARO_ENV_IDLE;
    voice.filter_envelope = 0;
    voice.filter_stage = BOARO_FILTER_IDLE;
    voice.touch_keys = touch_keys();
    for (uint32_t note = 0; note < 128u; ++note) {
        voice.midi_held[note] = 0;
        voice.held_source[note] = 0;
    }
    for (uint32_t key = 0; key < NKEYS; ++key)
        voice.touch_notes[key] = -1;
    for (uint32_t stage = 0; stage < 4u; ++stage)
        voice.filter_state[stage] = 0;
}

static void drain_midi(void)
{
    uint32_t packet;
    int port;
    while (plat_midi_in(&packet, &port)) {
        (void)port;
        uint16_t status_byte = (uint16_t)((packet >> 8) & 0xFFu);
        uint16_t status = status_byte & 0xF0u;
        uint16_t channel = status_byte & 0x0Fu;
        int note = (int)((packet >> 16) & 0x7Fu);
        int velocity = (int)((packet >> 24) & 0x7Fu);
        if (channel != voice.midi_channel)
            continue;
        if (status == 0xB0u && note == 123) {
            release_midi_notes(0);
        } else if (status == 0xB0u && note == 120) {
            release_midi_notes(1);
        } else if (status == 0x90u && velocity && boaro_midi_note_allowed(note)) {
            if (!voice.midi_held[note]) {
                note_event(1, note, BOARO_SOURCE_MIDI);
                voice.midi_held[note] = 1;
            }
        } else if ((status == 0x80u || (status == 0x90u && !velocity))
                   && boaro_midi_note_allowed(note)) {
            if (voice.midi_held[note]) {
                voice.midi_held[note] = 0;
                note_event(0, note, BOARO_SOURCE_MIDI);
            }
        }
    }
}

static void drain_touch(void)
{
    uint32_t keys = touch_keys();
    for (uint32_t k = 0; k < NKEYS; ++k) {
        uint32_t bit = 1u << k;
        int note = BOARO_PEDAL_LOW + (int)k
            + 12 * (int)voice.performance_octave;
        if ((keys & bit) && !(voice.touch_keys & bit)) {
            voice.touch_notes[k] = (int16_t)note;
            note_event(1, note, BOARO_SOURCE_TOUCH);
        } else if (!(keys & bit) && (voice.touch_keys & bit)) {
            note_event(0, voice.touch_notes[k], BOARO_SOURCE_TOUCH);
            voice.touch_notes[k] = -1;
        }
    }
    voice.touch_keys = keys;
}

static void drain_buttons(void)
{
    uint32_t buttons = plat_buttons();
    uint32_t pressed = buttons & ~voice.buttons;
    uint32_t edit_mask = 1u << B_EDIT;
    uint32_t glo_mask = 1u << B_GLO;
    uint32_t play_mask = 1u << B_PLAY;

    /* Credits are a separate input mode. Ignore the held EDIT gesture that
     * opened the page, reset it when released, and use the next EDIT hold to
     * exit. This also keeps the behavior deterministic in the host fixture,
     * which samples button state once per frame. */
    if (voice.credits_page) {
        if (buttons & edit_mask) {
            if (!voice.edit_hold_triggered) {
                voice.credits_page = 0;
                voice.product_screen = 0;
                voice.edit_hold_frames = BOARO_EDIT_HOLD_FRAMES;
                voice.edit_hold_triggered = 1u;
            }
        } else {
            voice.edit_hold_frames = 0;
            voice.edit_hold_triggered = 0;
        }
        if (voice.credits_page
            && (pressed & ((1u << B_OCTDN) | (1u << B_OCTUP)))) {
            voice.credits_page = 0;
            voice.product_screen = 0;
        }
        voice.buttons = buttons;
        return;
    }

    if (buttons & play_mask) {
        if (voice.play_hold_frames < BOARO_PLAY_HOLD_FRAMES)
            ++voice.play_hold_frames;
        if (voice.play_hold_frames >= BOARO_PLAY_HOLD_FRAMES
            && !voice.play_hold_triggered) {
            panic_all_notes();
            voice.play_hold_triggered = 1u;
        }
    } else {
        voice.play_hold_frames = 0;
        voice.play_hold_triggered = 0;
    }

    if (buttons & edit_mask) {
        if (!voice.developer_ui && voice.edit_hold_frames < BOARO_EDIT_HOLD_FRAMES)
            ++voice.edit_hold_frames;
        if (!voice.developer_ui
            && voice.edit_hold_frames >= BOARO_EDIT_HOLD_FRAMES
            && !voice.edit_hold_triggered) {
            voice.credits_page ^= 1u;
            voice.edit_hold_triggered = 1u;
            voice.buttons = buttons;
            return;
        }
    } else {
        voice.edit_hold_frames = 0;
        voice.edit_hold_triggered = 0;
    }

    /* GLO has two deliberate gestures in normal Product UI operation:
     * release after a short press opens MIDI management; a long press toggles
     * the Geddy Lee footprint without opening that page. */
    if (!voice.developer_ui && !voice.midi_page && !voice.credits_page) {
        if (buttons & glo_mask) {
            if (voice.glo_hold_frames < BOARO_GLO_HOLD_FRAMES)
                ++voice.glo_hold_frames;
            if (voice.glo_hold_frames >= BOARO_GLO_HOLD_FRAMES
                && !voice.glo_hold_triggered) {
                voice.geddy_foot ^= 1u;
                voice.glo_hold_triggered = 1u;
            }
        } else {
            if ((voice.buttons & glo_mask) && voice.glo_hold_frames
                && !voice.glo_hold_triggered) {
                voice.midi_page = 1;
                voice.product_screen = 0;
            }
            voice.glo_hold_frames = 0;
            voice.glo_hold_triggered = 0;
            if (voice.midi_page) {
                voice.buttons = buttons;
                return;
            }
        }
    }

    if (voice.midi_page) {
        if (pressed & glo_mask) {
            voice.midi_page = 0;
            voice.product_screen = 0;
            /* Consume the matching release so a short press used to leave
             * MIDI management cannot immediately reopen it. */
            voice.glo_hold_frames = 0;
            voice.glo_hold_triggered = 1u;
        }
        voice.buttons = buttons;
        return;
    }

    if (voice.developer_ui) {
        if (pressed & (1u << B_OCTDN))
            cycle_mode_steps(-1);
        if (pressed & (1u << B_OCTUP))
            cycle_mode_steps(1);
    } else {
        if (pressed & (1u << B_OCTDN))
            voice.performance_octave = 0;
        if (pressed & (1u << B_OCTUP))
            voice.performance_octave = 1;
    }

    /* SEL cycles the visible UI pages. In Developer UI it switches the two
     * diagnostic pages; in normal UI it advances the three product screens. */
    if (voice.developer_ui && (pressed & (1u << B_SEL)))
        voice.page ^= 1u;
    if ((pressed & (1u << B_SEL)) && !voice.developer_ui)
        voice.product_screen = (voice.product_screen + 1u) % 3u;
    if (pressed & (1u << B_HOME))
    {
        voice.glide ^= 1u;
        if (!voice.glide)
            set_pitch_target(1);
    }
    if (pressed & (1u << B_SAVE))
    {
        voice.decay ^= 1u;
        if (!voice.decay && !voice.gate) {
            voice.envelope = 0;
            voice.envelope_b = 0;
            voice.envelope_stage = BOARO_ENV_IDLE;
        }
    }
    voice.buttons = buttons;
}

/* The FM-1's controls are multiplexed LEDs. Keep the whole panel gently
 * visible, then promote the controls that describe BoarO's current state to
 * the bright layer. The same masks are retained for host assertions. */
static void boaro_update_lights(void)
{
    const uint32_t all_buttons = (1u << NB) - 1u;
    const uint32_t all_keys = (1u << NKEYS) - 1u;
    const int base_note = BOARO_PEDAL_LOW
        + 12 * (int)voice.performance_octave;
    uint32_t bright_buttons = voice.buttons;
    uint32_t bright_keys = voice.touch_keys;

    if (voice.midi_page) {
        bright_buttons |= 1u << B_GLO;
    } else if (voice.credits_page) {
        bright_buttons |= 1u << B_EDIT;
    } else {
        /* SEL is BoarO's page selector in normal and Developer UI modes. */
        bright_buttons |= 1u << B_SEL;
        if (voice.glide)
            bright_buttons |= 1u << B_HOME;
        if (voice.decay)
            bright_buttons |= 1u << B_SAVE;
        if (!voice.developer_ui)
            bright_buttons |= 1u << (voice.performance_octave ? B_OCTUP : B_OCTDN);
        if (voice.developer_ui)
            bright_buttons |= 1u << B_EDIT;
        if (voice.gate)
            bright_buttons |= LED_PLAY_GREEN;
    }

    /* MIDI notes can illuminate their corresponding physical key when they
     * fall inside the currently selected performance octave. */
    if (voice.gate && voice.note >= base_note
        && voice.note < base_note + NKEYS)
        bright_keys |= 1u << (voice.note - base_note);

    bright_buttons &= all_buttons | LED_PLAY_GREEN;
    bright_keys &= all_keys;
    voice.led_buttons = bright_buttons;
    voice.led_keys = bright_keys;
    plat_lights(bright_buttons, bright_keys,
                all_buttons & ~bright_buttons, all_keys & ~bright_keys, 1);
}

static int product_control_live(uint32_t page, uint32_t role);

/* Preserve fine control for deliberate detents while making a sustained
 * rotation cross a full parameter range quickly. The host fixture's whole
 * turn commands arrive as one sample and therefore remain unchanged. */
static int32_t accelerated_encoder_delta(uint32_t role, int32_t delta)
{
    int direction;
    uint32_t run;
    uint32_t multiplier;

    if (!delta) {
        if (voice.encoder_idle[role] < BOARO_ENCODER_IDLE_RESET_FRAMES)
            ++voice.encoder_idle[role];
        if (voice.encoder_idle[role] >= BOARO_ENCODER_IDLE_RESET_FRAMES) {
            voice.encoder_direction[role] = 0;
            voice.encoder_run[role] = 0;
        }
        return 0;
    }

    /* A large multi-detent sample is already an encoded fast movement.
     * Preserve it as-is; this also keeps host fixture commands such as +17
     * and -127 deterministic. Small samples can still accelerate when they
     * form a genuinely continuous hardware burst. */
    if (delta > 4 || delta < -4) {
        voice.encoder_direction[role] = 0;
        voice.encoder_run[role] = 0;
        voice.encoder_idle[role] = 0;
        return delta;
    }

    direction = delta > 0 ? 1 : -1;
    if (voice.encoder_idle[role] >= BOARO_ENCODER_IDLE_RESET_FRAMES
        || voice.encoder_direction[role] != direction)
        run = 1;
    else
        run = voice.encoder_run[role] < 255u ? voice.encoder_run[role] + 1u : 255u;

    voice.encoder_direction[role] = (int8_t)direction;
    voice.encoder_run[role] = (uint8_t)run;
    voice.encoder_idle[role] = 0;
    multiplier = run >= 4u ? 8u : run >= 3u ? 4u : run >= 2u ? 2u : 1u;
    return delta * (int32_t)multiplier;
}

static void drain_encoders(void)
{
    int32_t preset_delta;

    if (voice.credits_page)
        return;
    if (!voice.developer_ui) {
        preset_delta = accelerated_encoder_delta(EN_PRESET, plat_enc(EN_PRESET));
        if (preset_delta)
            cycle_mode_steps(preset_delta);
    }
    if (voice.midi_page) {
        for (uint32_t role = 0; role < NE; ++role) {
            if (role == EN_PRESET && !voice.developer_ui)
                continue;
            int32_t delta = accelerated_encoder_delta(role, plat_enc((int)role));
            if (role != EN_K1 || !delta)
                continue;
            int32_t next = boaro_clamp(
                (int32_t)voice.midi_channel + delta,
                BOARO_MIDI_CHANNEL_MIN, BOARO_MIDI_CHANNEL_MAX);
            if (next != (int32_t)voice.midi_channel) {
                release_midi_notes(0);
                voice.midi_channel = (uint8_t)next;
                settings_save_deferred();
            }
        }
        return;
    }
    for (uint32_t role = 0; role < NE; ++role) {
        if (role == EN_PRESET && !voice.developer_ui)
            continue;
        uint32_t page = voice.page;
        uint32_t target_role = role;
        int32_t low, high;
        int32_t delta = plat_enc((int)role);
        int32_t raw_delta = delta;

        if (!voice.developer_ui) {
            if (voice.product_screen == 0u) {
                if (role < 3u)
                    continue;
                page = role == 6u ? BOARO_PAGE_FILTER : BOARO_PAGE_PITCH;
                target_role = role == 3u ? 0u
                    : role == 4u ? 1u
                    : role == 5u ? 2u : 1u;
            } else if (voice.product_screen == 1u) {
                if (role == 0u) {
                    page = BOARO_PAGE_FILTER;
                    target_role = 2u;
                } else if (role >= 3u) {
                    page = BOARO_PAGE_PITCH;
                    target_role = role == 3u ? 3u
                        : role == 4u ? 5u
                        : role == 5u ? 6u : 4u;
                } else {
                    continue;
                }
            } else {
                if (role == 0u || role == 1u) {
                    page = BOARO_PAGE_FILTER;
                    target_role = role == 0u ? 0u : 1u;
                } else if (role >= 3u) {
                    page = BOARO_PAGE_FILTER;
                    target_role = role == 3u ? 3u
                        : role == 4u ? 5u
                        : role == 5u ? 6u : 4u;
                } else {
                    continue;
                }
            }
            if (!product_control_live(page, target_role))
                continue;
        } else if (voice.mode != BOARO_VARIABLE) {
            int fixed_live = (voice.page == BOARO_PAGE_PITCH && role <= 1u)
                || (voice.page == BOARO_PAGE_FILTER && role == 1u);
            if (!fixed_live)
                continue;
        }
        delta = accelerated_encoder_delta(role, delta);
        if (!delta)
            continue;
        encoder_bounds(page, target_role, &low, &high);
        voice.encoders[role] += raw_delta;
        voice.page_values[page][target_role] = boaro_clamp(
            voice.page_values[page][target_role] + delta,
            low, high);
    }
}

void app_init(void)
{
    voice = (BoaroOscillator){0};
    voice.midi_channel = BOARO_DEFAULT_MIDI_CHANNEL;
    voice.note = -1;
    voice.envelope_stage = BOARO_ENV_IDLE;
    voice.mode = BOARO_VARIABLE;
    copy_page_values(voice.page_values, preset_values[BOARO_VARIABLE]);
    copy_page_values(voice.variable_values, voice.page_values);
    settings_load();
    for (uint32_t k = 0; k < NKEYS; ++k)
        voice.touch_notes[k] = -1;
    for (uint32_t point = 0; point < BOARO_WAVEFORM_POINTS; ++point)
        voice.waveform[point] = 128u;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const uint32_t master = master_q12 > 4096u ? 4096u : master_q12;
    int32_t mix_raw;
    uint32_t mix_q12, filter_q16;
    uint32_t attack_step, sustain_level, decay_step;
    uint32_t filter_attack_step, filter_decay_step, filter_contour_amount;
    uint32_t filter_output_peak = 0;
    uint32_t audio_output_peak = 0;
    drain_midi();
    set_pitch_target(0);
    envelope_parameters(&attack_step, &sustain_level, &decay_step);
    filter_parameters(&filter_attack_step, &filter_decay_step, &filter_contour_amount);
    uint32_t envelope_before = voice.envelope;
    uint8_t envelope_stage_before = voice.envelope_stage;
    uint32_t filter_envelope_before = voice.filter_envelope;

    mix_raw = boaro_clamp(voice.page_values[BOARO_PAGE_FILTER][2], -64, 63);
    mix_q12 = (uint32_t)(((mix_raw + 64) * 4096 + 63) / 127);

    for (uint32_t i = 0; i < n; ++i) {
        advance_pitch();
        switch (voice.envelope_stage) {
        case BOARO_ENV_ATTACK:
            if (!sustain_level) {
                voice.envelope = 0;
                voice.envelope_b = 0;
                voice.envelope_stage = BOARO_ENV_SUSTAIN;
            } else if (voice.envelope + attack_step >= sustain_level) {
                voice.envelope = sustain_level;
                voice.envelope_b = sustain_level;
                voice.envelope_stage = BOARO_ENV_SUSTAIN;
            } else {
                voice.envelope += attack_step;
                voice.envelope_b += attack_step;
            }
            break;
        case BOARO_ENV_SUSTAIN:
            voice.envelope = sustain_level;
            voice.envelope_b = sustain_level;
            break;
        case BOARO_ENV_DECAY_RELEASE:
            if (voice.envelope <= decay_step) {
                voice.envelope = 0;
                voice.envelope_b = 0;
                voice.envelope_stage = BOARO_ENV_IDLE;
            } else {
                voice.envelope -= decay_step;
                voice.envelope_b = voice.envelope_b > decay_step
                    ? voice.envelope_b - decay_step : 0;
            }
            break;
        default:
            voice.envelope = 0;
            voice.envelope_b = 0;
            voice.envelope_stage = BOARO_ENV_IDLE;
            break;
        }

        if (voice.filter_stage == BOARO_FILTER_ATTACK) {
            if (voice.filter_envelope + filter_attack_step >= 65535u) {
                voice.filter_envelope = 65535u;
                voice.filter_stage = BOARO_FILTER_DECAY;
            } else {
                voice.filter_envelope += filter_attack_step;
            }
        } else if (voice.filter_stage == BOARO_FILTER_DECAY) {
            voice.filter_envelope = voice.filter_envelope > filter_decay_step
                ? voice.filter_envelope - filter_decay_step : 0u;
            if (!voice.filter_envelope)
                voice.filter_stage = BOARO_FILTER_IDLE;
        }

        filter_q16 = filter_manual_q16();
        filter_q16 = (uint32_t)boaro_clamp(
            (int32_t)filter_q16
                + (int32_t)((voice.filter_envelope * filter_contour_amount) >> 16),
            512, 32768);
        uint32_t emphasis_q16 = filter_feedback_q16();
        voice.debug_filter_q16 = filter_q16;
        voice.debug_filter_feedback_q16 = emphasis_q16;
        voice.debug_filter_envelope = voice.filter_envelope;
        int32_t saw_a = (int32_t)(voice.phase >> 16) - 32768;
        int32_t saw_b = (int32_t)(voice.phase_b >> 16) - 32768;
        int32_t drive;
        saw_a -= poly_blep(voice.phase, voice.phase_increment);
        saw_b -= poly_blep(voice.phase_b, voice.phase_increment_b);
        voice.phase += voice.phase_increment;
        voice.phase_b += voice.phase_increment_b;

        uint32_t vca_a_q12 = voice.envelope >> 12;
        uint32_t vca_b_q12 = voice.envelope_b >> 12;
        int32_t vca_a = (saw_a * (int32_t)vca_a_q12) >> 12;
        int32_t vca_b = (saw_b * (int32_t)vca_b_q12) >> 12;
        /* boaro_shared_filter_after_mix true: mix the independently tracked
         * VCA branches before the nonlinear filter. Separate nonlinear
         * filters would make a 50/50 patch exercise two feedback loops and
         * can create aliasing that the single Toro VCF would not. */
        drive = (vca_a * (int32_t)(4096u - mix_q12)
            + vca_b * (int32_t)mix_q12) >> 12;
        drive -= filter_q16_multiply(
            filter_ladder_shape(voice.filter_state[3]), emphasis_q16);
        for (uint32_t stage = 0; stage < 4u; ++stage) {
            drive = filter_ladder_shape(drive);
            voice.filter_state[stage] += filter_q16_multiply(
                drive - voice.filter_state[stage], filter_q16);
            drive = voice.filter_state[stage];
        }

        {
            uint32_t peak = boaro_abs_sample(voice.filter_state[3]);
            if (peak > filter_output_peak)
                filter_output_peak = peak;
        }
        int32_t sample = voice.filter_state[3];
        sample = boaro_output_sample(sample, master);
        if (boaro_abs_sample(sample) > audio_output_peak)
            audio_output_peak = boaro_abs_sample(sample);
        if (++voice.waveform_divider >= 32u) {
            int32_t trace = boaro_clamp((sample >> 9) + 128, 0, 255);
            uint8_t previous = voice.waveform[voice.waveform_write];
            voice.waveform[voice.waveform_write] = (uint8_t)trace;
            voice.waveform_write = (voice.waveform_write + 1u)
                % BOARO_WAVEFORM_POINTS;
            if (previous != (uint8_t)trace)
                ++voice.waveform_serial;
            voice.waveform_divider = 0;
        }
        lr[2 * i] = sample;
        lr[2 * i + 1] = sample;
    }
    if (voice.envelope != envelope_before
        || voice.envelope_stage != envelope_stage_before)
        ++voice.envelope_serial;
    if (voice.filter_envelope != filter_envelope_before)
        ++voice.filter_serial;
    voice.debug_filter_output_peak = filter_output_peak;
    voice.debug_audio_output_peak = audio_output_peak;
}

void app_panic(void) { app_init(); }

static void boaro_int_text(int32_t value, char *out)
{
    char digits[12];
    int count = 0;
    uint32_t magnitude = (uint32_t)(value < 0 ? -value : value);

    do {
        digits[count++] = (char)('0' + magnitude % 10u);
        magnitude /= 10u;
    } while (magnitude && count < (int)sizeof digits);

    if (value < 0)
        *out++ = '-';
    while (count)
        *out++ = digits[--count];
    *out = 0;
}

static void boaro_q16_text(int32_t value, char *out)
{
    char whole_text[12];
    uint32_t magnitude = value < 0
        ? (uint32_t)(-(value + 1)) + 1u : (uint32_t)value;
    uint32_t whole = magnitude / 65536u;
    uint32_t hundredths = ((magnitude % 65536u) * 100u + 32768u) / 65536u;
    char *cursor = out;

    if (hundredths >= 100u) {
        ++whole;
        hundredths = 0;
    }
    if (value < 0)
        *cursor++ = '-';
    boaro_int_text((int32_t)whole, whole_text);
    for (uint32_t i = 0; whole_text[i]; ++i)
        *cursor++ = whole_text[i];
    *cursor++ = '.';
    *cursor++ = (char)('0' + hundredths / 10u);
    *cursor++ = (char)('0' + hundredths % 10u);
    *cursor = 0;
}

static void draw_developer_precision(void)
{
    char value[16];
    int32_t tune_cents = (tune_interval_q16() * 1200) / 65536;

    cv_text(8, 206, &FONT_XS, "TUNE c", C_GRAY);
    boaro_int_text(tune_cents, value);
    cv_text(8, 218, &FONT_XS, value, C_HI);

    cv_text(80, 206, &FONT_XS, "BEAT bp", C_GRAY);
    boaro_int_text(beat_basis_points(), value);
    cv_text(80, 218, &FONT_XS, value, C_HI);

    cv_text(160, 206, &FONT_XS, "B FREQ st", C_GRAY);
    boaro_q16_text(b_interval_q16(), value);
    cv_text(160, 218, &FONT_XS, value, C_HI);
}

static int envelope_level(uint32_t value)
{
    return (int)(value >> 17);
}

static int boaro_control_live(uint32_t role)
{
    if (voice.mode == BOARO_VARIABLE)
        return 1;
    return (voice.page == BOARO_PAGE_PITCH && role <= 1u)
        || (voice.page == BOARO_PAGE_FILTER && role == 1u);
}

static void draw_keyboard(void)
{
    static const char *const key_name[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    int active = voice.note >= 0 ? voice.note % 12 : -1;

    cv_text(8, 92, &FONT_XS, "PEDALS", C_GRAY);
    for (uint32_t key = 0; key < 12u; ++key) {
        int32_t x = 8 + (int32_t)key * 19;
        int color = (int)key == active ? C_HI : C_DIM;
        cv_text(x, 104, &FONT_XS, key_name[key], color);
    }
}

static int32_t product_slider_position(int32_t value, int bipolar)
{
    if (bipolar)
        value = boaro_clamp(value, BOARO_BIPOLAR_MIN, BOARO_BIPOLAR_MAX) + 64;
    else
        value = boaro_clamp(value, BOARO_UNIPOLAR_MIN, BOARO_UNIPOLAR_MAX);
    return value * 8 / 127;
}

static int32_t product_vertical_position(int32_t value, int bipolar)
{
    if (bipolar)
        value = boaro_clamp(value, BOARO_BIPOLAR_MIN, BOARO_BIPOLAR_MAX) + 64;
    else
        value = boaro_clamp(value, BOARO_UNIPOLAR_MIN, BOARO_UNIPOLAR_MAX);
    return value * 29 / 127;
}

/* Product UI primitives. These deliberately use the foundation's native
 * strip-canvas operations rather than bitmap assets: they stay crisp at the
 * FM-1's small display size and can become the shared visual language for
 * later products such as Killer Bee. */
static void draw_product_frame(int32_t x, int32_t y, int32_t width,
                               int32_t height, int color)
{
    cv_rect(x, y, width, height, color);
    cv_rect(x + 1, y + 1, width - 2, height - 2, C_BLACK);
    cv_rect(x + 3, y + 3, width - 6, 1, color);
}

static void draw_product_led(int32_t x, int32_t y, int on)
{
    cv_rect(x, y, 6, 6, on ? C_HI : C_DIM);
    cv_rect(x + 2, y + 2, 2, 2, on ? C_HI : C_BLACK);
}

static void draw_product_arcade_knob(int32_t x, int32_t y, const char *label,
                                     int32_t value, int bipolar, int color)
{
    int32_t position = product_slider_position(value, bipolar);
    static const int8_t marker_x[9] = {-11, -10, -7, -3, 0, 3, 7, 10, 11};
    static const int8_t marker_y[9] = {6, 2, -2, -5, -6, -5, -2, 2, 6};

    draw_product_frame(x, y, 55, 43, color);
    cv_rect(x + 9, y + 7, 37, 23, C_DIM);
    cv_rect(x + 11, y + 9, 33, 19, C_BLACK);
    cv_rect(x + 13, y + 11, 29, 15, C_DIM);
    cv_rect(x + 15, y + 13, 25, 11, C_BLACK);
    cv_rect(x + 25 + marker_x[position], y + 17 + marker_y[position], 3, 3, color);
    cv_rect(x + 10, y + 32, 35, 1, color);
    cv_text(x + 4, y + 35, &FONT_XS, label, color);
}

static void draw_product_waveform(int32_t x, int32_t y, int32_t width,
                                  int32_t height, int color)
{
    static const uint8_t trace[] = {5, 2, 8, 3, 7, 4, 6, 2, 8, 4, 6, 3};
    const uint32_t trace_count = (uint32_t)(sizeof(trace) / sizeof(trace[0]));
    int32_t inner_width = width - 4;
    int32_t inner_height = height - 4;
    int32_t last_x = x + 2;
    int32_t last_y = y + 2 + inner_height - trace[0];

    cv_rect(x, y, width, height, C_DIM);
    cv_rect(x + 1, y + 1, width - 2, height - 2, C_BLACK);
    for (uint32_t i = 1; i < trace_count; ++i) {
        int32_t next_x = x + 2 + (int32_t)i * (inner_width - 1) / (int32_t)(trace_count - 1u);
        int32_t next_y = y + 2 + inner_height - trace[i];
        int32_t left = last_x < next_x ? last_x : next_x;
        int32_t top = last_y < next_y ? last_y : next_y;
        int32_t span_x = next_x > last_x ? next_x - last_x : last_x - next_x;
        int32_t span_y = next_y > last_y ? next_y - last_y : last_y - next_y;
        cv_rect(left, top, span_x + 1, span_y + 1, color);
        last_x = next_x;
        last_y = next_y;
    }
}

static int product_control_live(uint32_t page, uint32_t role)
{
    if (voice.mode == BOARO_VARIABLE)
        return 1;
    return (page == BOARO_PAGE_PITCH && role <= 2u)
        || (page == BOARO_PAGE_FILTER && role == 1u);
}

static void draw_product_meter(int32_t x, int32_t y, int32_t width,
                               int32_t value, int bipolar, int color)
{
    int32_t position = product_slider_position(value, bipolar);
    int32_t fill = position * (width - 4) / 8;

    cv_rect(x, y, width, 7, C_DIM);
    cv_rect(x + 2, y + 2, width - 4, 3, C_BLACK);
    cv_rect(x + 2, y + 2, fill, 3, color);
    for (int32_t tick = 0; tick <= 8; ++tick)
        cv_rect(x + 2 + tick * (width - 4) / 8, y - 1, 1, 9, C_DIM);
    cv_rect(x + 2 + fill, y - 2, 3, 11, color);
}

static void draw_product_card(int32_t x, int32_t y, int32_t width,
                              const char *label, const char *sub,
                              int32_t value, int bipolar, int color)
{
    cv_rect(x, y, width, 45, C_DIM);
    cv_rect(x + 1, y + 1, width - 2, 43, C_BLACK);
    cv_text(x + 4, y + 3, &FONT_XS, label, color);
    if (sub)
        cv_text(x + 4, y + 14, &FONT_XS, sub, color);
    draw_product_meter(x + 4, y + (sub ? 29 : 19), width - 8,
                       value, bipolar, color);
}

static void draw_product_button(int32_t x, int32_t y, int32_t width,
                                const char *label, int active)
{
    int color = active ? C_HI : C_GRAY;
    cv_rect(x, y, width, 19, color);
    cv_rect(x + 1, y + 1, width - 2, 17, active ? C_HI : C_BLACK);
    cv_text(x + 5, y + 5, &FONT_XS, label, active ? C_BLACK : C_WHITE);
}

static void draw_product_header(uint32_t screen)
{
    cv_rect(0, 0, 240, 18, C_DIM);
    cv_rect(1, 1, 238, 16, C_BLACK);
    cv_text(7, 4, &FONT_XS, "BOARO", C_GRAY);
    cv_text(73, 3, &FONT_XS, "PROGRAMMED PRESET", C_GRAY);
    cv_text(86, 8, &FONT_B, mode_name[voice.mode], C_WHITE);
    for (uint32_t tab = 0; tab < 3u; ++tab)
        cv_rect(168 + (int32_t)tab * 12, 13, 4, 4,
                tab == screen ? C_HI : C_DIM);
    cv_text(211, 5, &FONT_XS,
            screen == 0u ? "1/3" : screen == 1u ? "2/3" : "3/3", C_GRAY);
}

static void draw_product_screen_performance(void)
{
    int tune_live = product_control_live(BOARO_PAGE_PITCH, 0);
    int beat_live = product_control_live(BOARO_PAGE_PITCH, 1);
    int glide_live = product_control_live(BOARO_PAGE_PITCH, 2);
    int filter_live = product_control_live(BOARO_PAGE_FILTER, 1);

    draw_product_header(0);
    draw_product_arcade_knob(4, 20, "VOLUME",
                             (int32_t)(plat_master() * 127u / 4096u), 0, C_WHITE);
    draw_product_arcade_knob(63, 20, "TUNE", voice.page_values[BOARO_PAGE_PITCH][0], 1,
                             tune_live ? C_WHITE : C_DIM);
    draw_product_arcade_knob(122, 20, "BEAT", voice.page_values[BOARO_PAGE_PITCH][1], 1,
                             beat_live ? C_WHITE : C_DIM);
    draw_product_arcade_knob(181, 20, "FILTER", voice.page_values[BOARO_PAGE_FILTER][1], 0,
                             filter_live ? C_WHITE : C_DIM);
    cv_text(65, 63, &FONT_XS, "LOW REGISTER INSTRUMENT", C_GRAY);
    draw_product_waveform(64, 67, 116, 12, C_GRAY);
    draw_product_frame(64, 81, 116, 24, glide_live ? C_WHITE : C_DIM);
    cv_text(69, 84, &FONT_XS, "GLIDE", glide_live ? C_GRAY : C_DIM);
    draw_product_led(166, 83, voice.glide);
    draw_product_meter(70, 94, 104, voice.page_values[BOARO_PAGE_PITCH][2], 0,
                       glide_live ? C_WHITE : C_DIM);
    draw_product_button(8, 109, 52, "GLIDE", voice.glide);
    draw_product_button(68, 109, 52, "DECAY", voice.decay);
    draw_product_button(128, 109, 52, "OCT", voice.performance_octave);
    draw_product_button(188, 109, 44,
                        voice.performance_octave ? "HIGH" : "LOW", 0);
}

static void draw_product_screen_volume(void)
{
    draw_product_header(1);
    cv_text(8, 21, &FONT_XS, "VOLUME", C_GRAY);
    draw_product_card(4, 29, 112, "B-MIX-A", 0,
                      voice.page_values[BOARO_PAGE_FILTER][2], 1,
                      product_control_live(BOARO_PAGE_FILTER, 2) ? C_WHITE : C_DIM);
    draw_product_card(124, 29, 112, "B FREQ", 0,
                      voice.page_values[BOARO_PAGE_PITCH][3], 1,
                      product_control_live(BOARO_PAGE_PITCH, 3) ? C_WHITE : C_DIM);
    draw_product_card(4, 80, 74, "SUSTAIN", "VOLUME",
                      voice.page_values[BOARO_PAGE_PITCH][5], 0,
                      product_control_live(BOARO_PAGE_PITCH, 5) ? C_WHITE : C_DIM);
    draw_product_card(83, 80, 74, "DECAY", "VOLUME",
                      voice.page_values[BOARO_PAGE_PITCH][6], 0,
                      product_control_live(BOARO_PAGE_PITCH, 6) ? C_WHITE : C_DIM);
    draw_product_card(162, 80, 74, "ATTACK", "VOLUME",
                      voice.page_values[BOARO_PAGE_PITCH][4], 0,
                      product_control_live(BOARO_PAGE_PITCH, 4) ? C_WHITE : C_DIM);
}

static void draw_product_screen_filter(void)
{
    draw_product_header(2);
    cv_text(8, 21, &FONT_XS, "FILTER", C_GRAY);
    draw_product_card(4, 29, 112, "CUTOFF", 0,
                      voice.page_values[BOARO_PAGE_FILTER][0], 0,
                      product_control_live(BOARO_PAGE_FILTER, 0) ? C_WHITE : C_DIM);
    draw_product_card(124, 29, 112, "EMPHASIS", 0,
                      voice.page_values[BOARO_PAGE_FILTER][3], 0,
                      product_control_live(BOARO_PAGE_FILTER, 3) ? C_WHITE : C_DIM);
    draw_product_card(4, 80, 74, "CONTOUR", "ATTACK",
                      voice.page_values[BOARO_PAGE_FILTER][5], 0,
                      product_control_live(BOARO_PAGE_FILTER, 5) ? C_WHITE : C_DIM);
    draw_product_card(83, 80, 74, "CONTOUR", "DECAY",
                      voice.page_values[BOARO_PAGE_FILTER][6], 0,
                      product_control_live(BOARO_PAGE_FILTER, 6) ? C_WHITE : C_DIM);
    draw_product_card(162, 80, 74, "CONTOUR", "AMOUNT",
                      voice.page_values[BOARO_PAGE_FILTER][4], 0,
                      product_control_live(BOARO_PAGE_FILTER, 4) ? C_WHITE : C_DIM);
}

static void draw_geddy_foot_mask(int32_t left, int32_t top, int color,
                                 uint32_t scale);

static void draw_credits_page(void)
{
    cv_begin(240, 240, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(16, 17, &FONT_B, "BOARO", C_HI);
    cv_text(168, 19, &FONT_T, BOARO_VERSION_LABEL, C_WHITE);
    cv_rect(16, 39, 208, 1, C_DIM);
    draw_geddy_foot_mask(154, 44, C_WHITE, 2u);

    cv_text(16, 49, &FONT_XS, "CREATED BY", C_GRAY);
    cv_text(16, 62, &FONT_B, "HAZE ANDERSON", C_WHITE);

    cv_text(16, 89, &FONT_XS, "DEVELOPMENT ASSISTANCE", C_GRAY);
    cv_text(16, 102, &FONT_B, "OPENAI CODEX", C_WHITE);

    cv_text(16, 129, &FONT_XS, "PLATFORM", C_GRAY);
    cv_text(16, 142, &FONT_XS, "FM1-BASE / CHARLES VESTAL", C_WHITE);

    cv_text(16, 169, &FONT_XS, "LICENSE", C_GRAY);
    cv_text(16, 182, &FONT_B, "MPL-2.0 / FELUCCA-BSP", C_WHITE);

    cv_text(16, 204, &FONT_T, "INDEPENDENT PROJECT", C_GRAY);
    cv_text(16, 216, &FONT_T, "NO MANUFACTURER AFFILIATION", C_GRAY);
    cv_blit(0, 0);
}

static void draw_midi_page(void)
{
    char channel[8];

    boaro_int_text((int32_t)voice.midi_channel + 1, channel);
    cv_begin(240, 240, C_BLACK);
    cv_rect(8, 8, 224, 224, C_DIM);
    cv_rect(10, 10, 220, 220, C_BLACK);
    cv_text(18, 18, &FONT_B, "MIDI IN", C_HI);
    cv_text(176, 20, &FONT_XS, "GLO", C_GRAY);
    cv_rect(18, 40, 204, 1, C_DIM);
    cv_text(30, 66, &FONT_XS, "RECEIVING CHANNEL", C_GRAY);
    cv_text(92, 104, &FONT_L, channel, C_WHITE);
    cv_text(78, 143, &FONT_XS, "USB / TRS / BLE", C_GRAY);
    cv_text(42, 185, &FONT_XS, "TURN K1 TO SELECT 1-16", C_WHITE);
    cv_text(65, 204, &FONT_XS, "GLO TO RETURN", C_GRAY);
    cv_blit(0, 0);
}

static void draw_product_raster_row(const uint8_t *row, uint32_t y)
{
    uint32_t x = 0;
    while (x < 240u) {
        uint32_t color_index = (row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu;
        uint32_t start = x++;
        while (x < 240u
               && (((row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu) == color_index))
            ++x;
        cv_rect((int32_t)start, (int32_t)y, (int32_t)(x - start), 1,
                boaro_ui_colors[color_index]);
    }
}

static void draw_boaro_splash_row(const uint8_t *row, uint32_t y)
{
    uint32_t x = 0;
    while (x < boaro_splash_width) {
        uint32_t color_index = (row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu;
        uint32_t start = x++;
        while (x < boaro_splash_width
               && (((row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu) == color_index))
            ++x;
        cv_rect((int32_t)start, (int32_t)y, (int32_t)(x - start), 1,
                boaro_splash_colors[color_index]);
    }
}

static void draw_boaro_splash(void)
{
    static uint8_t window[4096];
    static uint8_t row[120];
    uint32_t input = 0;
    uint32_t output = 0;
    uint32_t window_position = 0;
    uint32_t row_bytes = 0;
    uint8_t control = 0;
    uint8_t control_bits = 0;

    cv_begin(boaro_splash_width, boaro_splash_height, boaro_splash_colors[0]);
    while (output < boaro_splash_width * boaro_splash_height
           && input < boaro_splash_data_size) {
        if (!control_bits) {
            control = boaro_splash_data[input++];
            control_bits = 8;
        }
        if (control & 1u) {
            uint8_t value = boaro_splash_data[input++];
            window[window_position] = value;
            row[row_bytes++] = value;
            window_position = (window_position + 1u) & 4095u;
            ++output;
            if (row_bytes == 120u) {
                draw_boaro_splash_row(row, (output / 120u) - 1u);
                row_bytes = 0;
            }
        } else {
            uint32_t offset = ((uint32_t)boaro_splash_data[input] << 4)
                | ((uint32_t)boaro_splash_data[input + 1u] >> 4);
            uint32_t length = (boaro_splash_data[input + 1u] & 0x0Fu) + 3u;
            input += 2u;
            for (uint32_t i = 0; i < length
                         && output < boaro_splash_width * boaro_splash_height; ++i) {
                uint8_t value = window[(window_position - offset) & 4095u];
                window[window_position] = value;
                row[row_bytes++] = value;
                window_position = (window_position + 1u) & 4095u;
                ++output;
                if (row_bytes == 120u) {
                    draw_boaro_splash_row(row, (output / 120u) - 1u);
                    row_bytes = 0;
                }
            }
        }
        control >>= 1;
        --control_bits;
    }
    cv_text(145, 219, &FONT_T, BOARO_VERSION_LABEL, C_BLACK);
    cv_blit(0, 0);
}

void app_splash(void)
{
    draw_boaro_splash();
#ifndef PLAT_HOST
    fm1_delay_ms(3000u);
#endif
}

static void draw_product_raster(uint32_t screen)
{
    const uint8_t *stream = boaro_ui_screens[screen];
    uint32_t stream_size = boaro_ui_screen_sizes[screen];
    static uint8_t window[4096];
    static uint8_t row[120];
    uint32_t input = 0;
    uint32_t output = 0;
    uint32_t window_position = 0;
    uint32_t row_bytes = 0;
    uint8_t control = 0;
    uint8_t control_bits = 0;

    while (output < 240u * 120u && input < stream_size) {
        if (!control_bits) {
            control = stream[input++];
            control_bits = 8;
        }
        if (control & 1u) {
            uint8_t value = stream[input++];
            window[window_position] = value;
            row[row_bytes++] = value;
            window_position = (window_position + 1u) & 4095u;
            ++output;
            if (row_bytes == 120u) {
                draw_product_raster_row(row, (output / 120u) - 1u);
                row_bytes = 0;
            }
        } else {
            uint32_t offset = ((uint32_t)stream[input] << 4)
                | ((uint32_t)stream[input + 1u] >> 4);
            uint32_t length = (stream[input + 1u] & 0x0Fu) + 3u;
            input += 2u;
            for (uint32_t i = 0; i < length && output < 240u * 120u; ++i) {
                uint8_t value = window[(window_position - offset) & 4095u];
                window[window_position] = value;
                row[row_bytes++] = value;
                window_position = (window_position + 1u) & 4095u;
                ++output;
                if (row_bytes == 120u) {
                    draw_product_raster_row(row, (output / 120u) - 1u);
                    row_bytes = 0;
                }
            }
        }
        control >>= 1;
        --control_bits;
    }
}

static int32_t product_value_for_screen(uint32_t screen, uint32_t slot)
{
    if (screen == 0u) {
        static const uint8_t page[] = {
            BOARO_PAGE_PITCH, BOARO_PAGE_PITCH, BOARO_PAGE_PITCH,
            BOARO_PAGE_FILTER,
        };
        static const uint8_t role[] = {0u, 1u, 2u, 1u};
        return slot < 4u ? voice.page_values[page[slot]][role[slot]] : 0;
    }
    if (screen == 1u) {
        static const uint8_t page[] = {
            BOARO_PAGE_FILTER, BOARO_PAGE_PITCH, BOARO_PAGE_PITCH,
            BOARO_PAGE_PITCH, BOARO_PAGE_PITCH,
        };
        static const uint8_t role[] = {2u, 3u, 5u, 6u, 4u};
        return slot < 5u ? voice.page_values[page[slot]][role[slot]] : 0;
    }
    {
        static const uint8_t role[] = {0u, 3u, 5u, 6u, 4u};
        return slot < 5u ? voice.page_values[BOARO_PAGE_FILTER][role[slot]] : 0;
    }
}

static int32_t product_master_value(void)
{
    return (int32_t)(plat_master() * 127u / 4096u);
}

static void draw_product_raster_slider(int32_t x, int32_t value, int bipolar, int color)
{
    int32_t position = product_vertical_position(value, bipolar);
    int32_t y = 41;

    cv_rect(x - 8, 34, 16, 7, boaro_ui_colors[0]);
    cv_rect(x - 4, y, 8, 31, boaro_ui_colors[0]);
    cv_rect(x - 1, y, 2, 29, boaro_ui_colors[3]);
    cv_rect(x - 4, y, 8, 1, boaro_ui_colors[7]);
    cv_rect(x - 2, y + 6, 4, 1, boaro_ui_colors[7]);
    cv_rect(x - 2, y + 12, 4, 1, boaro_ui_colors[7]);
    cv_rect(x - 2, y + 18, 4, 1, boaro_ui_colors[7]);
    cv_rect(x - 4, y + 24, 8, 1, boaro_ui_colors[7]);
    cv_rect(x - 4, y + 29, 8, 1, boaro_ui_colors[7]);
    int32_t indicator_y = y + 29 - position;
    cv_rect(x - 1, indicator_y, 2, (y + 29) - indicator_y, color);
    cv_rect(x - 3, indicator_y - 2, 6, 3, color);
}

static void draw_product_raster_knob(int32_t x, int32_t y, int32_t value,
                                     int bipolar, int radius, int color)
{
    static const int8_t marker_x[9] = {-11, -10, -7, -3, 0, 3, 7, 10, 11};
    static const int8_t marker_y[9] = {6, 2, -2, -5, -6, -5, -2, 2, 6};
    int32_t position = product_slider_position(value, bipolar);

    /* The approved raster starts with its marker at 12 o'clock. Clear that
     * longer source marker as well as any marker drawn by a prior update. */
    cv_rect(x - 2, y - radius - 3, 5, radius + 6, boaro_ui_colors[0]);
    for (uint32_t i = 0; i < 9u; ++i) {
        int32_t dx = (int32_t)marker_x[i] * radius / 11;
        int32_t dy = (int32_t)marker_y[i] * radius / 6;
        cv_rect(x + dx - 1, y + dy - 1, 3, 3, boaro_ui_colors[0]);
    }
    cv_rect(x + (int32_t)marker_x[position] * radius / 11 - 1,
            y + (int32_t)marker_y[position] * radius / 6 - 1, 3, 3, color);
}

static void draw_product_raster_buttons(void)
{
    static const uint8_t range_glyphs[][5] = {
        {7u, 5u, 6u, 5u, 5u}, /* R */
        {2u, 5u, 7u, 5u, 5u}, /* A */
        {5u, 7u, 7u, 7u, 5u}, /* N */
        {7u, 4u, 5u, 5u, 7u}, /* G */
        {7u, 4u, 6u, 4u, 7u}, /* E */
        {0u, 2u, 0u, 2u, 0u}, /* : */
        {0u, 0u, 0u, 0u, 0u}, /* space */
        {5u, 5u, 7u, 5u, 5u}, /* H */
        {7u, 2u, 2u, 2u, 7u}, /* I */
        {4u, 4u, 4u, 4u, 7u}, /* L */
        {7u, 5u, 5u, 5u, 7u}, /* O */
    };
    const char *range = voice.performance_octave ? "RANGE: HI" : "RANGE: LO";

    cv_rect(11, 105, 47, 3, voice.glide ? boaro_ui_colors[6] : boaro_ui_colors[2]);
    cv_rect(66, 105, 47, 3, voice.decay ? boaro_ui_colors[6] : boaro_ui_colors[2]);
    cv_rect(121, 105, 47, 3,
            voice.performance_octave ? boaro_ui_colors[6] : boaro_ui_colors[2]);
    cv_rect(174, 103, 55, 18, boaro_ui_colors[3]);
    cv_rect(175, 104, 53, 16, boaro_ui_colors[2]);
    for (uint32_t character = 0; character < 9u; ++character) {
        uint32_t glyph;
        switch (range[character]) {
        case 'R': glyph = 0u; break;
        case 'A': glyph = 1u; break;
        case 'N': glyph = 2u; break;
        case 'G': glyph = 3u; break;
        case 'E': glyph = 4u; break;
        case ':': glyph = 5u; break;
        case 'H': glyph = 7u; break;
        case 'I': glyph = 8u; break;
        case 'L': glyph = 9u; break;
        case 'O': glyph = 10u; break;
        default: glyph = 6u; break;
        }
        for (uint32_t row = 0; row < 5u; ++row)
            for (uint32_t column = 0; column < 3u; ++column)
                if (range_glyphs[glyph][row] & (1u << (2u - column)))
                    cv_rect(184 + (int32_t)character * 4 + (int32_t)column,
                            109 + (int32_t)row, 1, 1, boaro_ui_colors[8]);
    }
}

static uint32_t product_tiny_glyph(char character)
{
    switch (character) {
    case 'R': return 0u;
    case 'A': return 1u;
    case 'N': return 2u;
    case 'G': return 3u;
    case 'E': return 4u;
    case ':': return 5u;
    case 'H': return 7u;
    case 'I': return 8u;
    case 'L': return 9u;
    case 'O': return 10u;
    case 'P': return 11u;
    case 'F': return 12u;
    case 'V': return 13u;
    case 'C': return 14u;
    case '1': return 15u;
    case '2': return 16u;
    case '3': return 17u;
    case '/': return 18u;
    default: return 6u;
    }
}

static void draw_product_tiny_text(int32_t x, int32_t y, const char *text, int color)
{
    static const uint8_t glyphs[][5] = {
        {7u, 5u, 6u, 5u, 5u}, {2u, 5u, 7u, 5u, 5u},
        {5u, 7u, 7u, 7u, 5u}, {7u, 4u, 5u, 5u, 7u},
        {7u, 4u, 6u, 4u, 7u}, {0u, 2u, 0u, 2u, 0u},
        {0u, 0u, 0u, 0u, 0u}, {5u, 5u, 7u, 5u, 5u},
        {7u, 2u, 2u, 2u, 7u}, {4u, 4u, 4u, 4u, 7u},
        {7u, 5u, 5u, 5u, 7u}, {6u, 5u, 6u, 4u, 4u},
        {7u, 4u, 6u, 4u, 4u}, {5u, 5u, 5u, 5u, 2u},
        {7u, 4u, 4u, 4u, 7u}, {2u, 6u, 2u, 2u, 7u},
        {6u, 1u, 2u, 4u, 7u}, {6u, 1u, 2u, 1u, 6u},
        {1u, 1u, 2u, 4u, 4u},
    };

    for (uint32_t character = 0; text[character]; ++character) {
        uint32_t glyph = product_tiny_glyph(text[character]);
        for (uint32_t row = 0; row < 5u; ++row)
            for (uint32_t column = 0; column < 3u; ++column)
                if (glyphs[glyph][row] & (1u << (2u - column)))
                    cv_rect(x + (int32_t)character * 4 + (int32_t)column,
                            y + (int32_t)row, 1, 1, color);
    }
}

static void draw_product_raster_header(uint32_t screen)
{
    static const int32_t preset_y[] = {4, 4, 11};
    static const int32_t page_x[] = {202, 202, 182};
    static const int32_t page_y[] = {10, 10, 14};
    const char *name = mode_name[voice.mode];
    const char *page = screen == 0u ? "PERF 1/3"
        : screen == 1u ? "VOL 2/3" : "VCF 3/3";
    int32_t x = voice.mode == BOARO_VARIABLE ? 96 : voice.mode == BOARO_TORO ? 103 :
                voice.mode == BOARO_TUBA ? 108 : 105;
    int32_t header_page_x = page_x[screen < 3u ? screen : 0u];
    int32_t header_page_y = page_y[screen < 3u ? screen : 0u];

    /* The approved raster screens have slightly different header baselines.
     * Keep the live labels calibrated per screen instead of moving the
     * artwork to accommodate one shared coordinate set. */
    cv_rect(80, preset_y[screen < 3u ? screen : 0u], 82, 8, boaro_ui_colors[2]);
    cv_text(x, preset_y[screen < 3u ? screen : 0u], &FONT_B, name, boaro_ui_colors[8]);
    cv_rect(header_page_x - 4, header_page_y - 2, 42, 11, boaro_ui_colors[2]);
    draw_product_tiny_text(header_page_x, header_page_y, page, boaro_ui_colors[8]);
}

static void draw_product_raster_glide(int32_t value, int color)
{
    int32_t position = product_slider_position(value, 0);

    cv_rect(120, 60, 66, 10, boaro_ui_colors[2]);
    cv_rect(121, 64, 60, 1, boaro_ui_colors[7]);
    for (uint32_t tick = 0; tick < 6u; ++tick)
        cv_rect(121 + (int32_t)tick * 12, 62, 1, 6, boaro_ui_colors[7]);
    cv_rect(121 + position * 60 / 8, 60, 3, 10, color);
}

static void draw_product_raster_note(int32_t x, int32_t y, int32_t width)
{
    char note[8] = "--";

    cv_rect(x, y, width, 14, boaro_ui_colors[2]);
    if (voice.note >= 0) {
        static const char *const names[] = {
            "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
        };
        note[0] = names[voice.note % 12][0];
        if (names[voice.note % 12][1] == '#') {
            note[1] = '#';
            boaro_int_text(voice.note / 12 - 1, note + 2);
        } else {
            boaro_int_text(voice.note / 12 - 1, note + 1);
        }
    }
    cv_text(x + 4, y, &FONT_B, note, boaro_ui_colors[8]);
}

static void draw_product_raster_pedalboard(uint32_t screen)
{
    int active = voice.note >= 0 ? voice.note % 12 : -1;
    static const int octave_colors[4] = {
        7, /* darkest gray */
        3,
        4,
        5, /* brightest gray */
    };
    /* Shade the sounding note's actual octave, not the OCTAVE switch state.
     * The BoarO performance range spans four MIDI octave buckets. */
    int sounding_octave = voice.note >= 0 ? voice.note / 12 : 1;
    sounding_octave = boaro_clamp(sounding_octave, 1, 4) - 1;
    int active_color = boaro_ui_colors[octave_colors[sounding_octave]];
    static const uint8_t black_key[12] = {
        0u, 1u, 0u, 1u, 0u, 0u, 1u, 0u, 1u, 0u, 1u, 0u
    };

    if (screen == 0u) {
        for (uint32_t key = 0; key < 12u; ++key) {
            int32_t x = 25 + (int32_t)key * 16;
            int32_t y = 182;
            int32_t height = 18;
            int32_t width = 14;
            /* Give the black keys the narrower, raised shape and slight
             * rightward offset used by a Taurus-style keyboard while
             * preserving the existing pitch class order and active-note
             * behavior. */
            if (black_key[key]) {
                x += 4;
                y -= 4;
                height = 14;
                width = 10;
            }
            int active_key = (int)key == active;
            int color = active_key ? active_color : boaro_ui_colors[3];
            cv_rect(x, y, width, height, color);
            if (!active_key)
                cv_rect(x + 1, y + 1, width - 2, height - 2, boaro_ui_colors[0]);
        }
    } else {
        /* Screen 2 uses a compact twelve-box pitch-class monitor. */
        cv_rect(175, 192, 48, 12, boaro_ui_colors[2]);
        for (uint32_t key = 0; key < 12u; ++key) {
            int32_t x = 175 + (int32_t)key * 4;
            int32_t y = 193;
            int32_t height = 10;
            int32_t width = 3;
            if (black_key[key]) {
                x += 1;
                y -= 2;
                height = 8;
                width = 2;
            }
            int active_key = (int)key == active;
            int color = active_key ? active_color : boaro_ui_colors[3];
            cv_rect(x, y, width, height, color);
            if (!active_key)
                cv_rect(x + 1, y + 1, width - 1, height - 2, boaro_ui_colors[0]);
        }
    }
}

static void draw_geddy_foot_mask(int32_t left, int32_t top, int color,
                                 uint32_t scale)
{
    for (uint32_t y = 0; y < BOARO_GEDDY_FOOT_HEIGHT; ++y) {
        int32_t run = -1;
        for (uint32_t x = 0; x < BOARO_GEDDY_FOOT_WIDTH; ++x) {
            uint32_t bit = y * ((BOARO_GEDDY_FOOT_WIDTH + 7u) / 8u) + (x >> 3);
            int opaque = (boaro_geddy_foot_mask[bit] & (1u << (x & 7u))) != 0u;
            if (opaque && run < 0)
                run = (int32_t)x;
            else if (!opaque && run >= 0) {
                cv_rect(left + run * (int32_t)scale,
                        top + (int32_t)(y * scale),
                        ((int32_t)x - run) * (int32_t)scale,
                        (int32_t)scale, color);
                run = -1;
            }
        }
        if (run >= 0)
            cv_rect(left + run * (int32_t)scale,
                    top + (int32_t)(y * scale),
                    ((int32_t)BOARO_GEDDY_FOOT_WIDTH - run) * (int32_t)scale,
                    (int32_t)scale, color);
    }
}

static void draw_product_raster_geddy_foot(void)
{
    static const uint8_t black_key[12] = {
        0u, 1u, 0u, 1u, 0u, 0u, 1u, 0u, 1u, 0u, 1u, 0u
    };
    int active = voice.note >= 0 ? voice.note % 12 : -1;
    int32_t center_x;
    int32_t center_y;
    int color = boaro_ui_colors[8];

    if (!voice.geddy_foot || active < 0)
        return;

    {
        int black = black_key[active];
        int32_t key_x = 25 + active * 16;
        int32_t key_y = black ? 178 : 182;
        int32_t left;
        int32_t top;

        center_x = key_x + (black ? 9 : 7);
        center_y = key_y + (black ? 7 : 9);
        left = center_x - (int32_t)BOARO_GEDDY_FOOT_WIDTH / 2;
        top = center_y - (int32_t)BOARO_GEDDY_FOOT_HEIGHT / 2;
        draw_geddy_foot_mask(left, top, color, 1u);
    }
}

static void draw_product_raster_waveform(void)
{
    int32_t last_x = 61;
    int32_t last_y = 44;

    cv_rect(58, 37, 129, 12, boaro_ui_colors[1]);
    cv_rect(61, 44, 124, 1, boaro_ui_colors[7]);
    for (uint32_t point = 0; point < BOARO_WAVEFORM_POINTS; ++point) {
        uint32_t index = (voice.waveform_write + point) % BOARO_WAVEFORM_POINTS;
        int32_t centered = (int32_t)voice.waveform[index] - 128;
        int32_t x = 61 + (int32_t)point * 124 / (BOARO_WAVEFORM_POINTS - 1);
        /* The display is a small monitor, not an audio peak meter. Keep the
         * trace inside its 12-pixel raster frame even when the clean audio
         * signal has a large transient. */
        int32_t y = 44 - centered * 2 / 128;
        int32_t left = last_x < x ? last_x : x;
        int32_t top = last_y < y ? last_y : y;
        int32_t width = x > last_x ? x - last_x : last_x - x;
        int32_t height = y > last_y ? y - last_y : last_y - y;
        if (point)
            cv_rect(left, top, width + 1, height + 1, boaro_ui_colors[5]);
        last_x = x;
        last_y = y;
    }
}

static void draw_product_raster_volume_graph(void)
{
    uint32_t attack = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_PITCH][4], 0, 127);
    uint32_t sustain = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_PITCH][5], 0, 127);
    uint32_t decay = (uint32_t)boaro_clamp(
        voice.page_values[BOARO_PAGE_PITCH][6], 0, 127);
    uint32_t attack_span = 12u + attack * 28u / 127u;
    uint32_t decay_span = 24u + decay * 76u / 127u;
    uint32_t sustain_span;
    uint32_t total_span = attack_span + decay_span;
    int32_t last_x = 19;
    int32_t last_y = 205;

    if (total_span > 132u)
        decay_span = 132u - attack_span;
    sustain_span = 132u - attack_span - decay_span;

    cv_rect(18, 164, 135, 42, boaro_ui_colors[2]);
    cv_rect(19, 205, 132, 1, boaro_ui_colors[7]);
    cv_rect(19, 164, 1, 42, boaro_ui_colors[7]);
    for (uint32_t point = 0; point < 64u; ++point) {
        uint32_t position = point * 132u / 63u;
        uint32_t level;
        if (position < attack_span) {
            level = attack_span
                ? sustain * position / attack_span : sustain;
        } else if (position < attack_span + sustain_span) {
            level = sustain;
        } else {
            uint32_t release_position = position - attack_span - sustain_span;
            level = decay_span
                ? sustain * (decay_span - release_position) / decay_span : 0u;
        }
        int32_t x = 19 + (int32_t)position;
        int32_t y = 205 - (int32_t)(level * 39u / 127u);
        if (point) {
            int32_t left = last_x < x ? last_x : x;
            int32_t top = last_y < y ? last_y : y;
            int32_t width = x > last_x ? x - last_x : last_x - x;
            int32_t height = y > last_y ? y - last_y : last_y - y;
            cv_rect(left, top, width + 1, height + 1, boaro_ui_colors[5]);
        }
        last_x = x;
        last_y = y;
    }

    {
        uint32_t current = (uint32_t)envelope_level(voice.envelope);
        int32_t marker_x = 19;
        if (voice.envelope_stage == BOARO_ENV_ATTACK && sustain)
            marker_x += (int32_t)(current * attack_span / sustain);
        else if (voice.envelope_stage == BOARO_ENV_SUSTAIN)
            marker_x += (int32_t)(attack_span + sustain_span / 2u);
        else if (voice.envelope_stage == BOARO_ENV_DECAY_RELEASE && sustain)
            marker_x += (int32_t)(attack_span + sustain_span
                + (current * decay_span / sustain));
        marker_x = boaro_clamp(marker_x, 19, 151);
        int32_t marker_y = 205 - (int32_t)(current * 39u / 127u);
        marker_y = boaro_clamp(marker_y, 166, 205);
        cv_rect(marker_x - 1, marker_y - 1, 3, 3, boaro_ui_colors[6]);
    }
}

static void draw_product_raster_filter_graph(void)
{
    uint32_t attack_step, decay_step, contour_amount;
    uint32_t cutoff = filter_manual_q16();
    uint32_t feedback = filter_feedback_q16();
    uint32_t contour;
    int32_t last_x = 19;
    int32_t last_y = 166;

    filter_parameters(&attack_step, &decay_step, &contour_amount);
    (void)attack_step;
    (void)decay_step;
    contour = (voice.filter_envelope * contour_amount) >> 16;
    cutoff = boaro_clamp((int32_t)(cutoff + contour), 512, 32768);

    cv_rect(18, 164, 135, 42, boaro_ui_colors[2]);
    cv_rect(19, 205, 132, 1, boaro_ui_colors[7]);
    cv_rect(19, 164, 1, 42, boaro_ui_colors[7]);
    for (uint32_t point = 0; point < 64u; ++point) {
        uint32_t frequency = point * 127u / 63u;
        uint32_t knee = cutoff * 127u / 32768u;
        uint32_t fall = frequency > knee
            ? (frequency - knee) * 39u / (128u - knee) : 0u;
        uint32_t distance = frequency > knee ? frequency - knee : knee - frequency;
        uint32_t resonance = feedback / 32768u;
        uint32_t peak = distance < 8u ? resonance * (8u - distance) / 8u : 0u;
        int32_t x = 19 + (int32_t)point * 132 / 63;
        int32_t y = 166 + (int32_t)fall - (int32_t)peak;
        y = boaro_clamp(y, 165, 205);
        if (point) {
            int32_t left = last_x < x ? last_x : x;
            int32_t top = last_y < y ? last_y : y;
            int32_t width = x > last_x ? x - last_x : last_x - x;
            int32_t height = y > last_y ? y - last_y : last_y - y;
            cv_rect(left, top, width + 1, height + 1, boaro_ui_colors[5]);
        }
        last_x = x;
        last_y = y;
    }
}

static void draw_product_raster_vcf_control(int32_t value, int color)
{
    int32_t position = boaro_clamp(value, 0, 127) * 36 / 127;

    /* Replace the static mockup marker in the VCF response panel with the
     * live Big Filter value. The panel remains one shared VCF control path. */
    cv_rect(178, 194, 40, 14, boaro_ui_colors[2]);
    cv_rect(178, 190, 40, 14, boaro_ui_colors[2]);
    cv_rect(178, 197, 40, 1, boaro_ui_colors[7]);
    cv_rect(183, 192, 1, 10, boaro_ui_colors[7]);
    cv_rect(193, 192, 1, 10, boaro_ui_colors[7]);
    cv_rect(203, 192, 1, 10, boaro_ui_colors[7]);
    cv_rect(213, 192, 1, 10, boaro_ui_colors[7]);
    cv_rect(178 + position - 2, 190, 5, 14, color);
}

static void draw_product_raster_live(uint32_t screen)
{
    draw_product_raster_header(screen);
    draw_product_raster_buttons();

    if (screen == 0u) {
        draw_product_raster_knob(26, 49, product_master_value(), 0, 10, boaro_ui_colors[6]);
        draw_product_raster_knob(72, 64, product_value_for_screen(0u, 0u), 1, 5,
                                 product_control_live(BOARO_PAGE_PITCH, 0) ? boaro_ui_colors[6] : boaro_ui_colors[7]);
        draw_product_raster_knob(98, 64, product_value_for_screen(0u, 1u), 1, 5,
                                 product_control_live(BOARO_PAGE_PITCH, 1) ? boaro_ui_colors[6] : boaro_ui_colors[7]);
        draw_product_raster_knob(216, 50, product_value_for_screen(0u, 3u), 0, 12,
                                 product_control_live(BOARO_PAGE_FILTER, 1) ? boaro_ui_colors[6] : boaro_ui_colors[7]);
        draw_product_raster_glide(product_value_for_screen(0u, 2u), boaro_ui_colors[6]);
        draw_product_raster_note(18, 166, 38);
        draw_product_raster_pedalboard(0u);
        draw_product_raster_geddy_foot();
        draw_product_raster_waveform();
    } else {
        static const int32_t volume_x[] = {30, 72, 120, 158, 196};
        static const int32_t filter_x[] = {24, 72, 120, 168, 216};
        static const uint8_t volume_bipolar[] = {1u, 1u, 0u, 0u, 0u};
        const int32_t *x = screen == 1u ? volume_x : filter_x;
        for (uint32_t i = 0; i < 5u; ++i) {
            int bipolar = screen == 1u ? volume_bipolar[i] : 0;
            draw_product_raster_slider(x[i], product_value_for_screen(screen, i), bipolar,
                                       product_control_live(
                                           screen == 1u ? (i == 0u ? BOARO_PAGE_FILTER : BOARO_PAGE_PITCH) : BOARO_PAGE_FILTER,
                                           screen == 1u ? (i == 0u ? 2u : i == 1u ? 3u : i == 2u ? 5u : i == 3u ? 6u : 4u)
                                                        : (i == 0u ? 0u : i == 1u ? 3u : i == 2u ? 5u : i == 3u ? 6u : 4u))
                                           ? boaro_ui_colors[6] : boaro_ui_colors[7]);
        }
        if (screen == 1u)
            draw_product_raster_note(178, 170, 40);
        if (screen == 1u)
            draw_product_raster_pedalboard(1u);
        if (screen == 1u)
            draw_product_raster_volume_graph();
        if (screen == 2u)
            draw_product_raster_filter_graph();
        if (screen == 2u)
            draw_product_raster_vcf_control(
                voice.page_values[BOARO_PAGE_FILTER][1],
                product_control_live(BOARO_PAGE_FILTER, 1u)
                    ? boaro_ui_colors[6] : boaro_ui_colors[7]);
    }
}

static uint32_t product_ui_signature(void)
{
    uint32_t signature = 2166136261u;
    signature = (signature ^ (uint32_t)voice.product_screen) * 16777619u;
    signature = (signature ^ (uint32_t)voice.credits_page) * 16777619u;
    signature = (signature ^ (uint32_t)voice.midi_page) * 16777619u;
    signature = (signature ^ (uint32_t)voice.geddy_foot) * 16777619u;
    signature = (signature ^ (uint32_t)voice.midi_channel) * 16777619u;
    signature = (signature ^ (uint32_t)voice.mode) * 16777619u;
    signature = (signature ^ (uint32_t)(voice.note + 1)) * 16777619u;
    signature = (signature ^ (uint32_t)voice.glide) * 16777619u;
    signature = (signature ^ (uint32_t)voice.decay) * 16777619u;
    signature = (signature ^ (uint32_t)voice.performance_octave) * 16777619u;
    signature = (signature ^ (uint32_t)plat_master()) * 16777619u;
    for (uint32_t page = 0; page < 2u; ++page)
        for (uint32_t role = 0; role < NE; ++role)
            signature = (signature ^ (uint32_t)voice.page_values[page][role]) * 16777619u;
    return signature;
}

static void draw_product_ui(void)
{
    static uint32_t last_signature;
    static uint32_t last_waveform_serial;
    static uint32_t last_envelope_serial;
    static uint32_t last_filter_serial;
    uint32_t signature = product_ui_signature();

    if (voice.credits_page) {
        if (signature != last_signature)
            draw_credits_page();
        last_signature = signature;
        return;
    }

    if (voice.midi_page) {
        if (signature != last_signature)
            draw_midi_page();
        last_signature = signature;
        return;
    }

    if (signature == last_signature) {
        if (voice.product_screen == 0u
            && voice.waveform_serial != last_waveform_serial) {
            draw_product_raster_waveform();
            last_waveform_serial = voice.waveform_serial;
            cv_blit(0, 0);
        }
        if (voice.product_screen == 2u
            && voice.filter_serial != last_filter_serial) {
            draw_product_raster_filter_graph();
            last_filter_serial = voice.filter_serial;
            cv_blit(0, 0);
        }
        if (voice.product_screen == 1u
            && voice.envelope_serial != last_envelope_serial) {
            draw_product_raster_volume_graph();
            last_envelope_serial = voice.envelope_serial;
            cv_blit(0, 0);
        }
        return;
    }
    last_signature = signature;
    cv_begin(240, 240, boaro_ui_colors[0]);
    draw_product_raster(voice.product_screen);
    draw_product_raster_live(voice.product_screen);
    last_waveform_serial = voice.waveform_serial;
    last_envelope_serial = voice.envelope_serial;
    last_filter_serial = voice.filter_serial;

    cv_blit(0, 0);
}

static void draw_developer_ui(void)
{
    char value[16];
    int32_t note = voice.note;
    uint32_t master = plat_master() * 100u / 4096u;
    const char *const *encoder_name = voice.page == BOARO_PAGE_PITCH ? page1_name : page2_name;

    cv_begin(240, 240, C_BLACK);
    cv_text(8, 8, &FONT_B, boaro_build_id, C_HI);
    if (voice.developer_ui)
        cv_text(208, 8, &FONT_XS, "DEV", C_HI);

    cv_text(8, 30, &FONT_XS, voice.page == BOARO_PAGE_PITCH ? "P1" : "P2", C_GRAY);
    cv_text(28, 30, &FONT_XS, mode_name[voice.mode], C_HI);
    cv_text(84, 30, &FONT_XS, voice.mode == BOARO_VARIABLE ? "EDIT" : "LOCK", C_GRAY);
    cv_text(112, 30, &FONT_XS, "NOTE", C_GRAY);
    if (note >= 0) {
        boaro_int_text(note, value);
        cv_text(148, 30, &FONT_B, value, C_HI);
    } else {
        cv_text(148, 30, &FONT_B, "--", C_DIM);
    }

    cv_text(188, 30, &FONT_XS, "M", C_GRAY);
    boaro_int_text((int32_t)master, value);
    cv_text(202, 30, &FONT_XS, value, C_HI);
    cv_text(222, 30, &FONT_XS, "%", C_WHITE);

    for (uint32_t role = 0; role < NE; ++role) {
        int32_t x = 8 + (int32_t)(role % 4u) * 58;
        int32_t y = 52 + (int32_t)(role / 4u) * 25;
        int color = boaro_control_live(role) ? C_GRAY : C_DIM;
        cv_text(x, y, &FONT_XS, encoder_name[role], color);
        boaro_int_text(
            voice.page == BOARO_PAGE_PITCH && role == 3u
                ? q16_round_to_int(b_interval_q16())
                : voice.page_values[voice.page][role], value);
        cv_text(x, y + 12, &FONT_XS, value,
            boaro_control_live(role) ? C_HI : C_DIM);
    }

    if (voice.held_count) {
        draw_keyboard();
    } else {
        cv_text(8, 140, &FONT_XS, "EA", C_GRAY);
        boaro_int_text(envelope_level(voice.envelope), value);
        cv_text(24, 140, &FONT_XS, value, C_HI);
        cv_text(58, 140, &FONT_XS, "EB", C_GRAY);
        boaro_int_text(envelope_level(voice.envelope_b), value);
        cv_text(74, 140, &FONT_XS, value, C_HI);
        cv_text(108, 140, &FONT_XS, "STAGE", C_GRAY);
        cv_text(148, 140, &FONT_XS, envelope_stage_name[voice.envelope_stage], C_HI);
    }

    cv_text(8, 162, &FONT_XS, "FQ", C_GRAY);
    boaro_int_text((int32_t)voice.debug_filter_q16, value);
    cv_text(24, 162, &FONT_XS, value, C_HI);
    cv_text(76, 162, &FONT_XS, "FB", C_GRAY);
    boaro_int_text((int32_t)voice.debug_filter_feedback_q16, value);
    cv_text(92, 162, &FONT_XS, value, C_HI);
    cv_text(154, 162, &FONT_XS, "FE", C_GRAY);
    boaro_int_text((int32_t)(voice.debug_filter_envelope >> 9), value);
    cv_text(170, 162, &FONT_XS, value, C_HI);

    cv_text(8, 184, &FONT_XS, "FO", C_GRAY);
    boaro_int_text((int32_t)voice.debug_filter_output_peak, value);
    cv_text(24, 184, &FONT_XS, value, C_HI);
    cv_text(92, 184, &FONT_XS, "AO", C_GRAY);
    boaro_int_text((int32_t)voice.debug_audio_output_peak, value);
    cv_text(108, 184, &FONT_XS, value, C_HI);
    draw_developer_precision();
    cv_blit(0, 0);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
}
void app_frame(void)
{
    if (!voice.boot_sampled) {
        voice.developer_ui = (plat_buttons() & (1u << B_EDIT)) ? 1u : 0u;
        voice.boot_sampled = 1u;
    }
    touch_poll();
    drain_touch();
    drain_buttons();
    drain_encoders();
    drain_deferred_settings_save();
    boaro_update_lights();
    if (voice.developer_ui)
        draw_developer_ui();
    else
        draw_product_ui();
}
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
    else if (same_text(what, "octave"))
        *got = (int)voice.performance_octave;
    else if (what[0] == 'e' && what[1] == 'n' && what[2] == 'c' && what[3] >= '0' && what[3] <= '6'
             && what[4] == 0)
        *got = voice.encoders[what[3] - '0'];
    else if (same_text(what, "page"))
        *got = (int)voice.page + 1;
    else if (same_text(what, "mode"))
        *got = voice.mode;
    else if (same_text(what, "glide"))
        *got = voice.glide;
    else if (same_text(what, "gliding"))
        *got = voice.glide_remaining ? 1 : 0;
    else if (same_text(what, "decay"))
        *got = voice.decay;
    else if (same_text(what, "p_octave"))
        *got = voice.performance_octave;
    else if (what[0] == 'p' && what[1] == 'a' && what[2] == 'r' && what[3] == 'a' && what[4] >= '0'
             && what[4] <= '6' && what[5] == 0)
        *got = voice.page_values[voice.page][what[4] - '0'];
    else if (same_text(what, "b_interval"))
        *got = q16_round_to_int(b_interval_q16());
    else if (same_text(what, "tune_cents"))
        *got = (tune_interval_q16() * 1200) / 65536;
    else if (same_text(what, "beat_bp"))
        *got = beat_basis_points();
    else if (same_text(what, "mix"))
        *got = boaro_clamp(voice.page_values[BOARO_PAGE_FILTER][2], -64, 63);
    else if (same_text(what, "amp_attack"))
        *got = voice.page_values[BOARO_PAGE_PITCH][4];
    else if (same_text(what, "amp_sustain"))
        *got = voice.page_values[BOARO_PAGE_PITCH][5];
    else if (same_text(what, "amp_decay"))
        *got = voice.page_values[BOARO_PAGE_PITCH][6];
    else if (same_text(what, "env_stage"))
        *got = voice.envelope_stage;
    else if (same_text(what, "env_a"))
        *got = envelope_level(voice.envelope);
    else if (same_text(what, "env_b"))
        *got = envelope_level(voice.envelope_b);
    else if (same_text(what, "filter_env"))
        *got = (int)(voice.filter_envelope >> 9);
    else if (same_text(what, "filter_stage"))
        *got = voice.filter_stage;
    else if (same_text(what, "filter_q16"))
        *got = (int)voice.debug_filter_q16;
    else if (same_text(what, "filter_feedback"))
        *got = (int)voice.debug_filter_feedback_q16;
    else if (same_text(what, "filter_debug_env"))
        *got = (int)(voice.debug_filter_envelope >> 9);
    else if (same_text(what, "filter_peak"))
        *got = (int)voice.debug_filter_output_peak;
    else if (same_text(what, "output_peak"))
        *got = (int)voice.debug_audio_output_peak;
    else if (same_text(what, "app_name"))
        *got = 5;
    else if (same_text(what, "dev_ui"))
        *got = voice.developer_ui;
    else if (same_text(what, "product_screen"))
        *got = voice.product_screen;
    else if (same_text(what, "credits_page"))
        *got = voice.credits_page;
    else if (same_text(what, "midi_page"))
        *got = voice.midi_page;
    else if (same_text(what, "geddy_foot"))
        *got = voice.geddy_foot;
    else if (same_text(what, "midi_channel"))
        *got = (int)voice.midi_channel + 1;
    else if (same_text(what, "settings_pending"))
        *got = voice.settings_save_pending;
    else if (same_text(what, "led_buttons"))
        *got = (int)voice.led_buttons;
    else if (same_text(what, "led_keys"))
        *got = (int)voice.led_keys;
    else if (same_text(what, "product_glide"))
        *got = voice.page_values[BOARO_PAGE_PITCH][2];
    else if (same_text(what, "product_tune"))
        *got = voice.page_values[BOARO_PAGE_PITCH][0];
    else if (same_text(what, "product_beat"))
        *got = voice.page_values[BOARO_PAGE_PITCH][1];
    else if (same_text(what, "product_big_filter"))
        *got = voice.page_values[BOARO_PAGE_FILTER][1];
    else if (same_text(what, "product_mix"))
        *got = voice.page_values[BOARO_PAGE_FILTER][2];
    else if (same_text(what, "product_b_freq"))
        *got = voice.page_values[BOARO_PAGE_PITCH][3];
    else if (same_text(what, "product_attack"))
        *got = voice.page_values[BOARO_PAGE_PITCH][4];
    else if (same_text(what, "product_sustain"))
        *got = voice.page_values[BOARO_PAGE_PITCH][5];
    else if (same_text(what, "product_decay"))
        *got = voice.page_values[BOARO_PAGE_PITCH][6];
    else if (same_text(what, "product_cutoff"))
        *got = voice.page_values[BOARO_PAGE_FILTER][0];
    else if (same_text(what, "product_emphasis"))
        *got = voice.page_values[BOARO_PAGE_FILTER][3];
    else if (same_text(what, "product_contour_amount"))
        *got = voice.page_values[BOARO_PAGE_FILTER][4];
    else if (same_text(what, "product_contour_attack"))
        *got = voice.page_values[BOARO_PAGE_FILTER][5];
    else if (same_text(what, "product_contour_decay"))
        *got = voice.page_values[BOARO_PAGE_FILTER][6];
    else
        return 0;
    return 1;
}
