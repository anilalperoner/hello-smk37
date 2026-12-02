/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Anıl Öner */
/* hello-smk37: every control of the M-VAVE SMK-37 Pro, read through the board layer's plat_smk_* calls (plat.h)
 * and shown on the screen as it arrives, with a few of them doing something:
 *
 *   keys      37 keys (C3..C6) with velocity play one voice (the last key wins) and go out over USB MIDI
 *   K1        MASTER in dB: -60 .. 0 dB and off; fine steps on a slow turn, coarse on a fast one (no pot: an encoder)
 *   K2..K8    counters per KNOB BANK (A / B); in bank A, K2 is the WAVE (sine / triangle)
 *   faders    two FADER BANKs (A / B) with soft takeover; A1 is the voice's LEVEL
 *   pads      velocity, a colour each, brighter while held; SCALE + pad latches it; pads go out as MIDI notes 36..51
 *   wheels    pitch bend (+-2 semitones) and the mod wheel (vibrato)
 *   OCT- OCT+ the octave;  REC saves the settings;  every other button shows its name
 *
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c is in scope.
 * Copy it, rename it (app.h APP_NAME, fm1.toml) and replace what the controls do. */
#include "fastmath.h"

/* ------------------------------------------------------------------ settings --- */
#define SET_MAGIC 0x484C3031u            /* "HL01": the settings record; another magic loads defaults */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t wave;                        /* 0 sine, 1 triangle */
    int16_t master_x10;                  /* MASTER in tenths of a dB, -600 .. 0, MASTER_OFF: silent */
    uint8_t rsv[4];                      /* new fields go here, or after: append, never reorder */
} settings_t;
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: REC is lit */

#define MASTER_OFF (-999)
#define MASTER_MIN (-600)

static const char *const WAVE_NAME[] = {"SINE", "TRI"};
/* the 18 buttons, by plat.h's PLAT_SMK_* order */
static const char *const BTN_NAME[PLAT_SMK_NBTN] = {"KNOB", "FADER", "<", ">", "OCT-", "OCT+", "ARP", "REPT",
                                                    "SCALE", "CHORD", "GLOBE", "BT", "PATCH", "PARA", "FX", "SEQ",
                                                    "PLAY", "REC"};
/* a colour per pad (0xRRGGBB): the top row warm, the bottom row cool */
static const uint32_t PAD_RGB[16] = {0xFF2020u, 0xFF6000u, 0xFFA000u, 0xFFE000u, 0xA0FF00u, 0x20FF40u, 0x00FFA0u,
                                     0x00E0FFu, 0x0080FFu, 0x2040FFu, 0x6020FFu, 0xA000FFu, 0xFF00E0u, 0xFF0080u,
                                     0xFFFFFFu, 0x808080u};

/* ------------------------------------------------------------------ voice --- */
/* one voice, the last note wins; the main loop sets it, the audio interrupt plays it */
static volatile int32_t voice_note = -1;     /* MIDI note, -1 = released */
static volatile float voice_vel = 1.0f;      /* the note's velocity, 0..1 */
static volatile float voice_bend;            /* semitones */
static volatile float voice_vib;             /* vibrato depth, semitones */
static volatile float voice_level_set = 1.0f;   /* fader A1 */
static float voice_phase, voice_level, vib_phase;

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i;
    int32_t note = voice_note;
    float vib, inc, target, gain;
    vib_phase += 6.0f * (float)n / 44100.0f;     /* a 6 Hz vibrato, moved once a block */
    if (vib_phase >= 1.0f)
        vib_phase -= 1.0f;
    vib = voice_vib * fm_sinf(vib_phase * 6.2831853f);
    inc = note >= 0 ? 440.0f * fm_exp2f(((float)(note - 69) + voice_bend + vib) / 12.0f) / 44100.0f : 0.0f;
    target = note >= 0 ? 0.25f * voice_vel * voice_level_set : 0.0f;
    gain = (float)master_q12 / 4096.0f * 8300000.0f;   /* MASTER (plat_master_set), read once a block */
    {   /* MIDI in: drained, not used here (fm1-base's template plays it) */
        uint32_t pkt;
        int port;
        while (plat_midi_in(&pkt, &port)) {}
    }
    for (i = 0; i < n; i++) {
        float s;
        voice_level += (target - voice_level) * 0.002f;   /* ~10 ms attack and release */
        voice_phase += inc;
        if (voice_phase >= 1.0f)
            voice_phase -= 1.0f;
        s = set.wave ? 4.0f * fm_fabsf(voice_phase - 0.5f) - 1.0f : fm_sinf(voice_phase * 6.2831853f);
        s *= voice_level * gain;
        lr[2 * i] = (int32_t)s;
        lr[2 * i + 1] = (int32_t)s;
    }
}

