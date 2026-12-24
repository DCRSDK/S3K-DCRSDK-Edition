/*
 * padmap.c - controller layouts from the community controller database (padmap.h).
 * Independent of the platform and of the game: part of the shared controller folder
 * (host/pads/README.md).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "padmap.h"

#define GUID_DIGITS 32
#define HALF_AXIS 16384             /* an axis past this is a button pressed */

enum { SRC_NONE, SRC_BUTTON, SRC_AXIS, SRC_HAT };

/* the built-in database (padmap_db.c): lines "guid,name,mappings,platform:X," */
extern const char *const padmap_db[];

/* Sega pads whose C the database names its right shoulder, where it names every other
   Sega pad's C its right trigger (the name a Sega game reads as C).  These lines
   are the database's own with the two swapped, so C is C on them too; they are searched
   before it (a gamecontrollerdb.txt of the player's before both). */
static const char *const sega_c_fixes[] = {
    "030000008f0e00001030000000000000,Mayflash USB Adapter for original Sega Saturn controller,"
    "a:b0,b:b1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,dpup:h0.1,leftshoulder:b6,lefttrigger:b5,"
    "rightshoulder:b7,righttrigger:b2,start:b9,x:b3,y:b4,platform:Windows,",
    "03000000790000002418000000000000,Mega Drive Controller,a:b0,b:b1,dpdown:h0.4,dpleft:h0.8,"
    "dpright:h0.2,dpup:h0.1,leftshoulder:b6,righttrigger:b2,start:b9,x:b3,y:b4,platform:Windows,",
    "03000000bd12000013d0000000000000,Retrolink Sega Saturn Classic Controller,a:b0,b:b1,"
    "dpdown:+a1,dpleft:-a0,dpright:+a0,dpup:-a1,leftshoulder:b5,lefttrigger:b6,rightshoulder:b7,"
    "righttrigger:b2,start:b8,x:b3,y:b4,platform:Windows,",
    NULL,
};

/* Pads whose USB IDs another pad shares, told apart by the name they give: each line is used
   only for that name (as in Drill Dozer's port).  The Retro-Bit Saturn pad in D-Input mode (B
   held while plugging in) gives a generic pad's 0079:0122, whose line puts its A on X.  Its
   buttons, by the owner's pad check (16 December 2026): A b0, B b1, X b2, Y b3, L b4, R b5,
   Z b6, C b7, Select b8, Start b9; so C is the right trigger, as on the other Saturn pads. */
static const char *const named_lines[] = {
    "03000000790000002201000000000000,Retro Bit Bluetooth Controller,a:b0,b:b1,x:b2,y:b3,"
    "leftshoulder:b4,rightshoulder:b5,lefttrigger:b6,righttrigger:b7,back:b8,start:b9,dpdown:h0.4,"
    "dpleft:h0.8,dpright:h0.2,dpup:h0.1,leftx:a0,lefty:a1,",
    NULL
};

static const char *const elem_names[PE_COUNT] = {
    "a", "b", "x", "y", "back", "guide", "start", "leftstick", "rightstick",
    "leftshoulder", "rightshoulder", "dpup", "dpdown", "dpleft", "dpright",
    "leftx", "lefty", "rightx", "righty", "lefttrigger", "righttrigger",
};

typedef struct {
    char guid[GUID_DIGITS + 1];     /* lower case */
    const char *line;
} entry_t;

static entry_t *entries;
static int nentries;
static int cap;
static char platform_tag[48];

/* "platform:" followed by something other than this platform */
static int other_platform(const char *line)
{
    const char *p = strstr(line, "platform:");
    if (!p)
        return 0;
    size_t n = strlen(platform_tag);
    if (strncmp(p, platform_tag, n) != 0)
        return 1;
    return p[n] != ',' && p[n] != 0 && p[n] != '\r' && p[n] != '\n';
}

static void add_line(const char *line)
{
    if (strlen(line) < GUID_DIGITS + 2 || line[GUID_DIGITS] != ',')
        return;
    if (other_platform(line))
        return;
    if (nentries == cap) {
        cap = cap ? cap * 2 : 1024;
        entries = realloc(entries, (size_t)cap * sizeof *entries);
        if (!entries) {
            nentries = 0;
            cap = 0;
            return;
        }
    }
    entry_t *e = &entries[nentries++];
    for (int i = 0; i < GUID_DIGITS; i++)
        e->guid[i] = (char)tolower((unsigned char)line[i]);
    e->guid[GUID_DIGITS] = 0;
    e->line = line;
}

