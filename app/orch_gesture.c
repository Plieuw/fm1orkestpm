/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "orch_gesture.h"
#include "orch_part.h"
#include "orch_adaptive.h"

/* The numbers, and where they come from.
 *
 * Vibrato (rate, +- cents, amplitude part):
 *  - strings: 5.5-8 Hz, typically 6-7 Hz; violin soloists 6.63 Hz mean
 *    (Geringer et al.); extent 0.2-0.35 semitone (Seashore 1938; Sundberg),
 *    lower instruments a little slower: Himalia's measured family values
 *    6.6 / 6.3 / 6.0 / 5.6 Hz, +-12..16 cents here (extent 24-32 cents).
 *  - flute: about 5 Hz, mostly amplitude (a 10 % variation in blowing
 *    pressure, the fundamental hardly moving: Fletcher 1975, JASA 57).
 *  - oboe, bassoon: throat vibrato, 5-5.5 Hz, a smaller pitch part.
 *  - clarinet, horn: classical orchestral playing is straight: none.
 *  - trumpet, trombone, tuba: used sparingly, 5-5.5 Hz, a few cents.
 *  - voices: 5.5-8 Hz, extent 0.6-2 semitones solo (Seashore: 100 cents,
 *    6.5 Hz); intensity modulated 23-38 % (Prame 1994); singers narrow
 *    their vibrato to blend in a choir (Mann 2014; Daffern), so +-22..28
 *    cents and 12 % here.
 *  - vibraphone: no pitch vibrato; its motor's amplitude tremolo, 5.5 Hz.
 *  General: delayed start, rate warming up, cycle-to-cycle variation, a
 *  centre a few cents flat and the first move upward (Horii), faster and
 *  wider higher up (cello/bass studies), resting during a shift (Himalia).
 *
 * Tremolo (the TREMOLO articulation):
 *  - bowed strings: unmeasured tremolo, played as fast as it goes, written
 *    as 32nds: 11-17 strokes a second (Himalia v1.61), each bow change a
 *    scratch.
 *  - mallets, timpani, harp, harpsichord: a single-stroke roll; slower on
 *    low drums and on long-ringing bars (marimba), fast on xylophone and
 *    glockenspiel: 8-16 strokes a second (about 13 pairs in 3 beats at
 *    108 BPM is 16 a second).
 *  - winds and brass: flutter-tonguing, an alveolar trill, 20-26 Hz.
 *  - choir: the trillo, a pulsed tone, 6.5-7 Hz.
 *
 * Glide: the interval law of Himalia v1.75: time ~ interval^0.6 (semitone
 * ~50 ms, fourth ~100 ms, octave ~215 ms for a portamento), a finger
 * dropping inside the hand ~12 ms, a shift ~95 ms x (interval/12)^0.6,
 * longer for a longer reach (violin 1, viola 1.08, cello 1.2, bass 1.35).
 * Keys change in ~10 ms, valves in ~18 ms; a trombone slur is a soft
 * tongue (~30 ms) and its portamento a real slide; singers join notes with
 * a short portamento.
 *
 * Attack noise: attack transients last 14-85 ms and grow in the order
 * double reeds, clarinet, brass, strings, flute (Luce & Clark 1965, JAES);
 * trumpet onsets ~15 ms, flute and violin 100-200 ms (Rasch/Plomp); the
 * bow's scratch ~12 ms (Himalia); a mallet's contact a few ms. Its level is
 * of the reference level of a note (velocity 100); its band: rosin 1.5-6
 * kHz, breath 2-8 kHz, reed 1-4 kHz, lip 0.5-3 kHz, metal/wood 2.5-10 kHz,
 * felt 0.8-5 kHz. Brass attacks start a little flat and settle (the lips
 * find the note). */