void app_panic(void)
{
    voice_note = -1;
    voice_level = 0.0f;
}

/* ------------------------------------------------------------------ MASTER --- */
static void master_apply(void)           /* the dB to the platform's gain, 0..4096 */
{
    uint32_t q = set.master_x10 <= MASTER_OFF ? 0u
               : (uint32_t)(fm_db2lin((float)set.master_x10 * 0.1f) * 4096.0f + 0.5f);
    plat_master_set(q > 4096u ? 4096u : q);
}

static void settings_defaults(void)
{
    set.magic = SET_MAGIC;
    set.octave = 0;
    set.wave = 0;
    set.master_x10 = -120;               /* -12 dB: not too loud at the first boot */
}

void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.octave < -2 || set.octave > 2 || set.wave > 1u
        || (set.master_x10 != MASTER_OFF && (set.master_x10 < MASTER_MIN || set.master_x10 > 0)))
        settings_defaults();
    master_apply();
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint32_t btn;                        /* the 18 buttons held */
    uint32_t keys_lo, keys_hi;           /* the 37 keys held */
    uint8_t key_vel[PLAT_SMK_NKEYS];     /* each key's last velocity */
    int32_t key_down;                    /* the key that plays (-1 none) */
    uint32_t pads, pad_latched;          /* pads held, pads latched (SCALE + pad) */
    uint8_t pad_vel[PLAT_SMK_NPADS];
    int32_t turns[2][8];                 /* detents per KNOB BANK and knob (K1's are MASTER's) */
    uint32_t turned_at[8], k1_last;      /* when each knob was last turned */
    uint8_t kbank, fbank;                /* KNOB BANK, FADER BANK: 0 A, 1 B */
    int16_t fval[2][4];                  /* the faders' values per bank, 0..127 */
    int16_t fraw[4];                     /* the faders as read last (-2: never) */
    uint8_t farmed[4];                   /* has the fader picked its value up since the bank changed */
    int32_t bend, mod;
    uint8_t redraw;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void db_text(int32_t x10, char *b)    /* "-12.5 dB", "OFF" */
{
    char t[12];
    b[0] = 0;
    if (x10 <= MASTER_OFF) {
        text_cat(b, "OFF");
        return;
    }
    if (x10 < 0)
        text_cat(b, "-");
    int_text((x10 < 0 ? -x10 : x10) / 10, t);
    text_cat(b, t);
    text_cat(b, ".");
    int_text((x10 < 0 ? -x10 : x10) % 10, t);
    text_cat(b, t);
    text_cat(b, " dB");
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
}

static int32_t key_note(int32_t k) { return 48 + k + 12 * set.octave; }   /* key 0 is C3 (MIDI 48) */

static void midi3(uint32_t st, uint32_t d1, uint32_t d2)   /* a 3-byte message over USB MIDI */
{
    plat_midi_send((st >> 4) | st << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24, TO_USB);
}

