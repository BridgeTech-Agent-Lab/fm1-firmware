/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"

#include <stddef.h>
#include "build_id.h"
#include "framework/control.h"
#include "framework/display.h"
#include "framework/encoder.h"
#include "framework/fx.h"
#include "framework/gesture.h"
#include "framework/led.h"
#include "framework/midi.h"
#include "framework/persistence.h"
#include "touch.h"
#include "ui/foundation_splash_assets.h"

typedef struct {
    uint32_t phase;
    uint32_t phase_increment;
    uint32_t envelope;
    int note;
    int gate;
    uint8_t held[128];
    uint32_t held_count;
    uint32_t touch_keys;
    int16_t touch_notes[NKEYS];
    int8_t octave;
    FmGestureRouter gestures;
    int32_t encoders[NE];
    FmEncoderAcceleration encoder_acceleration[NE];
    FmDisplayState display;
    FmLedFrame leds;
    FmFxShell fx;
    uint8_t credits_page;
    uint8_t midi_page;
    uint8_t midi_channel;
    uint8_t midi_clock_source;
    uint8_t midi_clock_rate;
    uint16_t midi_tempo;
    uint8_t arp_type;
    uint8_t arp_active;
    uint8_t arp_clock_running;
    uint8_t arp_note_valid;
    uint8_t arp_index;
    uint8_t arp_ping_direction;
    uint16_t arp_clock_pulses;
    uint32_t arp_internal_phase_q16;
    uint32_t arp_rng;
    uint8_t arp_last_random;
    int16_t arp_note;
    uint32_t arp_steps;
    uint8_t cc_seen;
    uint8_t cc_number;
    uint8_t cc_value;
    /* The probe carries the reusable persistence scheduler but deliberately
     * does not save its own controls or live performance state. */
    FmPersistenceDeferred persistence;
} FoundationOscillator;

static FoundationOscillator voice;

enum { FOUNDATION_PLAY_HOLD_FRAMES = 90 };
enum { FOUNDATION_CONTROL_COUNT = NE };
enum { FOUNDATION_DEVELOPER_MODE = 1 };
enum { FOUNDATION_OCTAVE_MIN = -4, FOUNDATION_OCTAVE_MAX = 4 };
enum { FOUNDATION_MIDI_CHANNEL_OMNI = 0, FOUNDATION_MIDI_CHANNEL_MIN = 1,
       FOUNDATION_MIDI_CHANNEL_MAX = 16 };
enum { FOUNDATION_CLOCK_INTERNAL = 0, FOUNDATION_CLOCK_MIDI = 1 };
enum { FOUNDATION_CLOCK_RATE_MIN = 0, FOUNDATION_CLOCK_RATE_MAX = 7,
       FOUNDATION_DEFAULT_CLOCK_RATE = 1 };
enum { FOUNDATION_TEMPO_MIN = 40, FOUNDATION_TEMPO_MAX = 240,
       FOUNDATION_DEFAULT_TEMPO = 120 };
enum { FOUNDATION_ARP_UP = 0, FOUNDATION_ARP_DOWN = 1,
       FOUNDATION_ARP_PINGPONG = 2, FOUNDATION_ARP_RANDOM = 3 };

static const FmMidiNoteRange foundation_midi_range = {
    FM_MIDI_NOTE_MIN, FM_MIDI_NOTE_MAX
};
static const char *const foundation_clock_source_name[] = {
    "INTERNAL", "MIDI"
};
static const char *const foundation_clock_rate_name[] = {
    "1/4", "1/8", "1/16", "1/32",
    "1/4T", "1/8T", "1/16T", "1/32T"
};
static const char *const foundation_arp_type_name[] = {
    "UP", "DOWN", "PING-PONG", "RANDOM"
};
static const uint8_t foundation_arp_clock_divisor[] = {
    24u, 12u, 6u, 3u, 16u, 8u, 4u, 2u
};

