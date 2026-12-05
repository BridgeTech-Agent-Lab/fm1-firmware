#include "products/boaro/boaro.h"

#include <math.h>

#define CONTROL(id, name, unit, low, high, initial) \
    [id - 1] = { id, name, unit, low, high, initial }

const FmParameter boaro_parameters[BOARO_OCTAVE] = {
    CONTROL(BOARO_FILTER, "Filter", "normalized", 0, 1, 0.5f),
    CONTROL(BOARO_MASTER, "MASTER", "linear gain", 0, 1, 0.5f),
    CONTROL(BOARO_EMPHASIS, "Emphasis", "normalized", 0, 1, 0),
    CONTROL(BOARO_CUTOFF, "Stored cutoff", "normalized", 0, 1, 0.5f),
    CONTROL(BOARO_RANGE, "Base range", "octaves", -1, 1, 0),
    CONTROL(BOARO_GLIDE_MS, "Glide time", "ms", 0, 1000, 120),
    CONTROL(BOARO_TUNE_CENTS, "Tuning", "cents", -100, 100, 0),
    CONTROL(BOARO_BEAT_CENTS, "Beat detune", "cents", -40, 40, 5),
    CONTROL(BOARO_B_INTERVAL, "Oscillator B interval", "semitones", -12, 12, 0),
    CONTROL(BOARO_MIX, "Oscillator B mix", "B fraction", 0, 1, 0.5f),
    CONTROL(BOARO_AMP_ATTACK_MS, "Loudness attack", "ms", 1, 1000, 5),
    CONTROL(BOARO_AMP_SUSTAIN, "Loudness sustain", "normalized", 0, 1, 1),
    CONTROL(BOARO_AMP_DECAY_MS, "Loudness decay", "ms", 1, 2000, 30),
    CONTROL(BOARO_CONTOUR_AMOUNT, "Filter contour amount", "normalized", 0, 1, 0),
    CONTROL(BOARO_CONTOUR_ATTACK_MS, "Filter contour attack", "ms", 1, 1000, 12),
    CONTROL(BOARO_CONTOUR_DECAY_MS, "Filter contour decay", "ms", 1, 2000, 140),
    CONTROL(BOARO_MODE, "Mode", "0 Variable, 1 Toro, 2 Tuba, 3 Bass", 0, 3, BOARO_VARIABLE),
    CONTROL(BOARO_GLIDE, "Glide", "switch", 0, 1, 0),
    CONTROL(BOARO_DECAY, "Decay", "switch", 0, 1, 0),
    CONTROL(BOARO_OCTAVE, "Performance octave", "octaves up", 0, 1, 0)
};

/* Original host voicings. The reference material establishes the identity of
 * the three fixed sounds; these values are engineering choices for audition. */
static const BoaroPatch fixed[] = {
    [BOARO_TORO - 1] = { .value = {
        [BOARO_EMPHASIS] = 0.32f, [BOARO_CUTOFF] = 0.62f,
        [BOARO_RANGE] = 0, [BOARO_GLIDE_MS] = 140,
        [BOARO_TUNE_CENTS] = 0, [BOARO_BEAT_CENTS] = 8,
        [BOARO_B_INTERVAL] = 0, [BOARO_MIX] = 0.53f,
        [BOARO_AMP_ATTACK_MS] = 6, [BOARO_AMP_SUSTAIN] = 0.84f, [BOARO_AMP_DECAY_MS] = 230,
        [BOARO_CONTOUR_AMOUNT] = 0.50f, [BOARO_CONTOUR_ATTACK_MS] = 9,
        [BOARO_CONTOUR_DECAY_MS] = 220
    } },
    [BOARO_TUBA - 1] = { .value = {
        [BOARO_EMPHASIS] = 0.17f, [BOARO_CUTOFF] = 0.45f,
        [BOARO_RANGE] = 0, [BOARO_GLIDE_MS] = 80,
        [BOARO_TUNE_CENTS] = 0, [BOARO_BEAT_CENTS] = -3,
        [BOARO_B_INTERVAL] = 12, [BOARO_MIX] = 0.20f,
        [BOARO_AMP_ATTACK_MS] = 28, [BOARO_AMP_SUSTAIN] = 0.73f, [BOARO_AMP_DECAY_MS] = 155,
        [BOARO_CONTOUR_AMOUNT] = 0.31f, [BOARO_CONTOUR_ATTACK_MS] = 35,
        [BOARO_CONTOUR_DECAY_MS] = 160
    } },
    [BOARO_BASS - 1] = { .value = {
        [BOARO_EMPHASIS] = 0.12f, [BOARO_CUTOFF] = 0.31f,
        [BOARO_RANGE] = 0, [BOARO_GLIDE_MS] = 95,
        [BOARO_TUNE_CENTS] = 0, [BOARO_BEAT_CENTS] = 2,
        [BOARO_B_INTERVAL] = -12, [BOARO_MIX] = 0.32f,
        [BOARO_AMP_ATTACK_MS] = 3, [BOARO_AMP_SUSTAIN] = 0.65f, [BOARO_AMP_DECAY_MS] = 100,
        [BOARO_CONTOUR_AMOUNT] = 0.63f, [BOARO_CONTOUR_ATTACK_MS] = 3,
        [BOARO_CONTOUR_DECAY_MS] = 68
    } }
};

