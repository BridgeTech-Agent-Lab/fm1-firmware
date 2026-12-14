/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"

#include <stddef.h>
#include "framework/control.h"
#include "framework/display.h"
#include "framework/encoder.h"
#include "framework/gesture.h"
#include "framework/led.h"
#include "framework/midi.h"

enum {
    NRDLR_SAMPLE_RATE = 44100u,
    NRDLR_PART_LIMIT = 8u,
    NRDLR_PLAY_HOLD_FRAMES = 90u,
    NRDLR_CONTROL_COUNT = 7u,
};

typedef struct {
    uint32_t phase[NRDLR_PART_LIMIT];
    /* One full traversal is 2^32 units. The fractional accumulator keeps
     * the 0.05 Hz end of the clock range moving at audio sample resolution. */
    uint64_t position_phase;
    uint32_t phase_increment[NRDLR_PART_LIMIT];
    int32_t field;
    int32_t root;
    int32_t shape;
    int32_t trig;
    int32_t trig_mix;
    int32_t motion;
    int32_t spread;
    int32_t smooth_root;
    int32_t smooth_shape;
    int32_t smooth_motion;
    int32_t smooth_spread;
    uint8_t parts;
    uint8_t running;
    uint8_t held;
    FmGestureRouter gestures;
    FmEncoderAcceleration acceleration[NRDLR_CONTROL_COUNT];
    int32_t encoder_values[NRDLR_CONTROL_COUNT];
    FmDisplayState display;
    FmLedFrame leds;
} NrdlrVoice;

static NrdlrVoice voice;

static const FmControlDescriptor nrdlr_controls[NRDLR_CONTROL_COUNT] = {
    {0, "SELECT", "field", 0, 7, 0, FM_CONTROL_EDITABLE},
    {1, "ALGO", "trig", 0, 3, 0, FM_CONTROL_EDITABLE},
    {2, "PRESET", "shape", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {3, "K1", "spread", 0, 127, 44, FM_CONTROL_EDITABLE},
    {4, "K2", "motion", 0, 127, 70, FM_CONTROL_EDITABLE},
    {5, "K3", "root", 0, 127, 66, FM_CONTROL_EDITABLE},
    {6, "K4", "variation", 0, 127, 0, FM_CONTROL_EDITABLE},
};

static const char *const field_names[8] = {
    "ARC", "DESCENT", "ASCENT", "FOLD",
    "DRIFT", "ORBIT", "CASCADE", "CLOUD",
};

static const char *const trig_names[4] = {
    "SINE", "COS", "TAN", "MIX",
};

static const uint32_t motion_table_q16[17] = {
    3277u, 7107u, 15416u, 33438u, 72528u, 157313u,
    341216u, 740103u, 1605298u, 3481920u, 7552347u,
    16381179u, 35531077u, 77067553u, 167160927u,
    362575099u, 786432000u,
};

static int32_t qmul(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b) >> 16);
}

static int32_t lerp_q16(int32_t a, int32_t b, uint32_t amount)
{
    return a + qmul(b - a, (int32_t)amount);
}

/* The pi32v2 target has no 64-bit division helper. This computes the Q32
 * product divided by the native sample rate using a 64-bit multiply followed
 * only by 32-bit divisions. The discarded low product bits are below one Q32
 * unit and do not affect the audible clock trajectory. */
static uint32_t q16_product_div_sample(uint32_t a, uint32_t b)
{
    uint32_t high = (uint32_t)(((uint64_t)a * b) >> 16);
    uint32_t whole = high / NRDLR_SAMPLE_RATE;
    uint32_t remainder = high % NRDLR_SAMPLE_RATE;
    return (whole << 16) +
           ((remainder << 16) / NRDLR_SAMPLE_RATE);
}

static uint32_t phase_increment_from_frequency(uint32_t frequency)
{
    /* floor(2^32 / 44100), with the residual error far below one cent. */
    return frequency * 97391u;
}

