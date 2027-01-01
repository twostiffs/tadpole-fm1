/* SPDX-License-Identifier: GPL-3.0-only */
/* The scales, in semitones above the root; some fall between a piano's keys. Named for one sound from a place, simply: none
 * is a whole tradition. New ones at the end: presets keep the numbers. */
#pragma once
typedef struct { const char *name; int32_t n; float at[12]; } scale_t;
static const scale_t SCALE[] = {
    {"ALL NOTES", 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
    {"MAJOR", 7, {0, 2, 4, 5, 7, 9, 11}},
    {"MINOR", 7, {0, 2, 3, 5, 7, 8, 10}},
    {"SWEDEN", 7, {0, 2, 3, 5, 7, 9, 10}},                   /* dorian */
    {"IRELAND", 7, {0, 2, 4, 5, 7, 9, 10}},                  /* mixolydian */
    {"SPAIN", 7, {0, 1, 4, 5, 7, 8, 10}},                    /* phrygian dominant */
    {"HUNGARY", 7, {0, 2, 3, 6, 7, 8, 11}},                  /* Hungarian minor */
    {"UKRAINE", 7, {0, 2, 3, 6, 7, 9, 10}},                  /* Ukrainian dorian */
    {"EGYPT", 7, {0, 2, 3.5f, 5, 7, 9, 10.5f}},              /* maqam rast: quarter tones */
    {"IRAN", 7, {0, 1, 4, 5, 6, 8, 11}},                     /* the "Persian" scale */
    {"INDIA", 7, {0, 1, 4, 5, 7, 8, 11}},                    /* bhairav */
    {"ETHIOPIA", 5, {0, 1, 5, 6, 9}},                        /* anchihoye */
    {"GUINEA", 7, {0, 1.7143f, 3.4286f, 5.1429f, 6.8571f, 8.5714f, 10.2857f}},                       /* a balafon's: seven alike */
    {"CHINA", 5, {0, 2, 4, 7, 9}},                           /* gong */
    {"JAPAN", 5, {0, 2, 3, 7, 8}},                           /* hirajoshi */
    {"OKINAWA", 5, {0, 4, 5, 7, 11}},                        /* ryukyu */
    {"JAVA", 5, {0, 2.4f, 4.8f, 7.2f, 9.6f}},                /* slendro: five nearly alike */
    {"ANDES", 5, {0, 3, 5, 7, 10}},                          /* minor pentatonic */
    {"MISSISSIPPI", 6, {0, 3, 5, 6, 7, 10}},                 /* blues */
};
#define NSCALE ((int32_t)(sizeof SCALE / sizeof SCALE[0]))
