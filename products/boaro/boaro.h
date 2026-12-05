#ifndef FM1_PRODUCTS_BOARO_H
#define FM1_PRODUCTS_BOARO_H

#include "framework/instrument.h"

enum {
    BOARO_FILTER = 1,     /* global live Filter, normalized 0..1, initial 0.5 */
    BOARO_MASTER = 2,     /* global MASTER, linear gain 0..1, initial 0.5 */
    BOARO_EMPHASIS = 3,   /* feedback control, normalized 0..1, initial 0.0 */
    BOARO_PATCH_VERSION = 1
};

/* Caller-owned working memory. Use the functions below to change state. */
typedef struct {
    unsigned sample_rate;
    uint8_t held[128];        /* oldest to newest unique key */
    float velocities[128];
    size_t held_count;
    double phase[2];
    double increment[2];
    double poles[4];
    double coefficient;
    double envelope;
    double attack_step;
    double release_step;
    float filter;
    float master;
    float emphasis;
    float velocity;
} Boaro;

/* Valid sample rates are 8000..96000 Hz inclusive. Starts idle. */
bool boaro_init(Boaro *voice, unsigned sample_rate);
FmInstrument boaro_instrument(Boaro *voice);
/* Most recently held note, or -1 while idle/releasing. */
int boaro_active_note(const Boaro *voice);

#endif
