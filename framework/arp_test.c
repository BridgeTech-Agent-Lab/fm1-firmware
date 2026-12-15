/* SPDX-License-Identifier: MPL-2.0 */
#include <stdio.h>

#include "arp.h"

typedef struct {
    int notes[32];
    unsigned note_count;
    unsigned silences;
} Log;

static void note(void *context, int value)
{
    Log *log = context;
    if (log->note_count < sizeof log->notes / sizeof log->notes[0])
        log->notes[log->note_count++] = value;
}

static void silence(void *context)
{
    Log *log = context;
    ++log->silences;
}

static int check(int condition, const char *what)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        return 0;
    }
    return 1;
}

static void tick_steps(FmArpeggiator *arp, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        fm_arp_tick(arp);
}

int main(void)
{
    Log log = {0};
    FmArpOutput output = {note, silence, &log};
    FmArpeggiator arp;

    fm_arp_init(&arp, 120u, FM_ARP_CLOCK_INTERNAL, 1u,
                FM_ARP_TYPE_UP, output);
    fm_arp_note_on(&arp, 60);
    fm_arp_note_on(&arp, 64);
    fm_arp_start(&arp);
    if (!check(log.notes[0] == 60 && fm_arp_steps(&arp) == 1u,
               "internal clock starts on the lowest note"))
        return 1;
    tick_steps(&arp, 15u);
    if (!check(log.notes[1] == 64 && fm_arp_steps(&arp) == 2u,
               "internal clock advances at the selected division"))
        return 1;

    fm_arp_set_type(&arp, FM_ARP_TYPE_DOWN);
    if (!check(log.notes[2] == 64, "down pattern starts at the highest note"))
        return 1;
    fm_arp_set_type(&arp, FM_ARP_TYPE_PINGPONG);
    if (!check(log.notes[3] == 60, "ping-pong resets at the lowest note"))
        return 1;
    tick_steps(&arp, 15u);
    if (!check(log.notes[4] == 64, "ping-pong rises to the highest note"))
        return 1;
    tick_steps(&arp, 15u);
    if (!check(log.notes[5] == 60, "ping-pong reverses without endpoint repeats"))
        return 1;

    fm_arp_set_type(&arp, FM_ARP_TYPE_RANDOM);
    unsigned random_start = log.note_count;
    for (unsigned i = 0; i < 6u; ++i)
        tick_steps(&arp, 15u);
    for (unsigned i = random_start; i < log.note_count; ++i)
        if (!check(log.notes[i] == 60 || log.notes[i] == 64,
                   "random pattern stays within held notes"))
            return 1;
    for (unsigned i = random_start + 1u; i < log.note_count; ++i)
        if (!check(log.notes[i] != log.notes[i - 1u],
                   "random pattern avoids immediate repeats"))
            return 1;

    unsigned midi_start = log.note_count;
    fm_arp_stop(&arp);
    fm_arp_set_clock_source(&arp, FM_ARP_CLOCK_MIDI);
    fm_arp_start(&arp);
    if (!check(log.note_count == midi_start, "MIDI clock waits for transport"))
        return 1;
    fm_arp_realtime(&arp, FM_MIDI_REALTIME_START);
    for (unsigned i = 0; i < 12u; ++i)
        fm_arp_realtime(&arp, FM_MIDI_REALTIME_CLOCK);
    fm_arp_tick(&arp);
    if (!check(fm_arp_note(&arp) >= 0 && fm_arp_steps(&arp) == 1u,
               "MIDI clock triggers after the selected pulse division"))
        return 1;
    fm_arp_realtime(&arp, FM_MIDI_REALTIME_STOP);
    if (!check(fm_arp_note(&arp) < 0, "MIDI stop silences the arpeggiator"))
        return 1;

    fm_arp_panic(&arp);
    return check(fm_arp_held_count(&arp) == 0u && log.silences > 0u,
                 "panic clears held notes and output") ? 0 : 1;
}
