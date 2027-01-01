/* SPDX-License-Identifier: GPL-3.0-only */
/* PIANO: three FM pairs (1:1, 2:1, 7:1), their settings at eight pitches, fitted to measurements of the Salamander
 * Grand Piano by Alexander Holm (CC BY 3.0, https://creativecommons.org/licenses/by/3.0/); no recording is in it. ln of: three
 * strengths, three indexes (turns), what HAMMER adds to the indexes and to the third strength; the first fall and the second (s), how much is the
 * second; the 2nd and 3rd pair's falls against the first; the index's fall (s), and what is left of it; the strings' stretch */
#define PN 8
static const float PIANO[PN][15] = {
    {-0.008f, -1.939f, -0.912f, -1.032f, -0.585f, -0.155f, 0.084f, 0.121f, 0.045f, 2.427f, 0.140f, 0.307f, -0.340f, 1.499f, 0.717f},   /* 33 */
    {0.068f, -0.842f, -1.447f, -1.781f, -0.381f, 0.084f, 0.088f, 0.332f, -0.523f, 2.491f, 0.202f, 0.264f, 0.107f, 1.442f, 0.762f},   /* 42 */
    {0.041f, -1.543f, -1.943f, -1.186f, -0.688f, -0.032f, 0.014f, 0.537f, -1.034f, 2.500f, 0.211f, 0.223f, -0.114f, 1.500f, 0.881f},   /* 51 */
    {0.144f, -1.112f, -3.066f, -1.659f, -0.375f, -0.121f, 0.026f, 0.800f, -1.099f, 2.500f, 0.127f, 0.135f, -0.025f, 1.500f, 0.881f},   /* 60 */
    {0.205f, -1.504f, -2.679f, -2.192f, -1.034f, -1.512f, 0.063f, 0.661f, -1.329f, 2.482f, 0.038f, 0.241f, -0.253f, 1.500f, 0.881f},   /* 69 */
    {0.080f, -2.960f, -4.743f, -3.592f, -1.329f, -1.187f, 0.100f, 0.659f, -1.320f, 2.411f, 0.018f, 0.177f, -0.287f, 1.500f, 0.881f},   /* 78 */
    {-0.078f, -3.425f, -5.277f, -3.583f, -1.696f, -0.736f, 0.188f, 0.659f, -1.464f, 2.407f, 0.023f, 0.162f, -0.304f, 1.500f, 0.881f},   /* 87 */
    {0.012f, -4.558f, -5.569f, -5.251f, -1.936f, -0.731f, 0.184f, 0.658f, -1.705f, 2.303f, 0.018f, 0.112f, -0.315f, 1.496f, 0.880f},   /* 96 */
};
static const float PSTRETCH[PN] = {0.00009f, 0.00008f, 0.00013f, 0.00029f, 0.00065f, 0.00134f, 0.00318f, 0.00579f};