/* the keys: all 37, with velocity; the last one pressed plays, a release goes back to silence */
static void keys(void)
{
    uint32_t lo, hi, elo, ehi, k;
    plat_smk_key_edges(&elo, &ehi);              /* pressed since the last call, even if let go already */
    plat_smk_keys(&lo, &hi);                     /* held now */
    for (k = 0; k < PLAT_SMK_NKEYS; k++) {
        uint32_t was = k < 32u ? ui.keys_lo >> k & 1u : ui.keys_hi >> (k - 32u) & 1u;
        uint32_t now = k < 32u ? lo >> k & 1u : hi >> (k - 32u) & 1u;
        uint32_t hit = k < 32u ? elo >> k & 1u : ehi >> (k - 32u) & 1u;
        if (hit) {
            int vel = plat_key_vel((int)k);
            ui.key_vel[k] = (uint8_t)vel;
            if (ui.key_down >= 0)
                midi3(0x80u, (uint32_t)key_note(ui.key_down), 0u);
            ui.key_down = (int32_t)k;
            voice_vel = (float)vel / 127.0f;
            voice_note = key_note((int32_t)k);
            midi3(0x90u, (uint32_t)voice_note, (uint32_t)vel);
            ui.redraw = 1;
        }
        if (was && !now && ui.key_down == (int32_t)k) {
            midi3(0x80u, (uint32_t)key_note((int32_t)k), 0u);
            ui.key_down = -1;
            voice_note = -1;
        }
    }
    if (lo != ui.keys_lo || hi != ui.keys_hi)
        ui.redraw = 1;
    ui.keys_lo = lo;
    ui.keys_hi = hi;
}

/* K1: MASTER; K2..K8: counters per bank (K2 in bank A: the wave) */
static void knobs(uint32_t now)
{
    int k;
    for (k = 0; k < 8; k++) {
        int32_t d = plat_smk_enc(k);
        char t[16];
        if (!d)
            continue;
        ui.turned_at[k] = now;
        ui.redraw = 1;
        if (k == 0) {                            /* fast turns (< 40 ms apart) take 3 dB steps, slow ones 0.5 dB */
            int32_t step = now - ui.k1_last < 40u ? 30 : 5, m = set.master_x10;
            ui.k1_last = now;
            if (m <= MASTER_OFF)
                m = d > 0 ? MASTER_MIN : MASTER_OFF;
            else
                m += d * step;
            if (m < MASTER_MIN)
                m = MASTER_OFF;                  /* below -60 dB: off */
            if (m > 0)
                m = 0;                           /* clamped at the top: turning down acts at once */
            set.master_x10 = (int16_t)m;
            set_dirty = 1;
            master_apply();
            db_text(m, t);
            app_say("MASTER", t);
            continue;
        }
        ui.turns[ui.kbank][k] += d;
        if (k == 1 && ui.kbank == 0) {
            set.wave ^= 1u;
            set_dirty = 1;
            app_say("WAVE", WAVE_NAME[set.wave]);
        } else {
            char n[8] = "K";
            n[1] = (char)('1' + k);
            n[2] = ui.kbank ? 'B' : 'A';
            n[3] = 0;
            int_text(ui.turns[ui.kbank][k], t);
            app_say(n, t);
        }
    }
}

/* the faders: a bank's values stay when the bank changes; a fader takes over when it reaches its value */
static void faders(void)
{
    int f;
    for (f = 0; f < 4; f++) {
        int v = plat_smk_fader(f), want = ui.fval[ui.fbank][f];
        if (v < 0 || v == ui.fraw[f])
            continue;
        if (!ui.farmed[f]) {                     /* soft takeover: crossed or reached the stored value? */
            int was = ui.fraw[f] < 0 ? v : ui.fraw[f];
            if ((was - want) * (v - want) > 0 && (v - want > 2 || want - v > 2)) {
                ui.fraw[f] = (int16_t)v;
                app_say("MOVE TO", "PICK UP");
                continue;
            }
            ui.farmed[f] = 1;
        }
        ui.fraw[f] = (int16_t)v;
        ui.fval[ui.fbank][f] = (int16_t)v;
        if (ui.fbank == 0 && f == 0)
            voice_level_set = (float)v / 127.0f;
        ui.redraw = 1;
    }
}