static const FmControlDescriptor foundation_controls[FOUNDATION_CONTROL_COUNT] = {
    {0, "SELECT", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {1, "ALGO", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {2, "PRESET", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {3, "K1", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {4, "K2", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {5, "K3", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {6, "K4", "detents", -64, 63, 0, FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED}
};

static const FmControlDescriptor foundation_midi_channel_control = {
    500u, "MIDI CH", "channel", FOUNDATION_MIDI_CHANNEL_OMNI,
    FOUNDATION_MIDI_CHANNEL_MAX, FOUNDATION_MIDI_CHANNEL_OMNI,
    FM_CONTROL_EDITABLE
};
static const FmControlDescriptor foundation_clock_source_control = {
    501u, "CLOCK", "source", FOUNDATION_CLOCK_INTERNAL,
    FOUNDATION_CLOCK_MIDI, FOUNDATION_CLOCK_INTERNAL, FM_CONTROL_EDITABLE
};
static const FmControlDescriptor foundation_clock_rate_control = {
    502u, "RATE", "division", FOUNDATION_CLOCK_RATE_MIN,
    FOUNDATION_CLOCK_RATE_MAX, FOUNDATION_DEFAULT_CLOCK_RATE,
    FM_CONTROL_EDITABLE
};
static const FmControlDescriptor foundation_tempo_control = {
    503u, "TEMPO", "bpm", FOUNDATION_TEMPO_MIN, FOUNDATION_TEMPO_MAX,
    FOUNDATION_DEFAULT_TEMPO, FM_CONTROL_EDITABLE
};
static const FmControlDescriptor foundation_arp_type_control = {
    504u, "ARP TYPE", "pattern", FOUNDATION_ARP_UP, FOUNDATION_ARP_RANDOM,
    FOUNDATION_ARP_UP, FM_CONTROL_EDITABLE
};

/* Foundation demonstrates the reusable shell with two deliberately inert
 * slots. Products register their real effect descriptors and connect the
 * resulting values to their own DSP. */
static const FmControlDescriptor foundation_fx_parameters[] = {
    {100u, "PARAM 1", "value", -64, 63, 0,
     FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {101u, "PARAM 2", "value", -64, 63, 0,
     FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {102u, "PARAM 3", "value", -64, 63, 0,
     FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED},
    {103u, "PARAM 4", "value", -64, 63, 0,
     FM_CONTROL_EDITABLE | FM_CONTROL_SIGNED}
};
static const FmFxDescriptor foundation_fx_descriptors[] = {
    {200u, "FX SLOT 1", 4u, foundation_fx_parameters},
    {201u, "FX SLOT 2", 4u, foundation_fx_parameters}
};

/* Phase increments for C0 through B0 at the native template audio rate. */
static const uint32_t semitone_increment[12] = {
    1592507u, 1687203u, 1787529u, 1893821u,
    2006434u, 2125742u, 2252146u, 2386065u,
    2527948u, 2678268u, 2837526u, 3006254u
};

static uint32_t note_phase_increment(int note)
{
    int octave = note / 12;
    return semitone_increment[note % 12] << octave;
}

static void foundation_arp_stop_output(void)
{
    voice.arp_note_valid = 0u;
    voice.arp_note = -1;
    voice.phase_increment = 0u;
    voice.envelope = 0u;
    voice.note = -1;
    voice.gate = 0;
}

static uint32_t foundation_arp_unique_count(void)
{
    uint32_t count = 0u;

    for (uint32_t index = 0; index < voice.held_count; ++index) {
        uint32_t earlier = 0u;
        while (earlier < index && voice.held[earlier] != voice.held[index])
            ++earlier;
        if (earlier == index)
            ++count;
    }
    return count;
}

static int foundation_arp_note_at(uint32_t ordinal)
{
    for (uint32_t index = 0; index < voice.held_count; ++index) {
        uint32_t earlier = 0u;
        uint32_t lower = 0u;
        while (earlier < index && voice.held[earlier] != voice.held[index])
            ++earlier;
        if (earlier != index)
            continue;
        for (uint32_t candidate = 0; candidate < voice.held_count;
             ++candidate) {
            if (voice.held[candidate] < voice.held[index]) {
                uint32_t prior = 0u;
                while (prior < candidate &&
                       voice.held[prior] != voice.held[candidate])
                    ++prior;
                if (prior == candidate)
                    ++lower;
            }
        }
        if (lower == ordinal)
            return voice.held[index];
    }
    return -1;
}

static uint32_t foundation_arp_period_q16(void)
{
    uint32_t quarter = (60u * 60u * 65536u) / voice.midi_tempo;

    switch (voice.midi_clock_rate) {
    case 0: return quarter;
    case 1: return quarter / 2u;
    case 2: return quarter / 4u;
    case 3: return quarter / 8u;
    case 4: return (quarter * 2u) / 3u;
    case 5: return quarter / 3u;
    case 6: return quarter / 6u;
    default: return quarter / 12u;
    }
}

static void foundation_arp_reset_sequence(void)
{
    uint32_t count = foundation_arp_unique_count();

    voice.arp_ping_direction = 1u;
    voice.arp_last_random = 0xFFu;
    voice.arp_rng = 0x13579BDFu;
    voice.arp_index = voice.arp_type == FOUNDATION_ARP_DOWN && count
        ? (uint8_t)(count - 1u) : 0u;
}

static void foundation_arp_trigger(void)
{
    uint32_t count = foundation_arp_unique_count();
    uint32_t ordinal;
    int note;

    if (!count) {
        foundation_arp_stop_output();
        return;
    }
    if (voice.arp_type == FOUNDATION_ARP_RANDOM) {
        voice.arp_rng = voice.arp_rng * 1664525u + 1013904223u;
        ordinal = voice.arp_rng % count;
        if (count > 1u && ordinal == voice.arp_last_random)
            ordinal = (ordinal + 1u) % count;
        voice.arp_last_random = (uint8_t)ordinal;
    } else {
        if (voice.arp_index >= count)
            voice.arp_index = voice.arp_type == FOUNDATION_ARP_DOWN
                ? (uint8_t)(count - 1u) : 0u;
        ordinal = voice.arp_index;
    }
    note = foundation_arp_note_at(ordinal);
    if (note < 0) {
        foundation_arp_stop_output();
        return;
    }
    voice.note = note;
    voice.arp_note = (int16_t)note;
    voice.arp_note_valid = 1u;
    voice.phase = 0u;
    voice.phase_increment = note_phase_increment(note);
    voice.envelope = 0u;
    voice.gate = 1;
    if (voice.arp_type == FOUNDATION_ARP_UP) {
        voice.arp_index = (uint8_t)((voice.arp_index + 1u) % count);
    } else if (voice.arp_type == FOUNDATION_ARP_DOWN) {
        voice.arp_index = voice.arp_index ? (uint8_t)(voice.arp_index - 1u)
            : (uint8_t)(count - 1u);
    } else if (voice.arp_type == FOUNDATION_ARP_PINGPONG) {
        if (count > 1u) {
            if (voice.arp_ping_direction) {
                if (voice.arp_index + 1u >= count) {
                    voice.arp_ping_direction = 0u;
                    --voice.arp_index;
                } else {
                    ++voice.arp_index;
                }
            } else if (!voice.arp_index) {
                voice.arp_ping_direction = 1u;
                ++voice.arp_index;
            } else {
                --voice.arp_index;
            }
        }
    }
    ++voice.arp_steps;
}

static void foundation_arp_reset_clock(void)
{
    voice.arp_clock_pulses = 0u;
    voice.arp_internal_phase_q16 = 0u;
    voice.arp_clock_running = voice.midi_clock_source == FOUNDATION_CLOCK_INTERNAL;
}

static void foundation_arp_start(void)
{
    voice.arp_active = 1u;
    voice.arp_steps = 0u;
    foundation_arp_reset_clock();
    foundation_arp_reset_sequence();
    if (voice.arp_clock_running)
        foundation_arp_trigger();
}

static void foundation_arp_stop(void)
{
    voice.arp_active = 0u;
    foundation_arp_reset_clock();
    foundation_arp_reset_sequence();
    foundation_arp_stop_output();
    if (voice.held_count) {
        voice.note = voice.held[voice.held_count - 1u];
        voice.phase_increment = note_phase_increment(voice.note);
        voice.envelope = 0u;
        voice.gate = 1;
    }
}

static void foundation_arp_tick(void)
{
    if (!voice.arp_active || !voice.held_count) {
        if (voice.arp_active)
            foundation_arp_stop_output();
        return;
    }
    if (voice.midi_clock_source == FOUNDATION_CLOCK_INTERNAL) {
        uint32_t period = foundation_arp_period_q16();
        voice.arp_internal_phase_q16 += 65536u;
        if (voice.arp_internal_phase_q16 >= period) {
            voice.arp_internal_phase_q16 -= period;
            foundation_arp_trigger();
        }
    } else if (voice.arp_clock_running) {
        uint32_t divisor = foundation_arp_clock_divisor[voice.midi_clock_rate];
        while (voice.arp_clock_pulses >= divisor) {
            voice.arp_clock_pulses -= (uint16_t)divisor;
            foundation_arp_trigger();
        }
    }
}

static void foundation_panic(void)
{
    voice.phase_increment = 0;
    voice.envelope = 0;
    voice.note = -1;
    voice.gate = 0;
    voice.held_count = 0;
    voice.arp_active = 0u;
    foundation_arp_reset_clock();
    voice.arp_steps = 0u;
    foundation_arp_stop_output();
    voice.touch_keys = touch_keys();
    for (uint32_t k = 0; k < NKEYS; ++k)
        voice.touch_notes[k] = -1;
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

static void note_event(int on, int note)
{
    if (note < 0 || note > 127)
        return;

    if (on) {
        for (uint32_t index = 0; index < voice.held_count; ++index) {
            if (voice.held[index] == (uint8_t)note)
                return;
        }
        if (voice.held_count < sizeof voice.held)
            voice.held[voice.held_count++] = (uint8_t)note;
        if (voice.arp_active) {
            if (!voice.arp_note_valid && voice.arp_clock_running)
                foundation_arp_trigger();
            return;
        }
        voice.note = note;
        voice.phase_increment = note_phase_increment(note);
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
        if (voice.arp_active) {
            if (!voice.held_count)
                foundation_arp_stop_output();
        } else if (voice.held_count) {
            voice.note = voice.held[voice.held_count - 1];
            voice.phase_increment = note_phase_increment(voice.note);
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
        FmMidiMessage message;
        (void)port;
        if (!fm_midi_decode_packet(packet, &message))
            continue;
        if (fm_midi_is_clock(&message) || fm_midi_is_start(&message)
            || fm_midi_is_continue(&message) || fm_midi_is_stop(&message)) {
            if (voice.arp_active &&
                voice.midi_clock_source == FOUNDATION_CLOCK_MIDI) {
                if (fm_midi_is_clock(&message) && voice.arp_clock_running) {
                    if (voice.arp_clock_pulses < 0xFFFFu)
                        ++voice.arp_clock_pulses;
                } else if (fm_midi_is_start(&message)) {
                    voice.arp_clock_pulses = 0u;
                    voice.arp_clock_running = 1u;
                    foundation_arp_reset_sequence();
                    foundation_arp_stop_output();
                } else if (fm_midi_is_continue(&message)) {
                    voice.arp_clock_running = 1u;
                } else if (fm_midi_is_stop(&message)) {
                    voice.arp_clock_running = 0u;
                    foundation_arp_stop_output();
                }
            }
            continue;
        }
        if (fm_midi_is_panic(&message)) {
            foundation_panic();
            continue;
        }
        if ((message.status == 0x80u || message.status == 0x90u) &&
            !fm_midi_note_allowed(message.data1, &foundation_midi_range,
                                  FOUNDATION_DEVELOPER_MODE))
            continue;
        uint8_t selected_channel = voice.midi_channel == FOUNDATION_MIDI_CHANNEL_OMNI
            ? FM_MIDI_CHANNEL_OMNI : (uint8_t)(voice.midi_channel - 1u);
        /* Foundation keeps its full 0..127 developer note range, but the
         * user-selected MIDI channel must still be enforced. */
        if (!fm_midi_channel_allowed(message.channel, selected_channel, 0))
            continue;
        if (message.status == 0xB0u) {
            voice.cc_seen = 1u;
            voice.cc_number = message.data1;
            voice.cc_value = message.data2;
            continue;
        }
        int note = (int)message.data1;
        int velocity = (int)message.data2;
        if (message.status == 0x90u && velocity)
            note_event(1, note);
        else if (message.status == 0x80u
                 || (message.status == 0x90u && !velocity))
            note_event(0, note);
    }
}

static void drain_touch(void)
{
    uint32_t keys = touch_keys();
    for (uint32_t k = 0; k < NKEYS; ++k) {
        uint32_t bit = 1u << k;
        int note = 53 + (int)k + 12 * voice.octave;
        if ((keys & bit) && !(voice.touch_keys & bit)) {
            voice.touch_notes[k] = (int16_t)note;
            note_event(1, note);
        } else if (!(keys & bit) && (voice.touch_keys & bit)) {
            note_event(0, voice.touch_notes[k]);
            voice.touch_notes[k] = -1;
        }
    }
    voice.touch_keys = keys;
}

static void drain_buttons(void)
{
    FmGestureEvents events = fm_gesture_update(
        &voice.gestures, plat_buttons(), FOUNDATION_PLAY_HOLD_FRAMES);

    if (events.long_press & (1u << B_PLAY))
        foundation_panic();
    if (voice.credits_page) {
        /* EDIT is the entry indicator for this modal page. PLAY/STOP is the
         * universal short-press exit control. */
        if (events.short_press & (1u << B_PLAY))
            voice.credits_page = 0u;
        return;
    }
    if (voice.midi_page) {
        /* GLO is the entry indicator for this modal page. PLAY/STOP is the
         * universal short-press exit control. */
        if (events.short_press & (1u << B_PLAY))
            voice.midi_page = 0u;
        return;
    }
    if (events.pressed & (1u << B_GLO)) {
        voice.midi_page = 1u;
        return;
    }
    if (voice.fx.active) {
        /* FX is the entry indicator for this modal page. PLAY/STOP is the
         * universal short-press exit control; SEL still changes effects. */
        if (events.short_press & (1u << B_PLAY))
            fm_fx_shell_exit(&voice.fx);
        if (events.pressed & (1u << B_SEL))
            fm_fx_shell_cycle(&voice.fx);
        return;
    }
    if (events.short_press & (1u << B_ARP)) {
        if (voice.arp_active)
            foundation_arp_stop();
        else
            foundation_arp_start();
        return;
    }
    if (events.long_press & (1u << B_EDIT)) {
        voice.credits_page = 1u;
        return;
    }
    if (events.pressed & (1u << B_FX)) {
        fm_fx_shell_enter(&voice.fx);
        return;
    }
    if (events.pressed & (1u << B_OCTDN)) {
        if (voice.octave > FOUNDATION_OCTAVE_MIN)
            --voice.octave;
    }
    if (events.pressed & (1u << B_OCTUP)) {
        if (voice.octave < FOUNDATION_OCTAVE_MAX)
            ++voice.octave;
    }
}

static void drain_encoders(void)
{
    if (voice.credits_page)
        return;
    if (voice.midi_page) {
        int32_t tempo_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_SELECT], plat_enc(EN_SELECT));
        int32_t channel_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K1], plat_enc(EN_K1));
        int32_t source_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K2], plat_enc(EN_K2));
        int32_t rate_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K3], plat_enc(EN_K3));
        int32_t arp_type_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K4], plat_enc(EN_K4));

        voice.midi_tempo = (uint16_t)fm_control_clamp(
            &foundation_tempo_control,
            (int32_t)voice.midi_tempo + tempo_delta);
        voice.midi_channel = (uint8_t)fm_control_clamp(
            &foundation_midi_channel_control,
            (int32_t)voice.midi_channel + channel_delta);
        uint8_t previous_source = voice.midi_clock_source;
        voice.midi_clock_source = (uint8_t)fm_control_clamp(
            &foundation_clock_source_control,
            (int32_t)voice.midi_clock_source + source_delta);
        voice.midi_clock_rate = (uint8_t)fm_control_clamp(
            &foundation_clock_rate_control,
            (int32_t)voice.midi_clock_rate + rate_delta);
        uint8_t previous_type = voice.arp_type;
        voice.arp_type = (uint8_t)fm_control_clamp(
            &foundation_arp_type_control,
            (int32_t)voice.arp_type + arp_type_delta);
        if (voice.arp_active && previous_type != voice.arp_type) {
            foundation_arp_reset_sequence();
            foundation_arp_trigger();
        }
        if (voice.arp_active && previous_source != voice.midi_clock_source) {
            foundation_arp_reset_clock();
            foundation_arp_reset_sequence();
            if (voice.arp_clock_running)
                foundation_arp_trigger();
            else
                foundation_arp_stop_output();
        }
        return;
    }
    for (uint32_t role = 0; role < NE; ++role) {
        int32_t delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[role], plat_enc((int)role));
        if (voice.fx.active && role >= EN_K1 && role <= EN_K4) {
            fm_fx_shell_adjust(&voice.fx, role - EN_K1, delta);
            continue;
        }
        const FmControlDescriptor *control = &foundation_controls[role];
        voice.encoders[role] = fm_control_clamp(
            control, voice.encoders[role] + delta);
    }
}

