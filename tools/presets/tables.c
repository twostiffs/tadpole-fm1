/* SPDX-License-Identifier: GPL-3.0-only */
/* What the preset page needs to know of the built-in presets (make_page.py runs this on the PC): this version's, as
 * bytes, with their names. A line: which, 56 bytes in hex, the name. And last the words of the settings, as JSON: "words 0 {..}" */
#include <stdio.h>
#include <string.h>
#define PLAT_HOST 1
#include "app.h"
#include "fastmath.h"
#include "dsp/toy.h"
#include "dsp/scales.h"
#include "settings.c"
#include "upgrade.c"
#include "names.c"
static void all(const char *which, const preset_t *p, const char *const *name, uint32_t n)
{
    uint32_t k, i;
    for (k = 0; k < n; k++) {
        printf("%s ", which);
        for (i = 0; i < sizeof *p; i++) printf("%02x", ((const uint8_t *)&p[k])[i]);
        printf(" %s\n", name[k]);
    }
}
#define LIST(key, n, ...) do { printf("%s\"%s\":[", first ? "" : ",", key); first = 0; for (k = 0; k < (int32_t)(n); k++) { printf(k ? "," : ""); __VA_ARGS__; } printf("]"); } while (0)
static void words(void)
{
    int32_t k, first = 1;
    printf("words 0 {");
    LIST("knobs", S_N, printf("[\"%s\",\"%s\"]", VSET[k].n[0], VSET[k].n[1]));               /* each instrument's two */
    LIST("fxKnobs", FX_N, printf("[\"%s\",\"%s\"]", FSET[k].n[0], FSET[k].n[1]));
    LIST("fxStarts", FX_N, printf("[%d,%d]", FSET[k].v[0], FSET[k].v[1]));
    LIST("notes", NDIV, printf("[\"%s%s%s\",%d,%d]", DIV[k].n, strcmp(DIV[k].kind, "NOTE") ? " " : "", strcmp(DIV[k].kind, "NOTE") ? DIV[k].kind : "", DIV[k].most, DIV[k].at));     /* a time of the tempo: up to there; as it is set */
    LIST("turnNames", NTURN, printf("\"%s%s%s\"", TURN[k].n, *TURN[k].kind && strcmp(TURN[k].kind, "NOTE") ? " " : "", strcmp(TURN[k].kind, "NOTE") ? TURN[k].kind : ""));
    LIST("waveNames", W_N, printf("\"%s\"", WAVE_N[k]));
    LIST("stepNames", NSTEP, printf("\"%s\"", STEP[k].n));
    LIST("arpRates", NARPS, printf("\"%s\"", ARPS[k].n));
    LIST("arpNames", ARP_N, printf("\"%s\"", ARP_NAME[k]));
    LIST("chordNames", CHORD_N, printf("\"%s\"", CHORD_TXT[k]));
    LIST("scaleNames", NSCALE, printf("\"%s\"", SCALE[k].name));
    {   /* the filter's envelope at rest, as a loop keeps it (heard_t's last) */
        float f[4];
        fen_first(&set.more); filter_env(&set.more, &f[0], &f[1], &f[2], &f[3]);
        LIST("fenRest", 16, printf("%d", ((const uint8_t *)f)[k]));
    }
    printf("}\n");
}
int main(void)
{
    all("now", FIRST, FIRST_NAME, NPRE);
    words();
    return 0;
}