static bool patch_control(uint16_t id)
{
    return id >= BOARO_EMPHASIS && id <= BOARO_CONTOUR_DECAY_MS;
}

void boaro_controls_init(Boaro *voice)
{
    voice->mode = BOARO_VARIABLE;
    voice->filter = boaro_parameters[BOARO_FILTER - 1].initial;
    voice->master = boaro_parameters[BOARO_MASTER - 1].initial;
    for (uint16_t id = BOARO_EMPHASIS; id <= BOARO_CONTOUR_DECAY_MS; ++id)
        voice->variable.value[id] = boaro_parameters[id - 1].initial;
    /* The instrument initializes the entire instance to zero before this call. */
}

const BoaroPatch *boaro_patch(const Boaro *voice)
{
    return voice->mode == BOARO_VARIABLE ? &voice->variable : &fixed[voice->mode - 1];
}

bool boaro_get_parameter(const Boaro *voice, uint16_t id, float *value)
{
    if (!voice || !value)
        return false;
    switch (id) {
    case BOARO_FILTER: *value = voice->filter; break;
    case BOARO_MASTER: *value = voice->master; break;
    case BOARO_MODE: *value = (float)voice->mode; break;
    case BOARO_GLIDE: *value = voice->glide; break;
    case BOARO_DECAY: *value = voice->decay; break;
    case BOARO_OCTAVE: *value = voice->octave; break;
    default:
        if (!patch_control(id))
            return false;
        *value = boaro_patch(voice)->value[id];
    }
    return true;
}

bool boaro_set_parameter(Boaro *voice, uint16_t id, float value)
{
    /* The dispatcher checks the complete block before invoking this hook. */
    float current;
    if (!boaro_get_parameter(voice, id, &current))
        return false;
    const FmParameter *p = &boaro_parameters[id - 1];
    if (!(value >= p->minimum && value <= p->maximum))
        return false;

    if (id == BOARO_RANGE || id >= BOARO_MODE)
        value = (float)floor((double)value + 0.5);
    if (id == BOARO_MODE)
        ++voice->recall_count;
    if (current == value)
        return false;

    switch (id) {
    case BOARO_FILTER: voice->filter = value; break;
    case BOARO_MASTER: voice->master = value; break;
    case BOARO_MODE: voice->mode = (BoaroMode)(unsigned)value; break;
    case BOARO_GLIDE: voice->glide = value != 0; break;
    case BOARO_DECAY: voice->decay = value != 0; break;
    case BOARO_OCTAVE: voice->octave = value != 0; break;
    default:
        if (voice->mode != BOARO_VARIABLE)
            return false;
        voice->variable.value[id] = value;
    }
    return true;
}

bool boaro_pickup_sample(BoaroPickup *pickup, const Boaro *voice, uint16_t id,
                         float normalized, size_t offset, FmEvent *out)
{
    float value;
    if (!pickup || !out || !(normalized >= 0 && normalized <= 1) ||
        offset >= FM_MAX_FRAMES || !boaro_get_parameter(voice, id, &value))
        return false;
    if (id == BOARO_RANGE || id >= BOARO_MODE ||
        (patch_control(id) && voice->mode != BOARO_VARIABLE)) {
        *pickup = (BoaroPickup){0};
        return false;
    }

    const FmParameter *p = &boaro_parameters[id - 1];
    float target = (value - p->minimum) / (p->maximum - p->minimum);
    if (pickup->id != id || pickup->recall_count != voice->recall_count ||
        pickup->expected != value) {
        *pickup = (BoaroPickup){ .id = id, .recall_count = voice->recall_count,
                                 .previous = normalized, .expected = value };
    }

    if (!pickup->caught) {
        bool crossed = (pickup->previous <= target && normalized >= target) ||
                       (pickup->previous >= target && normalized <= target);
        pickup->previous = normalized;
        if (!crossed)
            return false;
        pickup->caught = true;
        pickup->anchor = normalized;
        pickup->anchor_value = value;
    } else {
        if (normalized == pickup->previous)
            return false;
        /* Keep unit slope after a coarse crossing, even near an end stop.
         * Rebase at an endpoint so a full sweep can recover the full range. */
        double travel = (double)normalized - pickup->anchor;
        double moved = pickup->anchor_value + travel * (p->maximum - p->minimum);
        value = (float)fmax(p->minimum, fmin(p->maximum, moved));

        if (normalized == 0 || normalized == 1) {
            pickup->anchor = normalized;
            pickup->anchor_value = value;
        }
        pickup->previous = normalized;
    }
    pickup->expected = value;
    *out = (FmEvent){ offset, FM_PARAMETER, id, value };
    return true;
}