/* A compact parabolic sine approximation. The phase is one full turn in
 * Q0.32; the result is Q1.15. It is deliberately cheap enough for eight
 * moving drone parts on the native target. */
static int32_t sine_q15(uint32_t phase)
{
    int32_t x = (int32_t)(phase >> 16);
    int32_t distance;
    int32_t value;

    if (x >= 32768)
        x -= 65536;
    distance = x < 0 ? -x : x;
    value = 4 * x * (32768 - distance);
    value /= 32768;
    if (value > 32767)
        value = 32767;
    if (value < -32768)
        value = -32768;
    return (int32_t)value;
}

static int32_t cosine_q15(uint32_t phase)
{
    return sine_q15(phase + 0x40000000u);
}

/* Bounded tan(t) with a smooth tanh-like limiter. This keeps the reference's
 * aggressive tangent character without allowing a pole to explode the mix. */
static int32_t bounded_tangent_q15(uint32_t phase)
{
    int32_t sine = sine_q15(phase);
    int32_t cosine = cosine_q15(phase);
    int32_t x;
    uint32_t magnitude;
    uint32_t bounded;

    if (cosine > -256 && cosine < 256)
        cosine = cosine < 0 ? -256 : 256;
    x = (sine * 7209) / cosine;
    if (x > 131071)
        x = 131071;
    if (x < -131071)
        x = -131071;
    magnitude = (uint32_t)(x < 0 ? -x : x);
    bounded = (magnitude * 32768u) / (32768u + magnitude);
    return x < 0 ? -(int32_t)bounded : (int32_t)bounded;
}

static int32_t field_sine(uint32_t position, uint32_t turn_offset)
{
    return sine_q15((position << 16) + turn_offset);
}

static int32_t field_ratio(uint32_t position, uint32_t field, uint32_t part)
{
    const int32_t one = 65536;
    int32_t u = (int32_t)position;
    int32_t u2 = qmul(u, u);
    int32_t ratio;
    int32_t wave;
    uint32_t offset = (uint32_t)((uint64_t)part * 343597383u);

    switch (field) {
    case 0:
        ratio = 51118 + qmul(72090, u) - qmul(72090, u2);
        break;
    case 1:
        ratio = 88474 - qmul(49152, u);
        break;
    case 2:
        ratio = 36045 + qmul(55706, u);
        break;
    case 3:
        ratio = 40632 + qmul(95027, qmul(u, one - u));
        break;
    case 4:
        wave = field_sine(position, offset);
        ratio = one + qmul(14418, wave);
        break;
    case 5:
        wave = field_sine(position, offset);
        ratio = one + qmul(14418, wave);
        break;
    case 6:
        wave = field_sine(position * 2u, part * 42949673u);
        ratio = 47186 + qmul(32768, u) + qmul(14418, wave);
        break;
    default:
        wave = field_sine(position * 3u, part * 55834628u);
        ratio = one + qmul(13107, wave);
        ratio += qmul(5243, field_sine(position * 7u, part * 429496729u));
        break;
    }

    return ratio;
}

static int32_t clock_warp(uint32_t position, uint32_t field)
{
    const int32_t one = 65536;
    int32_t u = (int32_t)position;
    int32_t wave;

    switch (field) {
    case 0: return 29491 + qmul(288358, qmul(u, one - u));
    case 1: return 95027 - qmul(52429, u);
    case 2: return 39322 + qmul(55706, u);
    case 3:
        wave = field_sine(position / 2u, 0u);
        return 32768 + qmul(81920, wave);
    case 4:
        wave = field_sine(position, 0u);
        return one + qmul(29491, wave);
    case 5:
        wave = field_sine(position * 2u, 0u);
        return one + qmul(19661, wave);
    case 6: return 36045 + qmul(72090, qmul(u, u));
    default:
        wave = field_sine(position * 3u, 0u);
        return 52429 + qmul(14418, wave) + qmul(9830, field_sine(position * 7u, 0u));
    }
}

