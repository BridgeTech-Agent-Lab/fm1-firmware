/* SPDX-License-Identifier: MPL-2.0 */
#include "app.h"

#include <stddef.h>
#include "build_id.h"
#include "version.h"
#include "framework/control.h"
#include "framework/arp.h"
#include "framework/credits.h"
#include "framework/display.h"
#include "framework/encoder.h"
#include "framework/fx.h"
#include "framework/gesture.h"
#include "framework/input.h"
#include "framework/led.h"
#include "framework/lfo.h"
#include "framework/lfo_control.h"
#include "framework/midi.h"
#include "framework/note.h"
#include "framework/page.h"
#include "framework/persistence.h"
#include "framework/render.h"
#include "framework/touch.h"
#include "identity.h"
#include "ui/bricks_assets.h"
#include "ui/foundation_splash_assets.h"

typedef struct {
    uint32_t phase;
    uint32_t phase_increment;
    uint32_t envelope;
    int note;
    uint8_t note_source;
    int gate;
    int8_t octave;
    FmGestureRouter gestures;
    int32_t encoders[NE];
    FmEncoderAcceleration encoder_acceleration[NE];
    FmDisplayState display;
    FmLedFrame leds;
    FmFxShell fx;
    FmPageController pages;
    FmInputPump input;
    FmLfoBank lfos;
    FmLfoControl lfo_controls[2];
    int32_t lfo_values[2];
    uint8_t credits_page;
    uint8_t midi_channel;
    uint8_t midi_input_mode;
    FmArpeggiator arp;
    FmNoteTracker notes;
    uint8_t cc_seen;
    uint8_t cc_number;
    uint8_t cc_value;
    /* The probe carries the reusable persistence scheduler but deliberately
     * does not save its own controls or live performance state. */
    FmPersistenceDeferred persistence;
} FoundationOscillator;

static FoundationOscillator voice;

static uint8_t foundation_note_source_for(int note);

enum { FOUNDATION_PLAY_HOLD_FRAMES = 90 };
enum { FOUNDATION_CONTROL_COUNT = NE };
enum { FOUNDATION_LFO_PITCH = 0u, FOUNDATION_LFO_AMPLITUDE = 1u,
       FOUNDATION_LFO_COUNT = 2u };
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
enum { FOUNDATION_PAGE_MIDI_MANAGEMENT = 1,
       FOUNDATION_PAGE_MIDI_MONITOR = 2, FOUNDATION_PAGE_MIDI_INPUT = 3,
       FOUNDATION_PAGE_FX = 4, FOUNDATION_PAGE_FX_2 = 5,
       FOUNDATION_PAGE_EDIT_1 = 6, FOUNDATION_PAGE_EDIT_2 = 7,
       FOUNDATION_PAGE_ENV_1 = 8, FOUNDATION_PAGE_ENV_2 = 9,
       FOUNDATION_PAGE_LFO_1 = 10, FOUNDATION_PAGE_LFO_2 = 11,
       FOUNDATION_PAGE_SAVE_1 = 12, FOUNDATION_PAGE_SAVE_2 = 13,
       FOUNDATION_PAGE_REC_1 = 14, FOUNDATION_PAGE_REC_2 = 15,
       FOUNDATION_PAGE_SEQ_1 = 16, FOUNDATION_PAGE_SEQ_2 = 17 };
enum { FOUNDATION_PAGE_FAMILY_MIDI = 1, FOUNDATION_PAGE_FAMILY_FX = 2,
       FOUNDATION_PAGE_FAMILY_EDIT = 3, FOUNDATION_PAGE_FAMILY_ENV = 4,
       FOUNDATION_PAGE_FAMILY_LFO = 5, FOUNDATION_PAGE_FAMILY_SAVE = 6,
       FOUNDATION_PAGE_FAMILY_REC = 7, FOUNDATION_PAGE_FAMILY_SEQ = 8 };
enum { FOUNDATION_SHORT_PERFORMANCE_BUTTONS =
       (1u << B_OCTDN) | (1u << B_OCTUP) | (1u << B_ARP) };

static const FmPageDescriptor foundation_pages[] = {
    {FOUNDATION_PAGE_MIDI_MANAGEMENT, FOUNDATION_PAGE_FAMILY_MIDI, B_GLO,
     B_HOME, FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_MIDI_MONITOR, FOUNDATION_PAGE_FAMILY_MIDI, B_GLO,
     B_HOME, FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_MIDI_INPUT, FOUNDATION_PAGE_FAMILY_MIDI, B_GLO,
     B_HOME, FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_FX, FOUNDATION_PAGE_FAMILY_FX, B_FX, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_FX_2, FOUNDATION_PAGE_FAMILY_FX, B_FX, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_EDIT_1, FOUNDATION_PAGE_FAMILY_EDIT, B_EDIT, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_EDIT_2, FOUNDATION_PAGE_FAMILY_EDIT, B_EDIT, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_ENV_1, FOUNDATION_PAGE_FAMILY_ENV, B_ENV, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_ENV_2, FOUNDATION_PAGE_FAMILY_ENV, B_ENV, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_LFO_1, FOUNDATION_PAGE_FAMILY_LFO, B_LFO, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_LFO_2, FOUNDATION_PAGE_FAMILY_LFO, B_LFO, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_SAVE_1, FOUNDATION_PAGE_FAMILY_SAVE, B_SAVE, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_SAVE_2, FOUNDATION_PAGE_FAMILY_SAVE, B_SAVE, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_REC_1, FOUNDATION_PAGE_FAMILY_REC, B_REC, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_REC_2, FOUNDATION_PAGE_FAMILY_REC, B_REC, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_SEQ_1, FOUNDATION_PAGE_FAMILY_SEQ, B_SEQ, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS},
    {FOUNDATION_PAGE_SEQ_2, FOUNDATION_PAGE_FAMILY_SEQ, B_SEQ, B_HOME,
     FM_PAGE_SHORT, FOUNDATION_SHORT_PERFORMANCE_BUTTONS}
};