static void update_lights(void)
{
    const uint32_t all_buttons = (1u << NB) - 1u;
    const uint32_t all_keys = (1u << NKEYS) - 1u;
    const uint32_t buttons = voice.gestures.previous;
    uint32_t midi_keys = 0u;
    int base_note = 53 + 12 * voice.octave;

    if (voice.gate && voice.note >= base_note &&
        voice.note < base_note + NKEYS)
        midi_keys |= 1u << (voice.note - base_note);
    uint32_t bright_buttons = buttons;
    if (voice.fx.active) {
        bright_buttons |= 1u << B_FX;
        bright_buttons |= 1u << B_PLAY;
    }
    if (voice.midi_page) {
        bright_buttons |= 1u << B_GLO;
        bright_buttons |= 1u << B_PLAY;
    }
    if (voice.credits_page) {
        bright_buttons |= 1u << B_EDIT;
        bright_buttons |= 1u << B_PLAY;
    }
    if (voice.arp_active)
        bright_buttons |= 1u << B_ARP;
    fm_led_compose(&voice.leds, all_buttons, all_keys, bright_buttons,
                   voice.touch_keys, midi_keys, 1);
    plat_lights(voice.leds.bright_buttons, voice.leds.bright_keys,
                voice.leds.dim_buttons, voice.leds.dim_keys,
                voice.leds.enabled);
}