static uint32_t motion_hz_q16(int32_t motion)
{
    uint32_t position = motion < 0 ? 0u
        : motion > 65536 ? 65536u : (uint32_t)motion;
    uint32_t index = position >> 12;
    uint32_t fraction = (position & 4095u) << 4;

    if (index >= 16u)
        return motion_table_q16[16];
    return (uint32_t)lerp_q16((int32_t)motion_table_q16[index],
                              (int32_t)motion_table_q16[index + 1u], fraction);
}

static int32_t normalized_q16(int32_t value)
{
    return (value * 65536) / 127;
}

static int32_t root_hz(int32_t value)
{
    if (value <= 66)
        return 4200 - ((66 - value) * (4200 - 80)) / 66;
    return 4200 + ((value - 66) * (8000 - 4200)) / 61;
}

static int32_t shape_q16(int32_t value)
{
    return value * 1024;
}

static void apply_control_values(void)
{
    voice.field = voice.encoder_values[0];
    voice.trig = voice.encoder_values[1];
    voice.shape = shape_q16(voice.encoder_values[2]);
    voice.spread = normalized_q16(voice.encoder_values[3]);
    voice.motion = normalized_q16(voice.encoder_values[4]);
    voice.root = root_hz(voice.encoder_values[5]);
    voice.trig_mix = normalized_q16(voice.encoder_values[6]);
}

static int32_t slew_parameter(int32_t current, int32_t target)
{
    int32_t difference = target - current;
    int32_t step = difference / 256;

    if (!step)
        step = difference > 0 ? 1 : difference < 0 ? -1 : 0;
    return current + step;
}

static int32_t waveform_q15(uint32_t phase, uint32_t mode)
{
    if (mode == 0u)
        return sine_q15(phase);
    if (mode == 1u)
        return cosine_q15(phase);
    return bounded_tangent_q15(phase);
}

static uint32_t part_mode(uint32_t part)
{
    if (voice.trig == 3)
        return part % 3u;
    return ((uint32_t)voice.trig +
            ((part + 1u) * (uint32_t)voice.trig_mix >> 16)) % 3u;
}

static uint32_t part_frequency(uint32_t position, uint32_t part)
{
    int32_t ratio = field_ratio(position, (uint32_t)voice.field, part);
    int32_t shape_bend = 65536 + qmul(20972, qmul(voice.smooth_shape,
                                                     (int32_t)(position * 2u) - 65536));
    int32_t spread_ratio = 65536 + (int32_t)(((uint64_t)part *
                                               (6554 + qmul(24904, voice.smooth_spread))));
    int64_t frequency = voice.smooth_root;

    ratio = qmul(ratio, shape_bend);
    ratio = qmul(ratio, spread_ratio);
    frequency = (frequency * ratio) >> 16;
    if (frequency < 20)
        frequency = 20;
    if (frequency > 20000)
        frequency = 20000;
    return (uint32_t)frequency;
}

static void reset_parameters(void)
{
    voice.parts = 4;
    voice.position_phase = 0;
    voice.running = 0;
    voice.held = 0;
    for (uint32_t role = 0; role < NRDLR_CONTROL_COUNT; ++role)
        voice.encoder_values[role] = nrdlr_controls[role].initial;
    apply_control_values();
    voice.smooth_root = voice.root;
    voice.smooth_shape = voice.shape;
    voice.smooth_motion = voice.motion;
    voice.smooth_spread = voice.spread;
}

static void nrldlr_panic(void)
{
    voice.running = 0;
    voice.position_phase = 0;
    for (uint32_t part = 0; part < NRDLR_PART_LIMIT; ++part) {
        voice.phase[part] = 0;
        voice.phase_increment[part] = 0;
    }
}

static void drain_midi(void)
{
    uint32_t packet;
    int port;
    while (plat_midi_in(&packet, &port)) {
        FmMidiMessage message;
        (void)port;
        if (fm_midi_decode_packet(packet, &message) && fm_midi_is_panic(&message))
            nrldlr_panic();
    }
}

