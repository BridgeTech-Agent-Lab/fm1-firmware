#ifndef FM1_PRODUCTS_BOARO_H
#define FM1_PRODUCTS_BOARO_H

#include "framework/instrument.h"

/* Stable product-local logical IDs, with units and limits in boaro_parameters. */
enum {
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
    BOARO_OCTAVE = 20,
    BOARO_PATCH_VERSION = 2
};

typedef enum {
    BOARO_VARIABLE = 0, BOARO_TORO = 1, BOARO_TUBA = 2, BOARO_BASS = 3
} BoaroMode;

typedef struct {
    /* Patch controls indexed by stable ID (EMPHASIS..CONTOUR_DECAY_MS). */
    float value[BOARO_CONTOUR_DECAY_MS + 1];
} BoaroPatch;

/* Caller-owned working memory. Use the functions below to access state. */
typedef struct {
    unsigned sample_rate;
    uint8_t held[128];       /* oldest to newest unique key */
    float velocities[128];
    size_t held_count;
    double phase[2], poles[4];
    double envelope, filter_envelope;
    double pitch_hz, target_hz, glide_step;
    unsigned glide_remaining;
    bool loudness_attacking, filter_attacking;
    float velocity;
    BoaroPatch variable;
    BoaroMode mode;
    float filter, master;
    bool glide, decay, octave;
    uint64_t recall_count;
} Boaro;

/* Valid sample rates are 8000..96000 Hz inclusive. Starts idle in Variable. */
bool boaro_init(Boaro *voice, unsigned sample_rate);
FmInstrument boaro_instrument(Boaro *voice);
int boaro_active_note(const Boaro *voice); /* -1 while idle or releasing */

extern const FmParameter boaro_parameters[BOARO_OCTAVE];
const BoaroPatch *boaro_patch(const Boaro *voice);
bool boaro_get_parameter(const Boaro *voice, uint16_t id, float *value);

/* Internal lifecycle and dispatch hooks for the instrument implementation. */
void boaro_controls_init(Boaro *voice);
bool boaro_set_parameter(Boaro *voice, uint16_t id, float value);

/* One per absolute knob. Zero-initialize, and reset to zero on explicit
 * rebinding or voice replacement. Offers continuous controls only. */
typedef struct {
    uint16_t id;
    uint64_t recall_count;
    float previous, expected, anchor, anchor_value;
    bool caught;
} BoaroPickup;

/* Return true when an FM_PARAMETER event should be submitted. Process earlier
 * events before polling and apply each emitted event before the next poll.
 * A rebind, recall or external logical edit rearms the pickup. */
bool boaro_pickup_sample(BoaroPickup *pickup, const Boaro *voice, uint16_t id,
                         float normalized, size_t offset, FmEvent *out);

#endif
