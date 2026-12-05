#include "products/boaro/boaro.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Original phrase. Recall each mode on held notes, then restore Variable. */
enum { RATE = 48000, BLOCK = 64, DEMO_FRAMES = 2 * RATE,
       MAX_FRAMES = 60 * RATE, MAX_SCORE_EVENTS = 4096 };
static const FmEvent demo[] = {
    {480,   FM_NOTE_ON,   45,           0.8f},
    {9600,  FM_PARAMETER, BOARO_FILTER, 0.7f},
    {19200, FM_PARAMETER, BOARO_MODE,   BOARO_TORO},
    {21000, FM_NOTE_ON,   52,           0.7f},
    {31800, FM_NOTE_OFF,  52,           0},
    {38400, FM_PARAMETER, BOARO_MODE,   BOARO_TUBA},
    {40000, FM_PARAMETER, BOARO_FILTER, 0.35f},
    {48000, FM_NOTE_OFF,  45,           0},
    {52800, FM_NOTE_ON,   38,           0.9f},
    {57600, FM_PARAMETER, BOARO_MODE,   BOARO_BASS},
    {58000, FM_PARAMETER, BOARO_FILTER, 0.8f},
    {72000, FM_PARAMETER, BOARO_MODE,   BOARO_VARIABLE},
    {75000, FM_PARAMETER, BOARO_MASTER, 0.35f},
    {86400, FM_NOTE_OFF,  38,           0}
};

static bool unsigned_value(const char *word, unsigned long limit, unsigned long *value)
{
    if (!word || *word < '0' || *word > '9')
        return false;
    char *end;
    errno = 0;
    *value = strtoul(word, &end, 10);
    return !errno && !*end && *value <= limit;
}

static bool float_value(const char *word, float *value)
{
    if (!word || !*word)
        return false;
    char *end;
    errno = 0;
    *value = strtof(word, &end);
    return !errno && !*end && isfinite(*value);
}

/* Returns 1 for a line, 0 at clean EOF and -1 for a malformed/failed read. */
static int score_line(char *line, size_t capacity)
{
    size_t length = 0;
    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        if (!c || length + 1 >= capacity)
            return -1;
        line[length++] = (char)c;
    }
    line[length] = '\0';
    if (ferror(stdin))
        return -1;
    return length || c != EOF;
}

static const char whitespace[] = " \t\r";

/* Continue tokenizing one score or panel command after its action word. */
static bool read_event(const char *action, FmEvent *event)
{
    const char *id = strtok(NULL, whitespace);
    const char *argument = strtok(NULL, whitespace);
    unsigned long index;
    if (!action || !unsigned_value(id, UINT16_MAX, &index) || strtok(NULL, whitespace))
        return false;
    event->id = (uint16_t)index;
    if (strcmp(action, "off") == 0 && !argument) {
        event->type = FM_NOTE_OFF;
        event->value = 0;
    } else if (strcmp(action, "on") == 0 && float_value(argument, &event->value)) {
        event->type = FM_NOTE_ON;
    } else if (strcmp(action, "set") == 0 && float_value(argument, &event->value)) {
        event->type = FM_PARAMETER;
    } else {
        return false;
    }
    return true;
}

static bool read_score(FmEvent *score, size_t *count, size_t frames)
{
    size_t line_number = 0;
    char line[256];
    int result;
    *count = 0;
    while ((result = score_line(line, sizeof(line))) > 0) {
        ++line_number;
        line[strcspn(line, "#")] = '\0';
        char *frame = strtok(line, whitespace);
        if (!frame)
            continue;
        unsigned long offset;
        if (*count == MAX_SCORE_EVENTS || !unsigned_value(frame, frames - 1, &offset) ||
            (*count && offset < score[*count - 1].offset))
            goto invalid;
        FmEvent event = { .offset = offset };
        if (!read_event(strtok(NULL, whitespace), &event))
            goto invalid;
        score[(*count)++] = event;
    }
    if (result == 0)
        return true;
    ++line_number;
invalid:
    fprintf(stderr, "Invalid score at line %zu\n", line_number);
    return false;
}

/* Panel protocol: active MIDI note (-1 at rest), then effective values in
 * --controls order. Send one snapshot at startup and after every valid event. */
static bool write_panel_state(const Boaro *voice, const FmInstrument *instrument)
{
    printf("%d", boaro_active_note(voice));
    for (size_t i = 0; i < instrument->parameter_count; ++i) {
        float value;
        if (!boaro_get_parameter(voice, instrument->parameters[i].id, &value))
            return false;
        printf(" %.9g", value);
    }
    putchar('\n');
    return fflush(stdout) == 0 && !ferror(stdout);
}

static bool run_panel(const Boaro *voice, const FmInstrument *instrument)
{
    char line[256];
    int result;
    if (!write_panel_state(voice, instrument))
        return false;
    while ((result = score_line(line, sizeof(line))) > 0) {
        FmEvent event = {0};
        float sample;
        if (!read_event(strtok(line, whitespace), &event) ||
            !fm_render_block(instrument, &sample, 1, &event, 1)) {
            if (puts("error") == EOF || fflush(stdout) == EOF)
                return false;
        } else if (!write_panel_state(voice, instrument)) {
            return false;
        }
    }
    return result == 0;
}