/* a gamecontrollerdb.txt: its lines added; the text stays, as the entries point into it */
static void add_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *text = size >= 0 ? malloc((size_t)size + 1) : NULL;
    if (!text || fread(text, 1, (size_t)size, f) != (size_t)size) {
        free(text);
        fclose(f);
        return;
    }
    fclose(f);
    text[size] = 0;
    char *line = text;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl)
            *nl = 0;
        if (line[0] != '#')
            add_line(line);
        line = nl ? nl + 1 : NULL;
    }
}

void padmap_init(const char *platform, const char *user_db_path)
{
    snprintf(platform_tag, sizeof platform_tag, "platform:%s", platform);
    nentries = 0;
    if (user_db_path)               /* the player's own is searched first */
        add_file(user_db_path);
    for (int i = 0; sega_c_fixes[i]; i++)
        add_line(sega_c_fixes[i]);
    for (int i = 0; padmap_db[i]; i++)
        add_line(padmap_db[i]);
}

void padmap_guid(char out[33], uint16_t bus, uint16_t vendor, uint16_t product, uint16_t version)
{
    uint8_t g[16] = {0};
    const uint16_t fields[4] = {bus, vendor, product, version};
    for (int i = 0; i < 4; i++) {   /* each little-endian, 4 bytes apart */
        g[i * 4] = (uint8_t)fields[i];
        g[i * 4 + 1] = (uint8_t)(fields[i] >> 8);
    }
    for (int i = 0; i < 16; i++)
        sprintf(out + i * 2, "%02x", g[i]);
}

static const char *find(const char *guid)
{
    for (int i = 0; i < nentries; i++) {
        if (!memcmp(entries[i].guid, guid, GUID_DIGITS))
            return entries[i].line;
    }
    return NULL;
}

/* a mapping's source: "b3", "a1", "+a2", "a0~", "h0.4" */
static void parse_src(const char *v, pad_src_t *s)
{
    memset(s, 0, sizeof *s);
    if (*v == '+') {
        s->half = 1;
        v++;
    } else if (*v == '-') {
        s->half = -1;
        v++;
    }
    s->index = (uint8_t)atoi(v + 1);
    if (*v == 'b') {
        s->kind = SRC_BUTTON;
    } else if (*v == 'a') {
        s->kind = SRC_AXIS;
        s->invert = strchr(v, '~') != NULL;
    } else if (*v == 'h') {
        const char *dot = strchr(v, '.');
        s->kind = SRC_HAT;
        s->hatmask = dot ? (uint8_t)atoi(dot + 1) : 0;
    } else {
        s->index = 0;
    }
}

/* a mapping "element:source", the element perhaps "+" or "-" for an axis's half */
static void parse_item(char *item, pad_layout_t *l)
{
    char *colon = strchr(item, ':');
    if (!colon)
        return;
    *colon = 0;
    const char *key = item;
    int half = 0;
    if (*key == '+') {
        half = 1;
        key++;
    } else if (*key == '-') {
        half = -1;
        key++;
    }
    for (int e = 0; e < PE_COUNT; e++) {
        if (strcmp(key, elem_names[e]))
            continue;
        pad_src_t *s = &l->src[e];
        parse_src(colon + 1, s);
        if (half && s->kind == SRC_AXIS && !s->half)
            s->half = (int8_t)half;
    }
}

static void parse_line(const char *line, pad_layout_t *l)
{
    memset(l, 0, sizeof *l);
    const char *p = line + GUID_DIGITS + 1;
    const char *comma = strchr(p, ',');
    size_t n = comma ? (size_t)(comma - p) : strlen(p);
    if (n >= sizeof l->name)
        n = sizeof l->name - 1;
    memcpy(l->name, p, n);
    p = comma ? comma + 1 : p + n;
    while (*p) {
        const char *end = strchr(p, ',');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char item[64];
        if (len < sizeof item) {
            memcpy(item, p, len);
            item[len] = 0;
            parse_item(item, l);
        }
        if (!end)
            break;
        p = end + 1;
    }
}

