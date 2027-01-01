/* SPDX-License-Identifier: GPL-3.0-only */
/* The presets' names: up to 14 characters each, given on the preset page (tools/presets) and shown on the main screen. They are a record
 * of their own, for the settings' has no room left. Each has the mark of its preset beside it, so that a name finds its preset
 * again should the power go between the two records' saves. */
#define NAME_LEN 14
#define NAMES_MAGIC 0x54414E31u          /* "TAN1" */
typedef struct { uint32_t magic, mark[NMAX]; char name[NMAX][NAME_LEN]; } names_t;                       /* a name ends at a 0, or is NAME_LEN long; none: "" */
_Static_assert(sizeof(names_t) <= PLAT_STORE_MAX, "a record");
static names_t names;
static uint8_t names_new;                /* they are not kept as they are now */
static const char *const FIRST_NAME[NPRE] = {
    "KITCHEN RADIO", "WET CARPET", "BEAR UPSTAIRS", "SOCK ORCHESTRA", "HOLIDAY TAPE 3", "TOYS ARE LOST",
    "PLUMBER DREAMS", "LOST AMBULANCE", "WHALE DENTIST", "CLOUD PARKING", "SNOW ELEVATOR", "OWL RECEPTION",
    "NIGHT BUS RAVE", "ANGRY MODEM", "ESCALATOR RIOT", "PIGEON AIRPORT", "TABULA RASA"};
/* what a name may be made of: what the font has, but no small letters (the page makes them capitals) */
static int name_char(char c) { return c >= ' ' && c <= '_'; }
static void name_set(int32_t k, const char *s)
{
    int32_t i = 0;
    memset(names.name[k], 0, NAME_LEN);
    for (; i < NAME_LEN && name_char(s[i]); i++) names.name[k][i] = s[i];
}
static const char *name_of(int32_t k)    /* as a string; "" if it has none */
{
    static char t[NAME_LEN + 1];
    memcpy(t, names.name[k], NAME_LEN);
    return t;
}
static uint32_t preset_mark(const preset_t *p) { uint32_t h = 2166136261u, i; for (i = 0; i < sizeof *p; i++) h = (h ^ ((const uint8_t *)p)[i]) * 16777619u; return h; }
static int32_t is_first(const preset_t *p)                   /* which of those it comes with it is, or -1 */
{
    int32_t k;
    for (k = 0; k < NPRE; k++) if (!memcmp(p, &FIRST[k], sizeof *p)) return k;
    return -1;
}
/* none kept (a new FM-1, an earlier version's presets): those it came with have theirs, yours none yet */
static void names_first(void)
{
    int32_t i;
    memset(&names, 0, sizeof names);
    names.magic = NAMES_MAGIC;
    for (i = 0; i < set.npre; i++) { const int32_t k = is_first(&set.pre[i]); if (k >= 0) name_set(i, FIRST_NAME[k]); }
    names_new = 1;
}
static int names_load(void)               /* 1: there were some kept */
{
    static names_t was PLAT_SPARE;
    uint8_t used[NMAX] = {0}, has[NMAX] = {0};
    int32_t i, j, pass;
    if (plat_store_load(OBJ_NAMES, &was, sizeof was) != (int)sizeof was || was.magic != NAMES_MAGIC) { names_first(); return 0; }
    memset(&names, 0, sizeof names);
    names.magic = NAMES_MAGIC;
    names_new = 0;
    for (i = 0; i < set.npre; i++) names.mark[i] = preset_mark(&set.pre[i]);
    for (pass = 0; pass < 3; pass++) for (i = 0; i < set.npre; i++) {            /* the one where it stands, if it is its; else wherever its is; else (it changed, and its name was not kept with it) the one where it stands */
        if (has[i]) continue;
        for (j = 0; j < NMAX; j++) if (!used[j] && (pass == 1 || j == i) && (pass == 2 || was.mark[j] == names.mark[i])) break;
        if (j == NMAX) continue;
        used[j] = has[i] = 1;
        name_set(i, was.name[j]);
        if (pass) names_new = 1;
    }
    return 1;
}
static int same_name(int32_t k, const char *s)
{
    const char *t = name_of(k);
    while (*t && *t == *s) t++, s++;
    return *t == *s;
}
/* The built-in presets stand first, always this version's: this puts them there, yours after them. With more than 47 of yours there is not room
 * for all 17: then the last ones are not there (set.fewer), and come back one by one as you delete some. How many came back: yours moved up so far */
static int32_t settle(void)
{
    const int fresh = !differs();        /* nothing unsaved in what plays */
    const int32_t was = locked(), own = set.npre - was, n = own > NMAX - NPRE ? NMAX - own : NPRE, up = n - was;
    int32_t i, put = 0;
    if (up > 0) {
        for (i = set.npre - 1; i >= was; i--) { set.pre[i + up] = set.pre[i]; memcpy(names.name[i + up], names.name[i], NAME_LEN); }
        set.npre += up;
        if (set.preset >= was) set.preset += up;
        set.fewer = (uint8_t)(NPRE - n);
    }
    for (i = 0; i < n; i++) if (memcmp(&set.pre[i], &FIRST[i], sizeof FIRST[i]) || !same_name(i, FIRST_NAME[i])) {
        set.pre[i] = FIRST[i];
        name_set(i, FIRST_NAME[i]);
        put |= i == set.preset;
        names_new = set_new = 1;
    }
    if (put && fresh) preset_put(&set.pre[set.preset]);
    return up > 0 ? up : 0;
}
/* both records: the settings first (names_load). 0: kept */
static int store_all(void)
{
    int32_t i;
    if (plat_store_save(OBJ_SETTINGS, &set, sizeof set)) return -1;
    dirty_at = 0;
    set_new = 0;
    if (!names_new) return 0;
    for (i = 0; i < NMAX; i++) names.mark[i] = i < set.npre ? preset_mark(&set.pre[i]) : 0;
    if (plat_store_save(OBJ_NAMES, &names, sizeof names)) return -1;
    names_new = 0;
    return 0;
}
