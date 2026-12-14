/* SPDX-License-Identifier: MPL-2.0 */
#include "midi.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main(void)
{
    const FmMidiNoteRange low_range = {36u, 55u};

    CHECK(fm_midi_note_allowed(36u, &low_range, 0));
    CHECK(fm_midi_note_allowed(55u, &low_range, 0));
    CHECK(!fm_midi_note_allowed(35u, &low_range, 0));
    CHECK(!fm_midi_note_allowed(56u, &low_range, 0));
    CHECK(fm_midi_note_allowed(0u, &low_range, 1));
    CHECK(fm_midi_note_allowed(127u, &low_range, 1));
    CHECK(!fm_midi_note_allowed(128u, &low_range, 1));
    return 0;
}