enum { FOUNDATION_PAGE_COUNT = sizeof foundation_pages /
                                sizeof foundation_pages[0] };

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
static const char *const foundation_midi_input_name[] = {
    "ALL", "OFF", "USB", "MIDI"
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
static const FmControlDescriptor foundation_midi_input_control = {
    505u, "MIDI IN", "source", FM_MIDI_INPUT_ALL, FM_MIDI_INPUT_TRS,
    FM_MIDI_INPUT_ALL, FM_CONTROL_EDITABLE
};

static const FmControlDescriptor foundation_lfo_7bit_control = {
    600u, "LFO", "value", 0, 127, 0, FM_CONTROL_EDITABLE
};
static const FmControlDescriptor foundation_lfo_waveform_control = {
    601u, "LFO WAVE", "waveform", FM_LFO_SINE, FM_LFO_SQUARE,
    FM_LFO_SINE, FM_CONTROL_EDITABLE
};
static const char *const foundation_lfo_waveform_name[] = {
    "SINE", "TRI", "SAW+", "SAW-", "SQUARE"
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

static const FmCreditsDescriptor foundation_credits = {
    "FM1 FOUNDATION", FOUNDATION_BUILD_LABEL, FOUNDATION_PACKAGE_ID,
    "CHARLES VESTAL", "FM1-BASE", "MPL-2.0",
    "INDEPENDENT PROJECT", B_HOME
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

static void foundation_arp_note(void *context, int note)
{
    FoundationOscillator *instrument = context;

    fm_lfo_bank_retrigger(&instrument->lfos);
    instrument->note = note;
    instrument->note_source = FM_NOTE_SOURCE_COUNT;
    instrument->phase = 0u;
    instrument->phase_increment = note_phase_increment(note);
    instrument->envelope = 0u;
    instrument->gate = 1;
}

static void foundation_arp_silence(void *context)
{
    FoundationOscillator *instrument = context;

    instrument->phase_increment = 0u;
    instrument->envelope = 0u;
    instrument->note = -1;
    instrument->note_source = FM_NOTE_SOURCE_COUNT;
    instrument->gate = 0;
}

static void foundation_input_panic(void *context)
{
    FoundationOscillator *instrument = context;

    fm_arp_panic(&instrument->arp);
    instrument->note = -1;
    instrument->note_source = FM_NOTE_SOURCE_COUNT;
    instrument->phase_increment = 0u;
    instrument->envelope = 0u;
    instrument->gate = 0;
}

static void foundation_panic(void)
{
    fm_input_pump_panic(&voice.input);
}

static void foundation_input_realtime(void *context, uint8_t status)
{
    FoundationOscillator *instrument = context;

    fm_arp_realtime(&instrument->arp, status);
}

static void foundation_input_cc(void *context, const FmMidiMessage *message)
{
    FoundationOscillator *instrument = context;

    instrument->cc_seen = 1u;
    instrument->cc_number = message->data1;
    instrument->cc_value = message->data2;
}

static int foundation_key_to_note(void *context, uint8_t key)
{
    FoundationOscillator *instrument = context;

    return 53 + (int)key + 12 * instrument->octave;
}

static void foundation_input_note(void *context,
                                  const FmInputNoteEvent *event)
{
    FoundationOscillator *instrument = context;

    if ((event->on && !event->transition.became_held)
        || (!event->on && !event->transition.became_released))
        return;
    if (event->on) {
        if (!fm_arp_note_on(&instrument->arp, event->note))
            return;
        if (instrument->arp.active)
            return;
        fm_lfo_bank_retrigger(&instrument->lfos);
        instrument->note = event->note;
        instrument->note_source = event->source;
        instrument->phase_increment = note_phase_increment(event->note);
        instrument->gate = 1;
    } else {
        if (!fm_arp_note_off(&instrument->arp, event->note))
            return;
        if (instrument->arp.active) {
            return;
        } else if (fm_arp_held_count(&instrument->arp)) {
            instrument->note = fm_arp_last_held(&instrument->arp);
            instrument->note_source = foundation_note_source_for(
                instrument->note);
            instrument->phase_increment = note_phase_increment(
                instrument->note);
        } else {
            instrument->note = -1;
            instrument->note_source = FM_NOTE_SOURCE_COUNT;
            instrument->gate = 0;
        }
    }
}

static void foundation_input_init(void)
{
    const FmInputCallbacks callbacks = {
        foundation_input_note,
        foundation_input_cc,
        foundation_input_realtime,
        foundation_input_panic
    };

    fm_input_pump_init(&voice.input, &voice.notes, NKEYS,
                       foundation_key_to_note, &voice, callbacks, &voice);
}

static int foundation_lfo_page(uint8_t page)
{
    return page == FOUNDATION_PAGE_LFO_1 || page == FOUNDATION_PAGE_LFO_2;
}

static uint32_t foundation_lfo_index(uint8_t page)
{
    return page == FOUNDATION_PAGE_LFO_2
        ? FOUNDATION_LFO_AMPLITUDE : FOUNDATION_LFO_PITCH;
}

static void foundation_lfo_apply(uint32_t index)
{
    fm_lfo_control_apply(&voice.lfo_controls[index],
                         fm_lfo_bank_slot(&voice.lfos, index));
}

static void foundation_lfo_init(void)
{
    FmLfoControl *pitch = &voice.lfo_controls[FOUNDATION_LFO_PITCH];
    FmLfoControl *amplitude =
        &voice.lfo_controls[FOUNDATION_LFO_AMPLITUDE];

    fm_lfo_bank_init(&voice.lfos, 44100u, FOUNDATION_LFO_COUNT);
    fm_lfo_control_init(pitch, FM_LFO_RATE_MIN_Q16, 327680u);
    fm_lfo_control_init(amplitude, FM_LFO_RATE_MIN_Q16, 524288u);
    pitch->rate = 120u;
    pitch->depth = 2u;
    pitch->delay = 0u;
    pitch->enabled = 0u;
    pitch->retrigger_on_note = 1u;
    amplitude->rate = 64u;
    amplitude->depth = 64u;
    amplitude->delay = 0u;
    amplitude->enabled = 0u;
    amplitude->retrigger_on_note = 1u;
    foundation_lfo_apply(FOUNDATION_LFO_PITCH);
    foundation_lfo_apply(FOUNDATION_LFO_AMPLITUDE);
}

static uint8_t foundation_note_source_for(int note)
{
    if (note < 0 || note >= FM_NOTE_COUNT)
        return FM_NOTE_SOURCE_COUNT;
    for (uint32_t source = 0; source < FM_NOTE_SOURCE_COUNT; ++source)
        if (voice.notes.source_counts[source][note])
            return (uint8_t)source;
    return FM_NOTE_SOURCE_COUNT;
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

static uint8_t foundation_midi_source(int port)
{
    if (port == PORT_USB)
        return FM_MIDI_SOURCE_USB;
    if (port == PORT_TRS)
        return FM_MIDI_SOURCE_TRS;
    return FM_MIDI_SOURCE_UNKNOWN;
}

static void drain_midi(void)
{
    uint32_t packet;
    int port;

    uint8_t selected_channel = voice.midi_channel == FOUNDATION_MIDI_CHANNEL_OMNI
        ? FM_MIDI_CHANNEL_OMNI : (uint8_t)(voice.midi_channel - 1u);

    fm_input_pump_set_midi_policy(
        &voice.input, foundation_midi_range, selected_channel,
        voice.midi_input_mode, FOUNDATION_DEVELOPER_MODE);
    while (plat_midi_in(&packet, &port)) {
        fm_input_pump_midi(&voice.input, packet, foundation_midi_source(port));
    }
}

static void drain_touch(void)
{
    fm_input_pump_touch(&voice.input, fm_touch_keys());
}

static void drain_buttons(void)
{
    FmGestureEvents events = fm_gesture_update(
        &voice.gestures, plat_buttons(), FOUNDATION_PLAY_HOLD_FRAMES);
    uint32_t performance_buttons = 0u;

    if (events.long_press & (1u << B_PLAY))
        foundation_panic();
    if (voice.credits_page) {
        /* EDIT remains the entry indicator for this long-press modal page.
         * HOME is the universal short-page and modal-page exit control. */
        if (events.short_press & (1u << foundation_credits.exit_button))
            voice.credits_page = 0u;
        return;
    }
    if (voice.pages.active_id != FM_PAGE_NONE) {
        performance_buttons = fm_page_controller_performance_buttons(
            &voice.pages, foundation_pages, FOUNDATION_PAGE_COUNT);

        if (fm_page_controller_exit_if_pressed(
                &voice.pages, foundation_pages, FOUNDATION_PAGE_COUNT,
                events.short_press)) {
            fm_fx_shell_exit(&voice.fx);
            return;
        }
    }
    uint32_t page_pressed = events.pressed & ~(1u << B_EDIT);
    uint8_t entry_button = fm_page_controller_pressed_entry(
        foundation_pages, FOUNDATION_PAGE_COUNT, page_pressed);
    if (entry_button >= 32u &&
        (events.short_press & (1u << B_EDIT)))
        entry_button = B_EDIT;
    if (entry_button < 32u) {
        fm_fx_shell_exit(&voice.fx);
        uint8_t page = fm_page_controller_select(
            &voice.pages, foundation_pages, FOUNDATION_PAGE_COUNT,
            entry_button);
        if (page == FOUNDATION_PAGE_FX || page == FOUNDATION_PAGE_FX_2) {
            fm_fx_shell_enter(&voice.fx);
            fm_fx_shell_select(&voice.fx, page - FOUNDATION_PAGE_FX);
        }
        return;
    }
    if (voice.pages.active_id != FM_PAGE_NONE) {
        if (events.pressed & performance_buttons) {
            if (events.pressed & (1u << B_OCTDN) &&
                voice.octave > FOUNDATION_OCTAVE_MIN)
                --voice.octave;
            if (events.pressed & (1u << B_OCTUP) &&
                voice.octave < FOUNDATION_OCTAVE_MAX)
                ++voice.octave;
        }
        if ((performance_buttons & (1u << B_ARP)) &&
            (events.short_press & (1u << B_ARP))) {
            if (voice.arp.active)
                fm_arp_stop(&voice.arp);
            else
                fm_arp_start(&voice.arp);
        }
        if (voice.pages.active_id == FOUNDATION_PAGE_FX ||
            voice.pages.active_id == FOUNDATION_PAGE_FX_2)
            return;
        return;
    }
    if (events.short_press & (1u << B_ARP)) {
        if (voice.arp.active)
            fm_arp_stop(&voice.arp);
        else
            fm_arp_start(&voice.arp);
        return;
    }
    if (events.long_press & (1u << B_EDIT)) {
        voice.credits_page = 1u;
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
    if (foundation_lfo_page(voice.pages.active_id)) {
        uint32_t index = foundation_lfo_index(voice.pages.active_id);
        FmLfoControl *control = &voice.lfo_controls[index];
        FmLfo *lfo = fm_lfo_bank_slot(&voice.lfos, index);
        int32_t delta;
        int32_t select_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_SELECT], plat_enc(EN_SELECT));

        if (select_delta)
            fm_lfo_control_set_enabled(control, lfo, select_delta > 0);

        delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K1], plat_enc(EN_K1));
        control->rate = (uint8_t)fm_control_clamp(
            &foundation_lfo_7bit_control, (int32_t)control->rate + delta);
        delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K2], plat_enc(EN_K2));
        control->depth = (uint8_t)fm_control_clamp(
            &foundation_lfo_7bit_control, (int32_t)control->depth + delta);
        delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K3], plat_enc(EN_K3));
        control->waveform = (uint8_t)fm_control_clamp(
            &foundation_lfo_waveform_control,
            (int32_t)control->waveform + delta);
        delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K4], plat_enc(EN_K4));
        control->delay = (uint8_t)fm_control_clamp(
            &foundation_lfo_7bit_control, (int32_t)control->delay + delta);
        fm_lfo_control_apply(control, lfo);
        return;
    }
    if (voice.pages.active_id == FOUNDATION_PAGE_MIDI_MANAGEMENT ||
        voice.pages.active_id == FOUNDATION_PAGE_MIDI_MONITOR ||
        voice.pages.active_id == FOUNDATION_PAGE_MIDI_INPUT) {
        int32_t select_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_SELECT], plat_enc(EN_SELECT));
        int32_t channel_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K1], plat_enc(EN_K1));
        int32_t source_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K2], plat_enc(EN_K2));
        int32_t rate_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K3], plat_enc(EN_K3));
        int32_t arp_type_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_K4], plat_enc(EN_K4));

        uint16_t tempo = (uint16_t)fm_control_clamp(
            &foundation_tempo_control,
            (int32_t)voice.arp.tempo + select_delta);
        voice.midi_channel = (uint8_t)fm_control_clamp(
            &foundation_midi_channel_control,
            (int32_t)voice.midi_channel + channel_delta);
        uint8_t source = (uint8_t)fm_control_clamp(
            &foundation_clock_source_control,
            (int32_t)voice.arp.clock_source + source_delta);
        uint8_t rate = (uint8_t)fm_control_clamp(
            &foundation_clock_rate_control,
            (int32_t)voice.arp.clock_rate + rate_delta);
        uint8_t type = (uint8_t)fm_control_clamp(
            &foundation_arp_type_control,
            (int32_t)voice.arp.type + arp_type_delta);
        if (voice.pages.active_id == FOUNDATION_PAGE_MIDI_INPUT) {
            voice.midi_input_mode = (uint8_t)fm_control_clamp(
                &foundation_midi_input_control,
                (int32_t)voice.midi_input_mode + select_delta);
            return;
        }
        fm_arp_set_tempo(&voice.arp, tempo);
        if (source != voice.arp.clock_source)
            fm_arp_set_clock_source(&voice.arp, source);
        fm_arp_set_rate(&voice.arp, rate);
        if (type != voice.arp.type)
            fm_arp_set_type(&voice.arp, type);
        return;
    }
    if (voice.fx.active) {
        int32_t select_delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[EN_SELECT], plat_enc(EN_SELECT));
        if (select_delta)
            fm_fx_shell_set_enabled(&voice.fx, select_delta > 0);
        for (uint32_t role = EN_K1; role <= EN_K4; ++role) {
            int32_t delta = fm_encoder_accelerated_delta(
                &voice.encoder_acceleration[role], plat_enc((int)role));
            fm_fx_shell_adjust(&voice.fx, role - EN_K1, delta);
        }
        return;
    }
    for (uint32_t role = 0; role < NE; ++role) {
        int32_t delta = fm_encoder_accelerated_delta(
            &voice.encoder_acceleration[role], plat_enc((int)role));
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

    if (voice.note_source == FM_NOTE_SOURCE_MIDI && voice.gate &&
        voice.note >= base_note &&
        voice.note < base_note + NKEYS)
        midi_keys |= 1u << (voice.note - base_note);
    uint32_t bright_buttons = buttons;
    bright_buttons = fm_page_controller_led_buttons(
        &voice.pages, foundation_pages, FOUNDATION_PAGE_COUNT,
        bright_buttons);
    if (voice.credits_page)
        bright_buttons |= 1u << foundation_credits.exit_button;
    if (voice.credits_page) {
        bright_buttons |= 1u << B_EDIT;
    }
    if (voice.arp.active)
        bright_buttons |= 1u << B_ARP;
    fm_led_compose(&voice.leds, all_buttons, all_keys, bright_buttons,
                   voice.input.touch_keys, midi_keys, 1);
    fm_led_range_indicate(
        &voice.leds, voice.credits_page ? 0 : voice.octave,
        voice.credits_page ? 0 : FOUNDATION_OCTAVE_MIN,
        voice.credits_page ? 0 : FOUNDATION_OCTAVE_MAX,
        1u << B_OCTDN, 1u << B_OCTUP);
    plat_lights(voice.leds.bright_buttons, voice.leds.bright_keys,
                voice.leds.dim_buttons, voice.leds.dim_keys,
                voice.leds.enabled);
    plat_lights_mid(voice.leds.mid_buttons, voice.leds.mid_keys);
}