static const struct orch_gesture GESTURE[ORCH_INST_COUNT] = {
    /* violin         */ { 642784U, 16U, 0U, TREM_BOW, 1363482U, GLIDE_STRING, 100U, 1036U, 65412U, BAND_BOW, 0U },
    /* viola          */ { 613567U, 16U, 0U, TREM_BOW, 1363482U, GLIDE_STRING, 108U, 1036U, 65412U, BAND_BOW, 0U },
    /* cello          */ { 584349U, 15U, 0U, TREM_BOW, 1266090U, GLIDE_STRING, 120U, 1036U, 65422U, BAND_BOW, 0U },
    /* double_bass    */ { 545393U, 12U, 0U, TREM_BOW, 1168699U, GLIDE_STRING, 135U, 1304U, 65430U, BAND_BOW, 0U },
    /* harp           */ { 0U, 0U, 0U, TREM_ROLL, 973915U, GLIDE_NONE, 100U, 6538U, 65164U, BAND_BRIGHT, 0U },
    /* flute          */ { 486958U, 6U, 10U, TREM_FLUTTER, 2434789U, GLIDE_KEYS, 100U, 2603U, 65506U, BAND_AIR, 0U },
    /* piccolo        */ { 506436U, 6U, 10U, TREM_FLUTTER, 2532180U, GLIDE_KEYS, 100U, 2603U, 65499U, BAND_AIR, 0U },
    /* clarinet       */ { 0U, 0U, 0U, TREM_FLUTTER, 2142614U, GLIDE_KEYS, 100U, 1642U, 65462U, BAND_REED, 0U },
    /* oboe           */ { 506436U, 10U, 6U, TREM_FLUTTER, 2337397U, GLIDE_KEYS, 100U, 1642U, 65430U, BAND_REED, 0U },
    /* bassoon        */ { 486958U, 10U, 5U, TREM_FLUTTER, 2142614U, GLIDE_KEYS, 100U, 1642U, 65443U, BAND_REED, 0U },
    /* trumpet        */ { 535654U, 8U, 4U, TREM_FLUTTER, 2337397U, GLIDE_VALVE, 100U, 2067U, 65486U, BAND_LIP, 20U },
    /* french_horn    */ { 0U, 0U, 0U, TREM_FLUTTER, 2142614U, GLIDE_VALVE, 110U, 1642U, 65494U, BAND_LIP, 15U },
    /* trombone       */ { 506436U, 6U, 3U, TREM_FLUTTER, 2142614U, GLIDE_SLIDE, 130U, 2067U, 65486U, BAND_LIP, 20U },
    /* tuba           */ { 467479U, 5U, 3U, TREM_FLUTTER, 1947831U, GLIDE_VALVE, 120U, 1642U, 65499U, BAND_LIP, 15U },
    /* marimba        */ { 0U, 0U, 0U, TREM_ROLL, 1071307U, GLIDE_NONE, 100U, 8231U, 65041U, BAND_MID, 0U },
    /* xylophone      */ { 0U, 0U, 0U, TREM_ROLL, 1558265U, GLIDE_NONE, 100U, 13045U, 64793U, BAND_BRIGHT, 0U },
    /* timpani        */ { 0U, 0U, 0U, TREM_ROLL, 1266090U, GLIDE_NONE, 100U, 10362U, 65164U, BAND_MID, 0U },
    /* choir          */ { 564871U, 25U, 12U, TREM_TRILLO, 681741U, GLIDE_VOICE, 100U, 2603U, 65494U, BAND_AIR, 0U },
    /* english_horn   */ { 486958U, 10U, 6U, TREM_FLUTTER, 2240006U, GLIDE_KEYS, 100U, 1642U, 65443U, BAND_REED, 0U },
    /* bass_clarinet  */ { 0U, 0U, 0U, TREM_FLUTTER, 1947831U, GLIDE_KEYS, 100U, 1642U, 65474U, BAND_REED, 0U },
    /* contrabassoon  */ { 448001U, 8U, 4U, TREM_FLUTTER, 1947831U, GLIDE_KEYS, 100U, 1642U, 65462U, BAND_REED, 0U },
    /* alto_flute     */ { 467479U, 6U, 10U, TREM_FLUTTER, 2337397U, GLIDE_KEYS, 100U, 2603U, 65509U, BAND_AIR, 0U },
    /* bass_trombone  */ { 486958U, 5U, 3U, TREM_FLUTTER, 1947831U, GLIDE_SLIDE, 140U, 2067U, 65494U, BAND_LIP, 20U },
    /* glockenspiel   */ { 0U, 0U, 0U, TREM_ROLL, 1558265U, GLIDE_NONE, 100U, 10362U, 64793U, BAND_BRIGHT, 0U },
    /* vibraphone     */ { 535654U, 0U, 30U, TREM_ROLL, 1168699U, GLIDE_NONE, 100U, 8231U, 64793U, BAND_MID, 0U },
    /* tubular_bells  */ { 0U, 0U, 0U, TREM_ROLL, 779132U, GLIDE_NONE, 100U, 10362U, 65041U, BAND_BRIGHT, 0U },
    /* celesta        */ { 0U, 0U, 0U, TREM_ROLL, 1363482U, GLIDE_NONE, 100U, 6538U, 64793U, BAND_MID, 0U },
    /* harpsichord    */ { 0U, 0U, 0U, TREM_ROLL, 1168699U, GLIDE_NONE, 100U, 8231U, 65041U, BAND_BRIGHT, 0U },
    /* womens_choir   */ { 584349U, 28U, 12U, TREM_TRILLO, 681741U, GLIDE_VOICE, 100U, 2603U, 65494U, BAND_AIR, 0U },
    /* mens_choir     */ { 545393U, 22U, 12U, TREM_TRILLO, 633045U, GLIDE_VOICE, 100U, 2603U, 65494U, BAND_AIR, 0U },
};