static void fader_bank(void)
{
    int f;
    ui.fbank ^= 1u;
    for (f = 0; f < 4; f++)
        ui.farmed[f] = 0;
    app_say("FADER BANK", ui.fbank ? "B" : "A");
}

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    if (ui.key_down >= 0)                        /* the note held would not find its note off */
        midi3(0x80u, (uint32_t)key_note(ui.key_down), 0u);
    ui.key_down = -1;
    voice_note = -1;
    set.octave = (int8_t)o;
    set_dirty = 1;
    t[0] = o < 0 ? '-' : '+';
    t[1] = (char)('0' + (o < 0 ? -o : o));
    t[2] = 0;
    app_say("OCTAVE", t);
}

static void buttons(void)
{
    uint32_t rel, e = plat_smk_button_edges(&rel), b = plat_smk_buttons(), k;
    for (k = 0; k < PLAT_SMK_NBTN; k++) {
        if (!(e >> k & 1u))
            continue;
        if (k == PLAT_SMK_OCT_DOWN)
            octave_step(-1);
        else if (k == PLAT_SMK_OCT_UP)
            octave_step(1);
        else if (k == PLAT_SMK_KNOB_BANK) {
            ui.kbank ^= 1u;
            app_say("KNOB BANK", ui.kbank ? "B" : "A");
        } else if (k == PLAT_SMK_FADER_BANK)
            fader_bank();
        else if (k == PLAT_SMK_REC) {
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else {
                app_say("SAVE", "FAILED");
            }
        } else if (k != PLAT_SMK_SCALE)          /* (SCALE is a shift: SCALE + pad latches) */
            app_say("BUTTON", BTN_NAME[k]);
    }
    if (b != ui.btn)
        ui.redraw = 1;
    ui.btn = b;
}

/* the pads: velocity; SCALE + pad latches it; out as MIDI notes 36..51 on channel 10 */
static void pads(void)
{
    uint32_t e = plat_smk_pad_edges(), h = plat_smk_pads(), p;
    for (p = 0; p < PLAT_SMK_NPADS; p++) {
        if (e >> p & 1u) {
            int vel = plat_smk_pad_vel((int)p);
            ui.pad_vel[p] = (uint8_t)vel;
            if (ui.btn >> PLAT_SMK_SCALE & 1u) {
                ui.pad_latched ^= 1u << p;
                app_say("PAD LATCH", ui.pad_latched >> p & 1u ? "ON" : "OFF");
            }
            midi3(0x99u, 36u + p, (uint32_t)vel);
        }
        if (!(h >> p & 1u) && (ui.pads >> p & 1u))
            midi3(0x89u, 36u + p, 0u);
    }
    if (h != ui.pads || e)
        ui.redraw = 1;
    ui.pads = h;
}

static void wheels(void)
{
    int32_t b = plat_smk_bend(), m = plat_smk_mod();
    voice_bend = (float)b * (2.0f / 8192.0f);
    voice_vib = (float)m * (0.5f / 127.0f);
    if (b != ui.bend || m != ui.mod)
        ui.redraw = 1;
    ui.bend = b;
    ui.mod = m;
}

static uint32_t dim(uint32_t c, unsigned sh)     /* a colour, darker */
{
    return ((c >> 16 & 0xFFu) >> sh) << 16 | ((c >> 8 & 0xFFu) >> sh) << 8 | (c & 0xFFu) >> sh;
}

static void lights(void)
{
    uint32_t lit = ui.btn, p;
    if (set_dirty)
        lit |= 1u << PLAT_SMK_REC;               /* unsaved changes: REC lit */
    if (ui.kbank)
        lit |= 1u << PLAT_SMK_KNOB_BANK;
    if (ui.fbank)
        lit |= 1u << PLAT_SMK_FADER_BANK;
    plat_smk_leds(lit);
    for (p = 0; p < PLAT_SMK_NPADS; p++)         /* sent only when changed (the layer keeps the last) */
        plat_smk_pad_rgb((int)p, (ui.pads | ui.pad_latched) >> p & 1u ? PAD_RGB[p] : dim(PAD_RGB[p], 3));
}

static void input(void)
{
    uint32_t now = plat_ms();
    buttons();
    keys();
    knobs(now);
    faders();
    pads();
    wheels();
    lights();
}

void app_input_only(void) { input(); }