void app_init(void)
{
    FmArpOutput arp_output = {
        foundation_arp_note, foundation_arp_silence, &voice
    };

    voice = (FoundationOscillator){0};
    fm_persistence_init(&voice.persistence);
    fm_page_controller_init(&voice.pages);
    fm_fx_shell_init(&voice.fx);
    for (uint32_t index = 0; index < sizeof foundation_fx_descriptors /
                                  sizeof foundation_fx_descriptors[0]; ++index)
        fm_fx_shell_register(&voice.fx, &foundation_fx_descriptors[index]);
    voice.midi_channel = FOUNDATION_MIDI_CHANNEL_OMNI;
    voice.midi_input_mode = FM_MIDI_INPUT_ALL;
    fm_arp_init(&voice.arp, FOUNDATION_DEFAULT_TEMPO,
                FOUNDATION_CLOCK_INTERNAL, FOUNDATION_DEFAULT_CLOCK_RATE,
                FOUNDATION_ARP_UP, arp_output);
    voice.note = -1;
    voice.note_source = FM_NOTE_SOURCE_COUNT;
    foundation_lfo_init();
    foundation_input_init();
}

static uint32_t foundation_pitch_increment(void)
{
    int32_t delta_q16;
    int64_t increment;

    if (!voice.lfos.slots[FOUNDATION_LFO_PITCH].enabled)
        return voice.phase_increment;
    delta_q16 = (voice.lfo_values[FOUNDATION_LFO_PITCH] * 8192) /
                FM_LFO_Q15_MAX;
    increment = (int64_t)voice.phase_increment +
        (((int64_t)voice.phase_increment * delta_q16) >> 16);
    if (increment < 0)
        increment = 0;
    if (increment > 0xFFFFFFFFLL)
        increment = 0xFFFFFFFFLL;
    return (uint32_t)increment;
}