void app_init(void)
{
    voice = (FoundationOscillator){0};
    fm_persistence_init(&voice.persistence);
    fm_fx_shell_init(&voice.fx);
    for (uint32_t index = 0; index < sizeof foundation_fx_descriptors /
                                  sizeof foundation_fx_descriptors[0]; ++index)
        fm_fx_shell_register(&voice.fx, &foundation_fx_descriptors[index]);
    voice.midi_channel = FOUNDATION_MIDI_CHANNEL_OMNI;
    voice.midi_clock_source = FOUNDATION_CLOCK_INTERNAL;
    voice.midi_clock_rate = FOUNDATION_DEFAULT_CLOCK_RATE;
    voice.midi_tempo = FOUNDATION_DEFAULT_TEMPO;
    voice.arp_type = FOUNDATION_ARP_UP;
    voice.arp_note = -1;
    voice.note = -1;
    for (uint32_t k = 0; k < NKEYS; ++k)
        voice.touch_notes[k] = -1;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const uint32_t master = master_q12 > 4096u ? 4096u : master_q12;
    drain_midi();

    for (uint32_t i = 0; i < n; ++i) {
        int32_t saw = (int32_t)(voice.phase >> 16) - 32768;
        saw -= poly_blep(voice.phase, voice.phase_increment);
        voice.phase += voice.phase_increment;

        if (voice.gate)
            voice.envelope = voice.envelope > 65280u ? 65535u : voice.envelope + 256u;
        else if (voice.envelope > 0u)
            voice.envelope = voice.envelope > 1323u ? voice.envelope - 1323u : 0u;

        uint32_t amplitude = (voice.envelope * master + 2048u) >> 12;
        int32_t sample = (saw * (int32_t)amplitude) >> 8;
        lr[2 * i] = sample;
        lr[2 * i + 1] = sample;
    }
}