static void little_endian(unsigned long value, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; ++i) {
        putchar((int)(value & 255u));
        value >>= 8;
    }
}

static bool write_wav(const int16_t *pcm, size_t frames)
{
    fwrite("RIFF", 1, 4, stdout);
    little_endian(36 + 2 * frames, 4);
    fwrite("WAVEfmt ", 1, 8, stdout);
    little_endian(16, 4);
    little_endian(1, 2);
    little_endian(1, 2);
    little_endian(RATE, 4);
    little_endian(2 * RATE, 4);
    little_endian(2, 2);
    little_endian(16, 2);
    fwrite("data", 1, 4, stdout);
    little_endian(2 * frames, 4);
    for (size_t i = 0; i < frames; ++i)
        little_endian((uint16_t)pcm[i], 2);
    if (fflush(stdout) == EOF || ferror(stdout)) {
        fputs("Could not write WAV stream\n", stderr);
        return false;
    }
    return true;
}

static bool render_score(FmInstrument *instrument, const FmEvent *score, size_t count,
                         int16_t *pcm, size_t frames)
{
    size_t next = 0;
    double energy = 0, peak = 0;
    for (size_t start = 0; start < frames; start += BLOCK) {
        size_t length = frames - start < BLOCK ? frames - start : BLOCK;
        FmEvent local[FM_MAX_EVENTS];
        size_t n = 0;
        while (next < count && score[next].offset < start + length) {
            if (n == FM_MAX_EVENTS) {
                fprintf(stderr, "Too many events in block starting at frame %zu\n", start);
                return false;
            }
            local[n] = score[next++];
            local[n++].offset -= start;
        }
        float mono[BLOCK];
        if (!fm_render_block(instrument, mono, length, local, n)) {
            fprintf(stderr, "Rejected event in block starting at frame %zu\n", start);
            return false;
        }
        for (size_t i = 0; i < length; ++i) {
            const double sample = mono[i];
            if (!isfinite(sample) || fabs(sample) > 1) {
                fprintf(stderr, "Output out of range at frame %zu\n", start + i);
                return false;
            }
            energy += sample * sample;
            peak = fmax(peak, fabs(sample));
            pcm[start + i] = (int16_t)lround(sample * 32767.0);
        }
    }
    fprintf(stderr, "%zu frames at %u Hz, peak %.6f, RMS %.6f\n",
            frames, (unsigned)RATE, peak, sqrt(energy / frames));
    return true;
}

int main(int argc, char **argv)
{
    Boaro voice;
    if (!boaro_init(&voice, RATE))
        return EXIT_FAILURE;
    FmInstrument instrument = boaro_instrument(&voice);
    if (argc == 2 && strcmp(argv[1], "--panel") == 0)
        return run_panel(&voice, &instrument) ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc == 2 && strcmp(argv[1], "--controls") == 0) {
        printf("BoarO logical schema v%d\nid\tname\tunit\tmin\tmax\tinitial\n", BOARO_PATCH_VERSION);
        for (size_t i = 0; i < instrument.parameter_count; ++i) {
            const FmParameter *p = &instrument.parameters[i];
            printf("%u\t%s\t%s\t%g\t%g\t%g\n", (unsigned)p->id,
                   p->name, p->unit, p->minimum, p->maximum, p->initial);
        }
        return fflush(stdout) == 0 && !ferror(stdout) ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    const FmEvent *events = demo;
    size_t count = sizeof(demo) / sizeof(demo[0]);
    unsigned long frames = DEMO_FRAMES;
    if (argc != 1) {
        if (argc != 3 || strcmp(argv[1], "--score") != 0 ||
            !unsigned_value(argv[2], MAX_FRAMES, &frames) || frames == 0) {
            fputs("Usage: boaro-probe [--controls | --panel | --score FRAMES < score.txt]\n", stderr);
            return EXIT_FAILURE;
        }
        static FmEvent score[MAX_SCORE_EVENTS];
        if (!read_score(score, &count, frames))
            return EXIT_FAILURE;
        events = score;
    }
    /* Stage a bounded number of PCM samples so rejected scores emit no WAV. */
    int16_t *pcm = malloc(frames * sizeof(*pcm));
    if (!pcm) {
        fputs("Insufficient memory for score\n", stderr);
        return EXIT_FAILURE;
    }
    bool ok = render_score(&instrument, events, count, pcm, frames) && write_wav(pcm, frames);
    free(pcm);
    if (ok) {
        static const char *const mode_names[] = {
            [BOARO_VARIABLE] = "Variable", [BOARO_TORO] = "Toro",
            [BOARO_TUBA] = "Tuba", [BOARO_BASS] = "Bass"
        };
        fprintf(stderr, "Mode %s, Filter %g, MASTER %g, Glide %s, Decay %s, Octave %s\n",
                mode_names[voice.mode], voice.filter, voice.master, voice.glide ? "on" : "off",
                voice.decay ? "on" : "off", voice.octave ? "up" : "normal");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