static const char *find_named(const char *guid, const char *name)
{
    size_t length = name ? strlen(name) : 0;
    for (int i = 0; name && named_lines[i]; i++)
        if (!memcmp(named_lines[i], guid, GUID_DIGITS) && !strncmp(named_lines[i] + GUID_DIGITS + 1, name, length) &&
            named_lines[i][GUID_DIGITS + 1 + length] == ',')
            return named_lines[i];
    return NULL;
}

void padmap_lookup(const char *guid, const char *name, pad_layout_t *l)
{
    static const char *const generic =  /* an unknown controller: the commonest layout */
        "00000000000000000000000000000000,,a:b0,b:b1,righttrigger:b2,x:b3,y:b4,"
        "leftshoulder:b5,rightshoulder:b6,back:b8,start:b9,dpup:h0.1,dpdown:h0.4,dpleft:h0.8,dpright:h0.2,"
        "leftx:a0,lefty:a1,";
    char g[GUID_DIGITS + 1];
    memcpy(g, guid, sizeof g);
    for (int i = 0; i < GUID_DIGITS; i++)
        g[i] = (char)tolower((unsigned char)g[i]);
    const char *line = find_named(g, name);
    if (!line)
        line = find(g);
    if (!line) {                    /* without the name's CRC */
        memcpy(g + 4, "0000", 4);
        line = find(g);
    }
    if (!line) {                    /* and without the version */
        memcpy(g + 24, "0000", 4);
        line = find(g);
    }
    if (line) {
        parse_line(line, l);
        l->found = 1;
        return;
    }
    parse_line(generic, l);
    snprintf(l->name, sizeof l->name, "%s", name ? name : "controller");
    l->found = 0;
}

/* an axis as the element reads it */
static int axis_value(const pad_src_t *s, int v, int stick, int trigger)
{
    if (s->invert)
        v = -v - 1;
    if (s->half > 0)
        v = v < 0 ? 0 : v;
    else if (s->half < 0)
        v = v > 0 ? 0 : -v;
    else if (trigger)               /* a whole axis read as a trigger */
        v = (v + 32768) / 2;
    if (!stick && !trigger)
        return v > HALF_AXIS || v < -HALF_AXIS;
    if (v > 32767)
        return 32767;
    return v;
}

int padmap_value(const pad_layout_t *l, const pad_raw_t *raw, int e)
{
    const pad_src_t *s = &l->src[e];
    int trigger = e == PE_LEFTTRIGGER || e == PE_RIGHTTRIGGER;
    int stick = e >= PE_LEFTX && e <= PE_RIGHTY;
    int full = stick || trigger ? 32767 : 1;    /* a button read as a stick or trigger */
    switch (s->kind) {
    case SRC_BUTTON:
        if (s->index >= raw->nbuttons || !raw->buttons[s->index])
            return 0;
        return full;
    case SRC_AXIS:
        if (s->index >= raw->naxes)
            return 0;
        return axis_value(s, raw->axes[s->index], stick, trigger);
    case SRC_HAT:
        if (s->index >= raw->nhats || !(raw->hats[s->index] & s->hatmask))
            return 0;
        return full;
    default:
        return 0;
    }
}

int padmap_pressed(const pad_layout_t *l, const pad_raw_t *raw, int element)
{
    int v = padmap_value(l, raw, element);
    if (element >= PE_LEFTX)        /* a stick or a trigger */
        return v > PAD_STICK_PRESSED;
    return v != 0;
}

const char *padmap_element_label(int element)
{
    static const char *const labels[PE_COUNT] = {
        [PE_A] = "A",
        [PE_B] = "B",
        [PE_X] = "X",
        [PE_Y] = "Y",
        [PE_BACK] = "BACK",
        [PE_GUIDE] = "GUIDE",
        [PE_START] = "START",
        [PE_LEFTSTICK] = "L3",
        [PE_RIGHTSTICK] = "R3",
        [PE_LEFTSHOULDER] = "LB",
        [PE_RIGHTSHOULDER] = "RB",
        [PE_LEFTTRIGGER] = "LT",
        [PE_RIGHTTRIGGER] = "RT",
    };
    if (element < 0 || element >= PE_COUNT)
        return NULL;
    return labels[element];
}