static void drain_buttons(void)
{
    FmGestureEvents events = fm_gesture_update(
        &voice.gestures, plat_buttons(), NRDLR_PLAY_HOLD_FRAMES);

    if (events.long_press & (1u << B_PLAY))
        nrldlr_panic();
    if (events.short_press & (1u << B_PLAY))
        voice.running = !voice.running;
    if (events.short_press & (1u << B_SAVE))
        voice.held = !voice.held;
    if (events.short_press & (1u << B_HOME))
        reset_parameters();
    if (events.pressed & (1u << B_OCTDN) && voice.parts > 1u)
        --voice.parts;
    if (events.pressed & (1u << B_OCTUP) && voice.parts < NRDLR_PART_LIMIT)
        ++voice.parts;
}

static void drain_encoders(void)
{
    for (uint32_t role = 0; role < NRDLR_CONTROL_COUNT; ++role) {
        int32_t delta = fm_encoder_accelerated_delta(
            &voice.acceleration[role], plat_enc((int)role));
        if (voice.held)
            continue;
        voice.encoder_values[role] = fm_control_clamp(
            &nrdlr_controls[role], voice.encoder_values[role] + delta);
    }
    if (!voice.held)
        apply_control_values();
}

static void update_lights(void)
{
    const uint32_t all_buttons = (1u << NB) - 1u;
    const uint32_t all_keys = (1u << NKEYS) - 1u;
    uint32_t wave_position = (uint32_t)(voice.position_phase >> 16);
    uint32_t triangle = wave_position < 32768u
        ? wave_position << 1 : (65535u - wave_position) << 1;
    uint32_t key = (triangle * NKEYS) >> 16;
    uint32_t midi_keys = key < NKEYS ? 1u << key : 1u << (NKEYS - 1u);

    fm_led_compose(&voice.leds, all_buttons, all_keys,
                   voice.gestures.previous, 0u, midi_keys, 1);
    plat_lights(voice.leds.bright_buttons, voice.leds.bright_keys,
                voice.leds.dim_buttons, voice.leds.dim_keys,
                voice.leds.enabled);
}

void app_init(void)
{
    uint8_t *bytes = (uint8_t *)&voice;
    for (size_t index = 0; index < sizeof voice; ++index)
        bytes[index] = 0;
    reset_parameters();
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t master = master_q12 > 4096u ? 4096u : master_q12;
    drain_midi();

    for (uint32_t i = 0; i < n; ++i) {
        int32_t mixed = 0;
        uint32_t motion;
        uint32_t position = (uint32_t)(voice.position_phase >> 16);
        uint32_t warp = (uint32_t)clock_warp(position,
                                             (uint32_t)voice.field);

        voice.smooth_root = slew_parameter(voice.smooth_root, voice.root);
        voice.smooth_shape = slew_parameter(voice.smooth_shape, voice.shape);
        voice.smooth_motion = slew_parameter(voice.smooth_motion, voice.motion);
        voice.smooth_spread = slew_parameter(voice.smooth_spread, voice.spread);
        motion = motion_hz_q16(voice.smooth_motion);

        if (voice.running) {
            for (uint32_t part = 0; part < voice.parts; ++part) {
                uint32_t frequency = part_frequency(position, part);
                voice.phase_increment[part] =
                    phase_increment_from_frequency(frequency);
                voice.phase[part] += voice.phase_increment[part];
                mixed += waveform_q15(voice.phase[part], part_mode(part));
            }
            if (voice.parts)
            mixed /= (int32_t)voice.parts;
            voice.position_phase += q16_product_div_sample(motion, warp);
            voice.position_phase &= 0xFFFFFFFFu;
        } else {
            mixed = 0;
        }
        mixed = (mixed * (int32_t)master) / 4096;
        mixed *= 256;
        lr[2 * i] = (int32_t)mixed;
        lr[2 * i + 1] = (int32_t)mixed;
    }
}

void app_panic(void) { nrldlr_panic(); }