static uint32_t foundation_amplitude(uint32_t amplitude)
{
    int32_t delta_q16;
    uint32_t scale;

    if (!voice.lfos.slots[FOUNDATION_LFO_AMPLITUDE].enabled)
        return amplitude;
    delta_q16 = (voice.lfo_values[FOUNDATION_LFO_AMPLITUDE] * 16384) /
                FM_LFO_Q15_MAX;
    scale = (uint32_t)(65536 + delta_q16);
    return (uint32_t)(((uint64_t)amplitude * scale) >> 16);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const uint32_t master = master_q12 > 4096u ? 4096u : master_q12;
    drain_midi();

    for (uint32_t i = 0; i < n; ++i) {
        int32_t saw = (int32_t)(voice.phase >> 16) - 32768;
        saw -= poly_blep(voice.phase, voice.phase_increment);
        voice.lfo_values[FOUNDATION_LFO_PITCH] =
            fm_lfo_bank_sample(&voice.lfos, FOUNDATION_LFO_PITCH);
        voice.lfo_values[FOUNDATION_LFO_AMPLITUDE] =
            fm_lfo_bank_sample(&voice.lfos, FOUNDATION_LFO_AMPLITUDE);
        voice.phase += foundation_pitch_increment();

        if (voice.gate)
            voice.envelope = voice.envelope > 65280u ? 65535u : voice.envelope + 256u;
        else if (voice.envelope > 0u)
            voice.envelope = voice.envelope > 1323u ? voice.envelope - 1323u : 0u;

        uint32_t amplitude = (voice.envelope * master + 2048u) >> 12;
        amplitude = foundation_amplitude(amplitude);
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
    cv_text(8, 219, &FONT_T, FOUNDATION_VERSION_LABEL, RGB(255, 96, 0));
    cv_blit(0, 0);
}

static void draw_foundation_bricks(int32_t origin_x, int32_t origin_y)
{
    static uint8_t window[4096];
    static uint8_t row[(56u + 1u) / 2u];
    uint32_t input = 0;
    uint32_t output = 0;
    uint32_t window_position = 0;
    uint32_t row_bytes = 0;
    uint8_t control = 0;
    uint8_t control_bits = 0;

    while (output < bricks_width * bricks_height
           && input < bricks_data_size) {
        if (!control_bits) {
            control = bricks_data[input++];
            control_bits = 8;
        }
        if (control & 1u) {
            uint8_t value = bricks_data[input++];
            window[window_position] = value;
            row[row_bytes++] = value;
            window_position = (window_position + 1u) & 4095u;
            ++output;
            if (row_bytes == (bricks_width + 1u) / 2u) {
                for (uint32_t x = 0; x < bricks_width; ++x) {
                    uint32_t color_index =
                        (row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu;
                    cv_rect(origin_x + (int32_t)x, origin_y,
                            1, 1, bricks_colors[color_index]);
                }
                ++origin_y;
                row_bytes = 0;
            }
        } else {
            uint32_t offset = ((uint32_t)bricks_data[input] << 4)
                | ((uint32_t)bricks_data[input + 1u] >> 4);
            uint32_t length = (bricks_data[input + 1u] & 0x0Fu) + 3u;
            input += 2u;
            for (uint32_t i = 0; i < length
                         && output < bricks_width * bricks_height;
                 ++i) {
                uint8_t value = window[(window_position - offset) & 4095u];
                window[window_position] = value;
                row[row_bytes++] = value;
                window_position = (window_position + 1u) & 4095u;
                ++output;
                if (row_bytes == (bricks_width + 1u) / 2u) {
                    for (uint32_t x = 0; x < bricks_width; ++x) {
                        uint32_t color_index =
                            (row[x >> 1] >> ((x & 1u) * 4u)) & 0x0Fu;
                        cv_rect(origin_x + (int32_t)x, origin_y,
                                1, 1, bricks_colors[color_index]);
                    }
                    ++origin_y;
                    row_bytes = 0;
                }
            }
        }
        control >>= 1;
        --control_bits;
    }
}

static void foundation_render_begin(void *context)
{
    (void)context;
    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
}

static void foundation_render_text(void *context, int32_t x, int32_t y,
                                   const char *text, FmRenderStyle style)
{
    (void)context;
    switch (style) {
    case FM_RENDER_TITLE:
        cv_text(x, y, &FONT_B, text, C_HI);
        break;
    case FM_RENDER_HEADING:
        cv_text(x, y, &FONT_M, text, C_HI);
        break;
    case FM_RENDER_VALUE:
        cv_text(x, y, &FONT_B, text, C_HI);
        break;
    case FM_RENDER_SMALL_VALUE:
        cv_text(x, y, &FONT_XS, text, C_HI);
        break;
    case FM_RENDER_UNIT:
        cv_text(x, y, &FONT_XS, text, C_WHITE);
        break;
    case FM_RENDER_DIM:
        cv_text(x, y, &FONT_XS, text, C_DIM);
        break;
    case FM_RENDER_LABEL:
    case FM_RENDER_HELP:
    default:
        cv_text(x, y, &FONT_XS, text, C_GRAY);
        break;
    }
}

static void foundation_render_rect(void *context, int32_t x, int32_t y,
                                   int32_t width, int32_t height,
                                   FmRenderStyle style)
{
    int color = style == FM_RENDER_BAR_VALUE ? C_HI
        : style == FM_RENDER_DIM ? C_BLACK : C_DIM;
    (void)context;
    cv_rect(x, y, width, height, color);
}

static void foundation_render_end(void *context)
{
    (void)context;
    cv_blit(0, 0);
}

static const FmStandardRenderOps foundation_render_ops = {
    foundation_render_begin,
    foundation_render_text,
    foundation_render_rect,
    foundation_render_end,
    0
};

static void foundation_page_strings(char *number, char *count);

static void foundation_render_credits_decoration(void *context)
{
    (void)context;
    draw_foundation_bricks(168, 91);
}

static void draw_midi_page(void)
{
    char tempo[16], channel_value[16];
    char page_number[16], page_count[16];
    const char *channel = "OMNI";
    FmMidiRenderModel model;

    foundation_int_text(voice.arp.tempo, tempo);
    foundation_page_strings(page_number, page_count);
    if (voice.midi_channel != FOUNDATION_MIDI_CHANNEL_OMNI) {
        foundation_int_text(voice.midi_channel, channel_value);
        channel = channel_value;
    }
    model = (FmMidiRenderModel){
        .page = FM_RENDER_MIDI_MANAGEMENT,
        .tempo = tempo,
        .channel = channel,
        .clock = foundation_clock_source_name[voice.arp.clock_source],
        .rate = foundation_clock_rate_name[voice.arp.clock_rate],
        .arp_type = foundation_arp_type_name[voice.arp.type],
        .page_number = page_number,
        .page_count = page_count
    };
    fm_standard_render_midi(&foundation_render_ops, &model);
}

static void draw_midi_monitor_page(void)
{
    char tempo[16], channel_value[16], cc_number[16], cc_value[16], note[16];
    char page_number[16], page_count[16];
    const char *channel = "OMNI";
    const char *last_cc_number = "--";
    const char *last_cc_value = "--";
    const char *note_value = "--";
    foundation_int_text(voice.arp.tempo, tempo);
    foundation_page_strings(page_number, page_count);
    if (voice.midi_channel != FOUNDATION_MIDI_CHANNEL_OMNI) {
        foundation_int_text(voice.midi_channel, channel_value);
        channel = channel_value;
    }
    if (voice.cc_seen) {
        foundation_int_text(voice.cc_number, cc_number);
        foundation_int_text(voice.cc_value, cc_value);
        last_cc_number = cc_number;
        last_cc_value = cc_value;
    }
    if (voice.note >= 0) {
        foundation_int_text(voice.note, note);
        note_value = note;
    }
    FmMidiRenderModel model = {
        .page = FM_RENDER_MIDI_MONITOR,
        .tempo = tempo,
        .channel = channel,
        .clock = foundation_clock_source_name[voice.arp.clock_source],
        .rate = foundation_clock_rate_name[voice.arp.clock_rate],
        .last_cc_number = last_cc_number,
        .last_cc_value = last_cc_value,
        .gate = voice.gate ? "ACTIVE" : "IDLE",
        .note = note_value,
        .page_number = page_number,
        .page_count = page_count
    };
    fm_standard_render_midi(&foundation_render_ops, &model);
}

static void draw_midi_input_page(void)
{
    char channel_value[16];
    char page_number[16], page_count[16];
    const char *channel = "OMNI";
    foundation_page_strings(page_number, page_count);
    if (voice.midi_channel != FOUNDATION_MIDI_CHANNEL_OMNI) {
        foundation_int_text(voice.midi_channel, channel_value);
        channel = channel_value;
    }
    FmMidiRenderModel model = {
        .page = FM_RENDER_MIDI_INPUT,
        .channel = channel,
        .source = foundation_midi_input_name[voice.midi_input_mode],
        .source_selected = voice.midi_input_mode,
        .page_number = page_number,
        .page_count = page_count
    };
    fm_standard_render_midi(&foundation_render_ops, &model);
}

static void draw_credits_page(void)
{
    FmCreditsRenderModel model = {
        .credits = &foundation_credits,
        .authored_by = "HAZE ANDERSON & OPENAI CODEX",
        .decoration = foundation_render_credits_decoration
    };
    fm_standard_render_credits(&foundation_render_ops, &model);
}

static const char *foundation_button_name(uint8_t button)
{
    switch (button) {
    case B_EDIT: return "EDIT";
    case B_ENV: return "ENV";
    case B_LFO: return "LFO";
    case B_GLO: return "GLO";
    case B_FX: return "FX";
    case B_SAVE: return "SAVE";
    case B_ARP: return "ARP";
    case B_REC: return "REC";
    case B_SEQ: return "SEQ";
    default: return "PAGE";
    }
}

static void foundation_page_strings(char *number, char *count)
{
    foundation_int_text((int32_t)fm_page_controller_page_number(
        &voice.pages, foundation_pages, FOUNDATION_PAGE_COUNT), number);
    foundation_int_text((int32_t)fm_page_controller_page_count(
        &voice.pages, foundation_pages, FOUNDATION_PAGE_COUNT), count);
}

static void draw_foundation_stub_page(void)
{
    const FmPageDescriptor *page = fm_page_find(
        foundation_pages, FOUNDATION_PAGE_COUNT, voice.pages.active_id);
    char page_number[16];
    char page_count[16];
    foundation_page_strings(page_number, page_count);
    FmStubRenderModel model = {
        .entry_name = page ? foundation_button_name(page->entry_button) : "PAGE",
        .page_number = page_number,
        .page_count = page_count
    };
    fm_standard_render_stub(&foundation_render_ops, &model);
}

static void draw_lfo_page(void)
{
    uint32_t index = foundation_lfo_index(voice.pages.active_id);
    const FmLfoControl *control = &voice.lfo_controls[index];
    char value[16], page_number[16], page_count[16];
    const char *title = index == FOUNDATION_LFO_PITCH
        ? "LFO 1 / PITCH" : "LFO 2 / AMPLITUDE";

    foundation_page_strings(page_number, page_count);
    cv_begin(FM_DISPLAY_WIDTH, FM_DISPLAY_HEIGHT, C_BLACK);
    cv_rect(9, 8, 222, 224, C_DIM);
    cv_rect(11, 10, 218, 220, C_BLACK);
    cv_text(20, 28, &FONT_B, title, C_HI);
    cv_text(146, 28, &FONT_XS, page_number, C_GRAY);
    cv_text(160, 28, &FONT_XS, "/", C_GRAY);
    cv_text(166, 28, &FONT_XS, page_count, C_GRAY);
    cv_text(146, 214, &FONT_XS, "SELECT ON/OFF", C_GRAY);
    cv_text(20, 62, &FONT_XS, "RATE", C_GRAY);
    foundation_int_text(control->rate, value);
    cv_text(20, 78, &FONT_B, value, C_HI);
    cv_text(20, 112, &FONT_XS, "DEPTH", C_GRAY);
    foundation_int_text(control->depth, value);
    cv_text(20, 128, &FONT_B, value, C_HI);
    cv_text(92, 112, &FONT_XS, "WAVE", C_GRAY);
    cv_text(92, 128, &FONT_B,
            control->waveform <= FM_LFO_SQUARE
                ? foundation_lfo_waveform_name[control->waveform] : "?",
            C_HI);
    cv_text(164, 112, &FONT_XS, "DELAY", C_GRAY);
    foundation_int_text((int32_t)fm_lfo_control_delay_ms(control), value);
    cv_text(164, 128, &FONT_B, value, C_HI);
    cv_text(20, 166, &FONT_XS, "K1 RATE  K2 DEPTH", C_GRAY);
    cv_text(20, 184, &FONT_XS, "K3 WAVE  K4 DELAY", C_GRAY);
    cv_text(20, 214, &FONT_XS,
            control->enabled ? "ACTIVE" : "OFF",
            control->enabled ? C_HI : C_DIM);
    cv_blit(0, 0);
}

static void draw_fx_page(void)
{
    const FmFxDescriptor *effect = fm_fx_shell_selected(&voice.fx);
    char formatted[FM_FX_PARAMETER_COUNT][16];
    char selected[16];
    char page_number[16], page_count[16];
    const char *parameter_values[FM_FX_PARAMETER_COUNT];
    uint8_t parameter_bars[FM_FX_PARAMETER_COUNT];

    foundation_page_strings(page_number, page_count);

    for (uint32_t parameter = 0; parameter < FM_FX_PARAMETER_COUNT;
         ++parameter) {
        int available = effect && parameter < effect->parameter_count;
        if (available) {
            int32_t value = fm_fx_shell_value(&voice.fx, parameter);
            foundation_int_text(value, formatted[parameter]);
            parameter_values[parameter] = formatted[parameter];
        } else {
            parameter_values[parameter] = "--";
        }
        parameter_bars[parameter] = (uint8_t)((fm_fx_shell_value(
            &voice.fx, parameter) + 64) * 40 / 127);
    }
    foundation_int_text((int32_t)voice.fx.selected + 1, selected);
    FmFxRenderModel model = {
        .effect = effect,
        .selected = voice.fx.selected,
        .selected_label = selected,
        .enabled = fm_fx_shell_enabled(&voice.fx) ? "ON" : "OFF",
        .parameter_values = {
            parameter_values[0], parameter_values[1], parameter_values[2],
            parameter_values[3]
        },
        .parameter_bars = {
            parameter_bars[0], parameter_bars[1], parameter_bars[2],
            parameter_bars[3]
        },
        .page_number = page_number,
        .page_count = page_count
    };
    fm_standard_render_fx(&foundation_render_ops, &model);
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
    signature = fm_display_signature_mix(signature,
                                         fm_fx_shell_enabled(&voice.fx));
    for (uint32_t parameter = 0; parameter < FM_FX_PARAMETER_COUNT;
         ++parameter)
        signature = fm_display_signature_mix(
            signature, (uint32_t)fm_fx_shell_value(&voice.fx, parameter));
    signature = fm_display_signature_mix(signature, voice.gate);
    signature = fm_display_signature_mix(signature, voice.credits_page);
    signature = fm_display_signature_mix(signature, voice.pages.active_id);
    signature = fm_display_signature_mix(signature, voice.midi_channel);
    signature = fm_display_signature_mix(signature, voice.midi_input_mode);
    signature = fm_display_signature_mix(signature, voice.arp.clock_source);
    signature = fm_display_signature_mix(signature, voice.arp.clock_rate);
    signature = fm_display_signature_mix(signature, voice.arp.tempo);
    signature = fm_display_signature_mix(signature, voice.arp.type);
    signature = fm_display_signature_mix(signature, voice.arp.active);
    signature = fm_display_signature_mix(signature, voice.arp.note_valid);
    signature = fm_display_signature_mix(signature, (uint32_t)(voice.arp.note + 1));
    signature = fm_display_signature_mix(signature, voice.arp.steps);
    signature = fm_display_signature_mix(signature, voice.octave);
    signature = fm_display_signature_mix(signature, master);
    signature = fm_display_signature_mix(signature, voice.cc_seen);
    signature = fm_display_signature_mix(signature, voice.cc_number);
    signature = fm_display_signature_mix(signature, voice.cc_value);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[0].rate);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[0].depth);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[0].waveform);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[0].delay);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[1].rate);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[1].depth);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[1].waveform);
    signature = fm_display_signature_mix(signature,
                                         voice.lfo_controls[1].delay);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)voice.lfo_values[0]);
    signature = fm_display_signature_mix(signature,
                                         (uint32_t)voice.lfo_values[1]);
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
    if (voice.pages.active_id == FOUNDATION_PAGE_MIDI_MONITOR) {
        draw_midi_monitor_page();
        return;
    }
    if (voice.pages.active_id == FOUNDATION_PAGE_MIDI_INPUT) {
        draw_midi_input_page();
        return;
    }
    if (voice.pages.active_id == FOUNDATION_PAGE_MIDI_MANAGEMENT) {
        draw_midi_page();
        return;
    }
    if (voice.fx.active) {
        draw_fx_page();
        return;
    }
    if (foundation_lfo_page(voice.pages.active_id)) {
        draw_lfo_page();
        return;
    }
    if (voice.pages.active_id != FM_PAGE_NONE) {
        draw_foundation_stub_page();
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
    cv_text(104, 205, &FONT_XS, "ARP", voice.arp.active ? C_HI : C_GRAY);
    cv_text(132, 205, &FONT_XS, voice.arp.active ? "UP" : "OFF",
            voice.arp.active ? C_HI : C_DIM);
    cv_blit(0, 0);
}