const struct orch_gesture *orch_gesture(unsigned instrument)
{
    return &GESTURE[instrument < ORCH_INST_COUNT ? instrument : 0U];
}

void orch_gesture_band(unsigned band, int32_t *hi_q15, int32_t *lo_q15)
{
    /* 1 - exp(-2 pi f / 44100), Q15, for the band's top and bottom */
    static const int16_t HI[BAND_COUNT] = { 18830, 22286, 14235, 11397, 24885, 16696 };
    static const int16_t LO[BAND_COUNT] = { 6305, 8125, 4351, 2253, 9819, 3530 };
    const unsigned b = band < BAND_COUNT ? band : 0U;
    *hi_q15 = HI[b];
    *lo_q15 = LO[b];
}

uint32_t orch_gesture_glide(unsigned instrument, unsigned portamento,
                            unsigned interval, unsigned section,
                            unsigned player_jitter_q8, uint32_t ioi)
{
    /* (interval / 12)^0.6 x 1000, a semitone a step (Himalia's IVR) */
    static const uint16_t IVR[26] = {
        149, 225, 341, 435, 517, 591, 660, 724, 784, 841, 896, 949, 1000,
        1049, 1097, 1143, 1188, 1232, 1275, 1317, 1359, 1399, 1439, 1478, 1516, 1516
    };
    const struct orch_gesture *g = orch_gesture(instrument);
    const uint32_t ivr = IVR[interval < 25U ? interval : 25U];
    uint32_t us;                                       /* 10-90 % time, microseconds */
    switch (g->glide) {
    case GLIDE_STRING:
        if (portamento) {                               /* an audible slide */
            us = 216U * ivr;
            if (us < 30000U) us = 30000U;
            us = us * g->glide_w / 100U;
        } else if (interval < 5U) {
            us = 12000U;                                /* inside the hand: a finger drops */
        } else {
            us = 95U * ivr * g->glide_w / 100U;         /* a shift to another position */
        }
        break;
    case GLIDE_KEYS:  us = portamento ? 140U * ivr : 10000U; break;
    case GLIDE_VALVE: us = portamento ? 160U * ivr * g->glide_w / 100U : 18000U; break;
    case GLIDE_SLIDE: us = portamento ? 216U * ivr * g->glide_w / 100U : 30000U; break;
    case GLIDE_VOICE: {
        const uint32_t p = portamento ? 216U * ivr : 70U * ivr;
        const uint32_t floor_us = portamento ? 60000U : 25000U;
        us = p < floor_us ? floor_us : p;
        break;
    }
    case GLIDE_NONE:
    default: return 0U;
    }
    if (section) {
        /* a section hides its shifts, and no two players move alike */
        us = us * 3U / 4U;
        us = us * (217U + (player_jitter_q8 & 0x7FU) * 77U / 127U) / 256U;   /* x0.85..1.15 */
    }
    uint32_t samples = (us / 61U) * 441U / 100U;       /* / 0.61, us -> samples */
    if (ioi && samples > ioi / 3U) samples = ioi / 3U;
    if (samples < 264U) samples = 264U;                /* 6 ms */
    if (samples > 26460U) samples = 26460U;            /* 0.6 s */
    return samples;
}

unsigned orch_gesture_artic_q8(unsigned articulation)
{
    switch (articulation) {
    case ORCH_ART_PORTAMENTO: case ORCH_ART_LEGATO: return 90U;   /* 0.35 */
    case ORCH_ART_DETACHE: return 166U;                            /* 0.65 */
    case ORCH_ART_MARTELE: return 256U;                            /* 1.00 */
    case ORCH_ART_STACCATO: case ORCH_ART_PIZZICATO: return 205U;  /* 0.80 */
    case ORCH_ART_SPICCATO: return 230U;                           /* 0.90 */
    case ORCH_ART_FLAGEOLET: return 77U;                           /* 0.30 */
    case ORCH_ART_TASTO: return 64U;                               /* 0.25 */
    case ORCH_ART_PONTICELLO: return 192U;                         /* 0.75 */
    case ORCH_ART_COL_LEGNO: return 307U;                          /* 1.20 */
    case ORCH_ART_TREMOLO: return 192U;
    default: return 166U;
    }
}