/* -------------------------------------------------------------------- screen --- */
static void cell(int32_t x, int32_t y, int32_t w, const char *s, int on)   /* a labelled box, lit when on */
{
    cv_rect(x, y, w, 16, on ? C_HI : C_LINE);
    cv_text(x + (w - text_w(&FONT_XS, s)) / 2, y + 1, &FONT_XS, s, on ? C_BLACK : C_GRAY);
}

static void vbar(int32_t x, int32_t y, int32_t w, int32_t h, int32_t v, int32_t max, uint16_t c)   /* 0..max */
{
    int32_t f = v <= 0 ? 0 : v >= max ? h : v * h / max;
    cv_rect(x, y, w, h, C_LINE);
    cv_rect(x, y + h - f, w, f, c);
}

static uint16_t rgb16(uint32_t c) { return RGB(c >> 16 & 0xFFu, c >> 8 & 0xFFu, c & 0xFFu); }

static void draw(void)
{
    char t[24];
    uint32_t i, now = plat_ms();
    /* the header: the name and MASTER, or a message for a moment */
    cv_begin(240, 30, C_BLACK);
    if (now < ui.msg_until) {
        int32_t x = cv_text(8, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
    } else {
        cv_text(8, 6, &FONT_B, APP_NAME, C_WHITE);
        db_text(set.master_x10, t);
        cv_text(232 - text_w(&FONT_XS, t), 10, &FONT_XS, t, C_HI);
    }
    cv_blit(0, 0);
    /* the 18 buttons, 6 to a row, lit while held */
    cv_begin(240, 52, C_BLACK);
    for (i = 0; i < PLAT_SMK_NBTN; i++)
        cell(4 + (int32_t)(i % 6u) * 39, (int32_t)(i / 6u) * 18, 37, BTN_NAME[i], ui.btn >> i & 1u);
    cv_blit(0, 32);
    /* the knobs (bank A / B), their counts; K1: MASTER */
    cv_begin(240, 28, C_BLACK);
    for (i = 0; i < 8u; i++) {
        int32_t x = 4 + (int32_t)i * 27;
        int lit = ui.turned_at[i] && now - ui.turned_at[i] < 300u;
        char n[4] = "K1";
        n[1] = (char)('1' + i);
        cv_text(x, 0, &FONT_XS, n, lit ? C_HI : C_GRAY);
        if (i == 0)
            int_text(set.master_x10 <= MASTER_OFF ? 0 : set.master_x10 / 10, t);
        else if (i == 1 && ui.kbank == 0)
            t[0] = 0, text_cat(t, WAVE_NAME[set.wave]);
        else
            int_text(ui.turns[ui.kbank][i], t);
        cv_text(x, 13, &FONT_XS, t, lit ? C_WHITE : C_DIM);
    }
    cv_text(222, 0, &FONT_XS, ui.kbank ? "B" : "A", C_AMB);   /* the KNOB BANK */
    cv_blit(0, 88);
    /* the faders (bank A / B: the values, a dim mark where an unarmed fader is), then the wheels */
    cv_begin(240, 48, C_BLACK);
    for (i = 0; i < 4u; i++) {
        int32_t x = 4 + (int32_t)i * 30;
        vbar(x, 0, 22, 36, ui.fval[ui.fbank][i], 127, ui.farmed[i] ? C_HI : C_AMB);
        if (!ui.farmed[i] && ui.fraw[i] >= 0)
            cv_rect(x, 36 - ui.fraw[i] * 36 / 127, 22, 2, C_WHITE);
    }
    cv_text(4, 38, &FONT_XS, ui.fbank ? "FADERS B" : "FADERS A", C_GRAY);
    vbar(150, 0, 16, 36, ui.bend + 8192, 16383, C_HI);
    vbar(176, 0, 16, 36, ui.mod, 127, C_HI);
    cv_text(150, 38, &FONT_XS, "PB  MOD", C_GRAY);
    cv_blit(0, 118);
    /* the pads: their colour, bright while held or latched, and the last velocity */
    cv_begin(240, 34, C_BLACK);
    for (i = 0; i < PLAT_SMK_NPADS; i++) {
        int32_t x = 4 + (int32_t)(i % 8u) * 29, y = (int32_t)(i / 8u) * 17;
        int on = (ui.pads | ui.pad_latched) >> i & 1u;
        cv_rect(x, y, 27, 15, rgb16(on ? PAD_RGB[i] : dim(PAD_RGB[i], 3)));
        if (ui.pad_vel[i]) {
            int_text(ui.pad_vel[i], t);
            cv_text(x + 2, y + 1, &FONT_XS, t, on ? C_BLACK : C_GRAY);
        }
    }
    cv_blit(0, 168);
    /* the 37 keys, C3 .. C6: a held key filled to its velocity */
    cv_begin(240, 36, C_BLACK);
    for (i = 0; i < PLAT_SMK_NKEYS; i++) {
        static const uint8_t BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
        int32_t x = 9 + (int32_t)i * 6, h = BLACK[i % 12u] ? 12 : 18, y = BLACK[i % 12u] ? 0 : 6;
        uint32_t held = i < 32u ? ui.keys_lo >> i & 1u : ui.keys_hi >> (i - 32u) & 1u;
        cv_rect(x, y, 5, h, BLACK[i % 12u] ? C_LINE : C_DIM);
        if (held) {
            int32_t v = (ui.key_vel[i] * h + 126) / 127;
            cv_rect(x, y + h - v, 5, v, C_HI);
        }
    }
    t[0] = 0;
    text_cat(t, "OCT ");
    t[4] = set.octave < 0 ? '-' : '+';
    t[5] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
    t[6] = 0;
    cv_text(8, 24, &FONT_XS, t, C_GRAY);
    if (ui.key_down >= 0) {
        char n[16] = "VEL ";
        int_text(ui.key_vel[ui.key_down], t);
        text_cat(n, t);
        cv_text(80, 24, &FONT_XS, n, C_HI);
    }
    cv_text(160, 24, &FONT_XS, set_dirty ? "REC: SAVE" : "", C_AMB);
    cv_blit(0, 204);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.key_down = -1;
    ui.fraw[0] = ui.fraw[1] = ui.fraw[2] = ui.fraw[3] = -2;
    ui.farmed[0] = ui.farmed[1] = ui.farmed[2] = ui.farmed[3] = 1;   /* at power-on a fader takes over at once */
    ui.fval[0][0] = 127;                         /* LEVEL starts full until fader A1 picks it up */
    ui.redraw = 1;
}

void app_frame(void)
{
    static uint32_t lit_until;
    uint32_t i, now = plat_ms();
    input();
    for (i = 0; i < 8u; i++)                     /* a knob's light goes out */
        if (ui.turned_at[i] && now - ui.turned_at[i] < 400u && now > lit_until)
            lit_until = ui.turned_at[i] + 300u;
    if (lit_until && now >= lit_until) {
        lit_until = 0;
        ui.redraw = 1;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "wave"))
        *got = set.wave;
    else if (!strcmp(what, "note"))
        *got = voice_note;
    else if (!strcmp(what, "master"))            /* tenths of a dB, -999 off */
        *got = set.master_x10;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "kbank"))
        *got = ui.kbank;
    else if (!strcmp(what, "fbank"))
        *got = ui.fbank;
    else if (!strncmp(what, "fv", 2))            /* fvN: fader N's value in the current bank */
        *got = ui.fval[ui.fbank][atoi(what + 2) & 3];
    else if (!strncmp(what, "turns", 5))         /* turnsN: knob N's count (1..7) in the current bank */
        *got = ui.turns[ui.kbank][atoi(what + 5) & 7];
    else if (!strcmp(what, "latched"))
        *got = (int)ui.pad_latched;
    else if (!strcmp(what, "padvel0"))
        *got = ui.pad_vel[0];
    else if (!strcmp(what, "vel"))               /* the playing key's velocity */
        *got = ui.key_down >= 0 ? ui.key_vel[ui.key_down] : 0;
    else
        return 0;
    return 1;
}
#endif