void app_panic(void) { app_init(); }

static void foundation_int_text(int32_t value, char *out)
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

static void foundation_note_name(int32_t note, char *out)
{
    static const char *const pitch_name[12] = {
        "C", "C#", "D", "D#", "E", "F",
        "F#", "G", "G#", "A", "A#", "B"
    };
    const char *name = pitch_name[note % 12];
    int octave = note / 12;

    while (*name)
        *out++ = *name++;
    *out++ = (char)('0' + octave);
    *out = 0;
}

static void draw_foundation_pedalboard(void)
{
    static const char *const key_name[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    int active = voice.note >= 0 ? voice.note % 12 : -1;

    cv_text(8, 154, &FONT_XS, "PEDALS", C_GRAY);
    for (uint32_t key = 0; key < 12u; ++key) {
        int32_t x = 8 + (int32_t)key * 19;
        int color = (int)key == active ? C_HI : C_DIM;
        cv_text(x, 166, &FONT_XS, key_name[key], color);
    }
}

static void draw_foundation_splash_row(const uint8_t *row, uint32_t y)
{
    uint32_t x = 0;
    while (x < foundation_splash_width) {
        uint32_t color_index = (row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu;
        uint32_t start = x++;
        while (x < foundation_splash_width
               && (((row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu)
                   == color_index))
            ++x;
        cv_rect((int32_t)start, (int32_t)y, (int32_t)(x - start), 1,
                foundation_splash_colors[color_index]);
    }
}

static void draw_foundation_splash(void)
{
    static uint8_t window[4096];
    static uint8_t row[120];
    uint32_t input = 0;
    uint32_t output = 0;
    uint32_t window_position = 0;
    uint32_t row_bytes = 0;
    uint8_t control = 0;
    uint8_t control_bits = 0;

    cv_begin(foundation_splash_width, foundation_splash_height,
             foundation_splash_colors[0]);
    while (output < foundation_splash_width * foundation_splash_height
           && input < foundation_splash_data_size) {
        if (!control_bits) {
            control = foundation_splash_data[input++];
            control_bits = 8;
        }
        if (control & 1u) {
            uint8_t value = foundation_splash_data[input++];
            window[window_position] = value;
            row[row_bytes++] = value;
            window_position = (window_position + 1u) & 4095u;
            ++output;
            if (row_bytes == 120u) {
                draw_foundation_splash_row(row, (output / 120u) - 1u);
                row_bytes = 0;
            }
        } else {
            uint32_t offset = ((uint32_t)foundation_splash_data[input] << 4)
                | ((uint32_t)foundation_splash_data[input + 1u] >> 4);
            uint32_t length = (foundation_splash_data[input + 1u] & 0x0Fu) + 3u;
            input += 2u;
            for (uint32_t i = 0; i < length
                         && output < foundation_splash_width * foundation_splash_height;
                 ++i) {
                uint8_t value = window[(window_position - offset) & 4095u];
                window[window_position] = value;
                row[row_bytes++] = value;
                window_position = (window_position + 1u) & 4095u;
                ++output;
                if (row_bytes == 120u) {
                    draw_foundation_splash_row(row, (output / 120u) - 1u);
                    row_bytes = 0;
                }
            }
        }
        control >>= 1;
        --control_bits;
    }
    cv_blit(0, 0);
}

static void draw_midi_page(void)
{
    char value[16];

    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_text(8, 10, &FONT_B, "MIDI MANAGEMENT", C_HI);
    cv_text(176, 10, &FONT_XS, "PLAY EXIT", C_GRAY);
    cv_text(8, 48, &FONT_XS, "TEMPO", C_GRAY);
    foundation_int_text(voice.midi_tempo, value);
    cv_text(8, 64, &FONT_B, value, C_HI);
    cv_text(38, 64, &FONT_XS, "BPM", C_WHITE);
    cv_text(68, 48, &FONT_XS, "CHANNEL", C_GRAY);
    if (voice.midi_channel == FOUNDATION_MIDI_CHANNEL_OMNI)
        cv_text(68, 64, &FONT_B, "OMNI", C_HI);
    else {
        foundation_int_text(voice.midi_channel, value);
        cv_text(68, 64, &FONT_B, value, C_HI);
    }
    cv_text(126, 48, &FONT_XS, "CLOCK", C_GRAY);
    cv_text(126, 64, &FONT_B,
            foundation_clock_source_name[voice.midi_clock_source], C_HI);
    cv_text(194, 48, &FONT_XS, "RATE", C_GRAY);
    cv_text(194, 64, &FONT_B,
            foundation_clock_rate_name[voice.midi_clock_rate], C_HI);
    cv_text(8, 94, &FONT_XS, "ARP TYPE", C_GRAY);
    cv_text(68, 90, &FONT_B,
            foundation_arp_type_name[voice.arp_type], C_HI);

    cv_text(8, 126, &FONT_XS, "SELECT TEMPO    40-240 BPM", C_GRAY);
    cv_text(8, 146, &FONT_XS, "K1 MIDI CHANNEL OMNI / 1-16", C_GRAY);
    cv_text(8, 166, &FONT_XS, "K2 CLOCK SOURCE INTERNAL / MIDI", C_GRAY);
    cv_text(8, 186, &FONT_XS, "K3 CLOCK RATE   1/4 - 1/32T", C_GRAY);
    cv_text(8, 206, &FONT_XS, "K4 ARP TYPE     UP DOWN P-P RANDOM", C_GRAY);
    cv_text(8, 226, &FONT_XS, "ARP BUTTON: ON / OFF", C_DIM);
    cv_blit(0, 0);
}

static void draw_credits_page(void)
{
    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(6, 6, 228, 228, C_DIM);
    cv_rect(8, 8, 224, 224, C_BLACK);
    cv_text(16, 16, &FONT_B, "FM1 FOUNDATION", C_HI);
    cv_text(156, 16, &FONT_XS, FOUNDATION_BUILD_LABEL, C_HI);
    cv_rect(16, 42, 208, 1, C_DIM);
    cv_text(16, 58, &FONT_XS, "FM-1 NATIVE INSTRUMENT BASE", C_GRAY);
    cv_text(16, 78, &FONT_B, "BUILT ON FM1-BASE", C_WHITE);
    cv_text(16, 108, &FONT_XS, "UPSTREAM AUTHOR", C_GRAY);
    cv_text(16, 124, &FONT_B, "CHARLES VESTAL", C_WHITE);
    cv_text(16, 154, &FONT_XS, "PROJECT", C_GRAY);
    cv_text(16, 170, &FONT_B, "BRIDGETECH AGENT LAB", C_WHITE);
    cv_text(16, 198, &FONT_XS, "MPL-2.0 / INDEPENDENT PROJECT", C_GRAY);
    cv_text(16, 216, &FONT_XS, "NO MANUFACTURER AFFILIATION", C_DIM);
    cv_text(198, 198, &FONT_XS, "PLAY", C_GRAY);
    cv_text(198, 216, &FONT_XS, "EXIT", C_GRAY);
    cv_blit(0, 0);
}

void app_splash(void)
{
    draw_foundation_splash();
#ifndef PLAT_HOST
    fm1_delay_ms(3000u);
#endif
}

static void draw_ui(void)
{
    char value[16];
    char note_name[4];
    int32_t note = voice.note;
    uint32_t master = plat_master() * 100u / 4096u;
    static const char *const encoder_name[NE] = {"SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"};
    uint32_t signature = 2166136261u;

    signature = fm_display_signature_mix(signature, (uint32_t)(note + 1));
    signature = fm_display_signature_mix(signature, voice.fx.active);
    signature = fm_display_signature_mix(signature, voice.fx.selected);
    for (uint32_t parameter = 0; parameter < FM_FX_PARAMETER_COUNT;
         ++parameter)
        signature = fm_display_signature_mix(
            signature, (uint32_t)fm_fx_shell_value(&voice.fx, parameter));
    signature = fm_display_signature_mix(signature, voice.gate);
    signature = fm_display_signature_mix(signature, voice.credits_page);
    signature = fm_display_signature_mix(signature, voice.midi_page);
    signature = fm_display_signature_mix(signature, voice.midi_channel);
    signature = fm_display_signature_mix(signature, voice.midi_clock_source);
    signature = fm_display_signature_mix(signature, voice.midi_clock_rate);
    signature = fm_display_signature_mix(signature, voice.midi_tempo);
    signature = fm_display_signature_mix(signature, voice.arp_type);
    signature = fm_display_signature_mix(signature, voice.arp_active);
    signature = fm_display_signature_mix(signature, voice.arp_note_valid);
    signature = fm_display_signature_mix(signature, (uint32_t)(voice.arp_note + 1));
    signature = fm_display_signature_mix(signature, voice.arp_steps);
    signature = fm_display_signature_mix(signature, voice.octave);
    signature = fm_display_signature_mix(signature, master);
    signature = fm_display_signature_mix(signature, voice.cc_seen);
    signature = fm_display_signature_mix(signature, voice.cc_number);
    signature = fm_display_signature_mix(signature, voice.cc_value);
    for (uint32_t role = 0; role < NE; ++role)
        signature = fm_display_signature_mix(
            signature, (uint32_t)voice.encoders[role]);
    if (!fm_display_should_redraw(&voice.display, signature))
        return;

    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    if (voice.credits_page) {
        draw_credits_page();
        return;
    }
    if (voice.midi_page) {
        draw_midi_page();
        return;
    }
    if (voice.fx.active) {
        const FmFxDescriptor *effect = fm_fx_shell_selected(&voice.fx);
        static const int32_t parameter_x[] = {8, 68, 128, 188};
        cv_text(8, 10, &FONT_B, "FX MANAGEMENT", C_HI);
        cv_text(184, 10, &FONT_XS, "PLAY EXIT", C_GRAY);
        if (effect)
            cv_text(8, 42, &FONT_M, effect->name, C_HI);
        cv_text(8, 72, &FONT_XS, "FX", C_GRAY);
        foundation_int_text((int32_t)voice.fx.selected + 1, value);
        cv_text(28, 72, &FONT_B, value, C_HI);
        cv_text(8, 96, &FONT_XS, "PRESS SEL TO CYCLE", C_GRAY);
        for (uint32_t parameter = 0; parameter < FM_FX_PARAMETER_COUNT;
             ++parameter) {
            int32_t x = parameter_x[parameter];
            const char *name = effect &&
                    parameter < effect->parameter_count
                ? effect->parameters[parameter].name : "--";
            int32_t bar_width = (fm_fx_shell_value(&voice.fx, parameter) +
                                 64) * 40 / 127;
            cv_text(x, 142, &FONT_XS, name, C_GRAY);
            foundation_int_text(fm_fx_shell_value(&voice.fx, parameter),
                                value);
            cv_text(x, 158, &FONT_B, value, C_HI);
            cv_rect(x, 188, 40, 3, C_DIM);
            cv_rect(x, 188, bar_width, 3, C_HI);
        }
        cv_text(8, 222, &FONT_XS, "K1-K4 EDIT PARAMETERS", C_GRAY);
        cv_blit(0, 0);
        return;
    }
    cv_text(8, 10, &FONT_B, "FM1 FOUNDATION", C_HI);
    cv_text(160, 10, &FONT_XS, FOUNDATION_BUILD_LABEL, C_HI);

    cv_text(8, 48, &FONT_XS, "NOTE", C_GRAY);
    if (note >= 0) {
        foundation_int_text(note, value);
        cv_text(48, 48, &FONT_B, value, C_HI);
        foundation_note_name(note, note_name);
        cv_text(78, 48, &FONT_B, note_name, C_HI);
    } else {
        cv_text(48, 48, &FONT_B, "--", C_DIM);
    }

    cv_text(128, 48, &FONT_XS, "MASTER", C_GRAY);
    foundation_int_text((int32_t)master, value);
    cv_text(188, 48, &FONT_B, value, C_HI);
    cv_text(218, 48, &FONT_XS, "%", C_WHITE);

    for (uint32_t role = 0; role < NE; ++role) {
        int32_t display_role = role < 3u ? role : role - 3u;
        int32_t x = role < 3u
            ? 8 + display_role * 77
            : 8 + display_role * 58;
        int32_t y = role < 3u ? 78 : 112;
        cv_text(x, y, &FONT_XS, encoder_name[role], C_GRAY);
        foundation_int_text(voice.encoders[role], value);
        cv_text(x, y + 12, &FONT_XS, value, C_HI);
    }

    draw_foundation_pedalboard();
    cv_text(8, 205, &FONT_XS, "CC", voice.cc_seen ? C_HI : C_GRAY);
    if (voice.cc_seen) {
        foundation_int_text(voice.cc_number, value);
        cv_text(28, 205, &FONT_XS, value, C_HI);
        cv_text(46, 205, &FONT_XS, ":", C_GRAY);
        foundation_int_text(voice.cc_value, value);
        cv_text(58, 205, &FONT_XS, value, C_HI);
    } else {
        cv_text(28, 205, &FONT_XS, "--:--", C_DIM);
    }
    cv_text(160, 205, &FONT_XS, "OCT", C_GRAY);
    foundation_int_text(voice.octave, value);
    cv_text(186, 205, &FONT_XS, value, C_HI);
    cv_text(104, 205, &FONT_XS, "ARP", voice.arp_active ? C_HI : C_GRAY);
    cv_text(132, 205, &FONT_XS, voice.arp_active ? "UP" : "OFF",
            voice.arp_active ? C_HI : C_DIM);
    cv_blit(0, 0);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
}
void app_frame(void)
{
    touch_poll();
    drain_touch();
    drain_buttons();
    drain_encoders();
    foundation_arp_tick();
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
    if (same_text(what, "note"))
        *got = voice.note;
    else if (same_text(what, "held"))
        *got = (int)voice.held_count;
    else if (same_text(what, "cc_number"))
        *got = voice.cc_seen ? (int)voice.cc_number : -1;
    else if (same_text(what, "cc_value"))
        *got = voice.cc_seen ? (int)voice.cc_value : -1;
    else if (same_text(what, "octave"))
        *got = voice.octave;
    else if (same_text(what, "led_buttons"))
        *got = (int)voice.leds.bright_buttons;
    else if (same_text(what, "led_keys"))
        *got = (int)voice.leds.bright_keys;
    else if (same_text(what, "fx_page"))
        *got = voice.fx.active;
    else if (same_text(what, "fx_selected"))
        *got = voice.fx.active ? (int)voice.fx.selected : -1;
    else if (same_text(what, "midi_page"))
        *got = voice.midi_page;
    else if (same_text(what, "credits_page"))
        *got = voice.credits_page;
    else if (same_text(what, "midi_channel"))
        *got = voice.midi_channel;
    else if (same_text(what, "midi_clock_source"))
        *got = voice.midi_clock_source;
    else if (same_text(what, "midi_clock_rate"))
        *got = voice.midi_clock_rate;
    else if (same_text(what, "midi_tempo"))
        *got = voice.midi_tempo;
    else if (same_text(what, "arp_type"))
        *got = voice.arp_type;
    else if (same_text(what, "arp_active"))
        *got = voice.arp_active;
    else if (same_text(what, "arp_note"))
        *got = voice.arp_note_valid ? voice.arp_note : -1;
    else if (same_text(what, "arp_steps"))
        *got = (int)voice.arp_steps;
    else if (what[0] == 'f' && what[1] == 'x' && what[2] == '_'
             && what[3] == 'p' && what[4] == 'a' && what[5] == 'r'
             && what[6] == 'a' && what[7] == 'm' && what[8] >= '0'
             && what[8] <= '3' && what[9] == 0)
        *got = fm_fx_shell_value(&voice.fx, what[8] - '0');
    else if (same_text(what, "control_count"))
        *got = FOUNDATION_CONTROL_COUNT;
    else if (what[0] == 'c' && what[1] == 'o' && what[2] == 'n'
             && what[3] == 't' && what[4] == 'r' && what[5] == 'o'
             && what[6] == 'l' && what[7] >= '0' && what[7] <= '6'
             && what[8] == '_' && what[9] == 'm' && what[10] == 'i'
             && what[11] == 'n' && what[12] == 0)
        *got = foundation_controls[what[7] - '0'].minimum;
    else if (what[0] == 'c' && what[1] == 'o' && what[2] == 'n'
             && what[3] == 't' && what[4] == 'r' && what[5] == 'o'
             && what[6] == 'l' && what[7] >= '0' && what[7] <= '6'
             && what[8] == '_' && what[9] == 'm' && what[10] == 'a'
             && what[11] == 'x' && what[12] == 0)
        *got = foundation_controls[what[7] - '0'].maximum;
    else if (what[0] == 'e' && what[1] == 'n' && what[2] == 'c' && what[3] >= '0' && what[3] <= '6'
             && what[4] == 0)
        *got = voice.encoders[what[3] - '0'];
    else if (same_text(what, "app_name"))
        *got = 10;
    else
        return 0;
    return 1;
}
