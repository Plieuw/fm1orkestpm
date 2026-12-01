/* SPDX-License-Identifier: GPL-3.0-or-later */
/* How each instrument is played beyond its model: vibrato, tremolo, the
 * glide between connected notes and the noise of the attack. The methods
 * are taken from the Himalia strings engine (Plieuw/himalias, strings v1.78,
 * IOCore/HimaliaSketch/strings_engine.h), where they were checked against
 * measurements; here they are given numbers for every instrument of the
 * orchestra, from the measurements cited in orch_gesture.c. */
#ifndef ORCH_GESTURE_H
#define ORCH_GESTURE_H

#include <stdint.h>

enum { TREM_NONE = 0, TREM_BOW, TREM_ROLL, TREM_FLUTTER, TREM_TRILLO };
enum { GLIDE_NONE = 0, GLIDE_STRING, GLIDE_KEYS, GLIDE_VALVE, GLIDE_SLIDE, GLIDE_VOICE };
enum { BAND_BOW = 0, BAND_AIR, BAND_REED, BAND_LIP, BAND_BRIGHT, BAND_MID, BAND_COUNT };

struct orch_gesture {
    uint32_t vib_inc;     /* vibrato rate: turns a sample, Q32 */
    uint8_t vib_cents;    /* pitch vibrato, +- cents (half the extent) */
    uint8_t vib_am;       /* amplitude vibrato, +- percent */
    uint8_t trem;         /* TREM_*: what the tremolo articulation does */
    uint32_t trem_inc;    /* strokes (or flutter cycles) a sample, Q32 */
    uint8_t glide;        /* GLIDE_*: how a connected note travels */
    uint8_t glide_w;      /* x100: a longer reach travels longer */
    uint16_t tran_q15;    /* attack noise, peak, of the reference level */
    uint16_t tran_decay;  /* its decay a sample, Q16 */
    uint8_t band;         /* BAND_*: the band it is heard in */
    uint8_t scoop;        /* cents the attack starts flat (lip settling) */
};

/* one row per instrument, in enum orch_instrument order */
const struct orch_gesture *orch_gesture(unsigned instrument);

/* the band-pass of the heard attack noise: two one-pole low-passes, Q15 */
void orch_gesture_band(unsigned band, int32_t *hi_q15, int32_t *lo_q15);

/* How long a connected note takes to arrive, in samples, as the 10-90 %
 * time of an S-curve divided by 0.61 (Himalia v1.60/v1.75): the interval
 * law t ~ (interval/12)^0.6, the instrument's way of moving, a section
 * hiding its shifts (x0.75, each player +-15 %), never more than a third of
 * the time between notes (ioi, samples; 0 = unknown). */
uint32_t orch_gesture_glide(unsigned instrument, unsigned portamento,
                            unsigned interval, unsigned section,
                            unsigned player_jitter_q8, uint32_t ioi);

/* The attack noise per articulation, x256 (Himalia STR_ARTIC_SCRATCH). */
unsigned orch_gesture_artic_q8(unsigned articulation);

#endif