void app_ui_init(void)
{
    fm_touch_enable();
    lcd_fill(0, 0, 240, 240, C_BLACK);
}
void app_frame(void)
{
    fm_touch_poll();
    drain_touch();
    drain_buttons();
    drain_encoders();
    fm_arp_tick(&voice.arp);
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
        *got = (int)fm_arp_held_count(&voice.arp);
    else if (same_text(what, "cc_number"))
        *got = voice.cc_seen ? (int)voice.cc_number : -1;
    else if (same_text(what, "cc_value"))
        *got = voice.cc_seen ? (int)voice.cc_value : -1;
    else if (same_text(what, "octave"))
        *got = voice.octave;
    else if (same_text(what, "led_buttons"))
        *got = (int)voice.leds.bright_buttons;
    else if (same_text(what, "led_mid_buttons"))
        *got = (int)voice.leds.mid_buttons;
    else if (same_text(what, "led_keys"))
        *got = (int)voice.leds.bright_keys;
    else if (same_text(what, "fx_page"))
        *got = voice.fx.active;
    else if (same_text(what, "page"))
        *got = voice.pages.active_id;
    else if (same_text(what, "fx_selected"))
        *got = voice.fx.active ? (int)voice.fx.selected : -1;
    else if (same_text(what, "fx_enabled"))
        *got = fm_fx_shell_enabled(&voice.fx);
    else if (same_text(what, "midi_page"))
        *got = (voice.pages.active_id == FOUNDATION_PAGE_MIDI_MANAGEMENT ||
                voice.pages.active_id == FOUNDATION_PAGE_MIDI_MONITOR ||
                voice.pages.active_id == FOUNDATION_PAGE_MIDI_INPUT)
            ? (int)voice.pages.active_id : 0;
    else if (same_text(what, "credits_page"))
        *got = voice.credits_page;
    else if (same_text(what, "midi_channel"))
        *got = voice.midi_channel;
    else if (same_text(what, "midi_input"))
        *got = voice.midi_input_mode;
    else if (same_text(what, "midi_clock_source"))
        *got = voice.arp.clock_source;
    else if (same_text(what, "midi_clock_rate"))
        *got = voice.arp.clock_rate;
    else if (same_text(what, "midi_tempo"))
        *got = voice.arp.tempo;
    else if (same_text(what, "arp_type"))
        *got = voice.arp.type;
    else if (same_text(what, "arp_active"))
        *got = voice.arp.active;
    else if (same_text(what, "lfo1_enabled"))
        *got = voice.lfo_controls[FOUNDATION_LFO_PITCH].enabled;
    else if (same_text(what, "lfo1_rate"))
        *got = voice.lfo_controls[FOUNDATION_LFO_PITCH].rate;
    else if (same_text(what, "lfo1_depth"))
        *got = voice.lfo_controls[FOUNDATION_LFO_PITCH].depth;
    else if (same_text(what, "lfo1_waveform"))
        *got = voice.lfo_controls[FOUNDATION_LFO_PITCH].waveform;
    else if (same_text(what, "lfo1_delay"))
        *got = voice.lfo_controls[FOUNDATION_LFO_PITCH].delay;
    else if (same_text(what, "lfo2_enabled"))
        *got = voice.lfo_controls[FOUNDATION_LFO_AMPLITUDE].enabled;
    else if (same_text(what, "lfo2_rate"))
        *got = voice.lfo_controls[FOUNDATION_LFO_AMPLITUDE].rate;
    else if (same_text(what, "lfo2_depth"))
        *got = voice.lfo_controls[FOUNDATION_LFO_AMPLITUDE].depth;
    else if (same_text(what, "lfo2_waveform"))
        *got = voice.lfo_controls[FOUNDATION_LFO_AMPLITUDE].waveform;
    else if (same_text(what, "lfo2_delay"))
        *got = voice.lfo_controls[FOUNDATION_LFO_AMPLITUDE].delay;
    else if (same_text(what, "lfo1_value"))
        *got = voice.lfo_values[FOUNDATION_LFO_PITCH];
    else if (same_text(what, "lfo2_value"))
        *got = voice.lfo_values[FOUNDATION_LFO_AMPLITUDE];
    else if (same_text(what, "arp_note"))
        *got = fm_arp_note(&voice.arp);
    else if (same_text(what, "arp_steps"))
        *got = (int)fm_arp_steps(&voice.arp);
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