static void int_text(int32_t value, char *out)
{
    char digits[16];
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

static void motion_text(char *out)
{
    uint32_t speed = motion_hz_q16(voice.motion);
    if (speed < 655360u) {
        uint32_t centihz = (speed * 100u + 32768u) >> 16;
        out[0] = '0';
        out[1] = '.';
        out[2] = (char)('0' + (centihz / 10u) % 10u);
        out[3] = (char)('0' + centihz % 10u);
        out[4] = 0;
    } else {
        int_text((int32_t)((speed + 32768u) >> 16), out);
    }
}

static void copy_text(char *out, const char *text)
{
    while (*text)
        *out++ = *text++;
    *out = 0;
}

static void display_control_text(uint32_t role, char *out)
{
    switch (role) {
    case 0:
        copy_text(out, field_names[voice.field]);
        break;
    case 1:
        copy_text(out, trig_names[voice.trig]);
        break;
    case 2:
        int_text((voice.encoder_values[role] * 100) / 64, out);
        break;
    case 3:
    case 6:
        int_text((voice.encoder_values[role] * 100) / 127, out);
        break;
    case 4:
        motion_text(out);
        break;
    case 5:
        int_text(voice.root, out);
        break;
    default:
        int_text(voice.encoder_values[role], out);
        break;
    }
}

static void draw_nr_field_graph(void)
{
    const int32_t left = 12;
    const int32_t top = 42;
    const int32_t width = 216;
    const int32_t height = 92;
    const int32_t baseline = 99;
    uint32_t marker_position = (uint32_t)(voice.position_phase >> 16);
    int32_t marker_x = left + (int32_t)((marker_position * (uint32_t)(width - 1)) >> 16);

    cv_rect(left, top, width, 1, C_DIM);
    cv_rect(left, top + height, width, 1, C_DIM);
    cv_rect(left, top, 1, height + 1, C_DIM);
    cv_rect(left + width - 1, top, 1, height + 1, C_DIM);
    cv_rect(left, baseline, width, 1, C_DIM);
    for (int32_t tick = 1; tick < 4; ++tick) {
        int32_t x = left + tick * width / 4;
        cv_rect(x, top + 1, 1, height - 1, C_DIM);
    }

    cv_rect(marker_x, top + 2, 1, height - 3, C_GRAY);
    for (uint32_t part = 0; part < voice.parts; ++part) {
        int32_t previous_y = 0;
        for (uint32_t sample = 0; sample <= 48u; ++sample) {
            uint32_t position = (sample * 65535u) / 48u;
            int32_t ratio = field_ratio(position, (uint32_t)voice.field, part);
            int32_t shape_bend = 65536 + qmul(20972, qmul(voice.shape,
                (int32_t)(position * 2u) - 65536));
            int32_t bend_ratio = qmul(ratio, shape_bend);
            int32_t x = left + (int32_t)(sample * (uint32_t)(width - 1) / 48u);
            int32_t y = baseline - (bend_ratio - 65536) / 720;

            if (y < top + 3)
                y = top + 3;
            if (y > top + height - 3)
                y = top + height - 3;
            if (sample && previous_y != y) {
                int32_t start = previous_y < y ? previous_y : y;
                int32_t span = previous_y < y ? y - previous_y + 1 : previous_y - y + 1;
                cv_rect(x, start, 2, span, part ? C_GRAY : C_HI);
            } else {
                cv_rect(x, y, 2, 2, part ? C_GRAY : C_HI);
            }
            previous_y = y;
        }
    }

    {
        uint32_t position = marker_position;
        int32_t ratio = field_ratio(position, (uint32_t)voice.field, 0u);
        int32_t shape_bend = 65536 + qmul(20972, qmul(voice.shape,
            (int32_t)(position * 2u) - 65536));
        int32_t y = baseline - (qmul(ratio, shape_bend) - 65536) / 720;
        if (y < top + 4)
            y = top + 4;
        if (y > top + height - 4)
            y = top + height - 4;
        cv_rect(marker_x - 2, y - 2, 5, 5, C_WHITE);
    }
}

static void draw_nr_control_card(int32_t x, int32_t y, int32_t width,
                                 const char *label, const char *value)
{
    cv_rect(x, y, width, 39, C_DIM);
    cv_rect(x + 1, y + 1, width - 2, 37, C_BLACK);
    cv_text(x + 4, y + 4, &FONT_T, label, C_GRAY);
    cv_text(x + 4, y + 18, &FONT_XS, value, C_HI);
}

static void draw_ui(void)
{
    char value[16];
    uint32_t signature = 2166136261u;
    static const char *const names[NRDLR_CONTROL_COUNT] = {
        "FIELD", "TRIG", "SHAPE", "SPREAD", "MOTION", "ROOT", "VAR"
    };

    signature = fm_display_signature_mix(signature,
                                         (uint32_t)(voice.position_phase >> 22));
    signature = fm_display_signature_mix(signature, voice.running);
    signature = fm_display_signature_mix(signature, voice.parts);
    for (uint32_t role = 0; role < NRDLR_CONTROL_COUNT; ++role)
        signature = fm_display_signature_mix(signature,
                                             (uint32_t)voice.encoder_values[role]);
    if (!fm_display_should_redraw(&voice.display, signature))
        return;

    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(4, 4, 232, 232, C_DIM);
    cv_rect(6, 6, 228, 228, C_BLACK);
    cv_text(12, 12, &FONT_B, "NRDLR", C_HI);
    cv_text(66, 13, &FONT_XS, field_names[voice.field], C_GRAY);
    cv_text(164, 13, &FONT_XS, voice.running ? "LIVE" : "STOP",
            voice.running ? C_HI : C_GRAY);
    cv_text(204, 13, &FONT_XS, voice.held ? "HOLD" : "FOLLOW", C_GRAY);
    cv_text(12, 28, &FONT_T, "FIELD", C_GRAY);
    cv_text(44, 28, &FONT_T, field_names[voice.field], C_WHITE);
    cv_text(114, 28, &FONT_T, "PARTS", C_GRAY);
    int_text(voice.parts, value);
    cv_text(148, 28, &FONT_T, value, C_HI);
    cv_text(178, 28, &FONT_T, voice.held ? "PARAM HOLD" : "PARAM FOLLOW", C_GRAY);

    draw_nr_field_graph();

    for (uint32_t role = 0; role < NRDLR_CONTROL_COUNT; ++role) {
        int32_t x;
        int32_t y;
        int32_t width;

        display_control_text(role, value);
        if (role < 4u) {
            x = 10 + (int32_t)role * 55;
            y = 146;
            width = 51;
        } else {
            x = 10 + (int32_t)(role - 4u) * 73;
            y = 190;
            width = 69;
        }
        draw_nr_control_card(x, y, width, names[role], value);
    }
    cv_blit(0, 0);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

void app_frame(void)
{
    drain_buttons();
    drain_encoders();
    update_lights();
    draw_ui();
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
    if (same_text(what, "running")) *got = voice.running;
    else if (same_text(what, "held")) *got = voice.held;
    else if (same_text(what, "field")) *got = voice.field;
    else if (same_text(what, "root")) *got = voice.root;
    else if (same_text(what, "shape")) *got = voice.shape;
    else if (same_text(what, "trig")) *got = voice.trig;
    else if (same_text(what, "trig_mix")) *got = voice.trig_mix;
    else if (same_text(what, "motion")) *got = voice.motion;
    else if (same_text(what, "spread")) *got = voice.spread;
    else if (same_text(what, "parts")) *got = voice.parts;
    else if (same_text(what, "audio_active")) *got = voice.running;
    else if (same_text(what, "led_keys")) *got = (int)voice.leds.bright_keys;
    else if (same_text(what, "note")) *got = -1;
    else if (same_text(what, "app_name")) *got = 5;
    else return 0;
    return 1;
}
