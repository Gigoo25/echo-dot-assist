/* See face_int.h: looking after the pet, as on a keychain pet: how happy it is (a row of little faces beside the
 * hearts), a bath when it gets grubby (a sponge, bubbles), poorly when its mess is left lying about or it is filthy
 * (medicine from the pouch), lights out at night (a moon to tap, a blanket, the screen dimmed), and petting above the
 * eyes (it leans into the finger and purrs hearts).  Kept in memory only, as the tummy is: a restart begins afresh. */
#include "face_int.h"
#include "gfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAD_HRS 14.0f                   /* glad to sad, awake and left alone */
#define GRUBBY_HRS 10.0f                /* clean to filthy, awake */
#define POO_SICK_MS (10 * 60000)        /* a poop left this long: poorly */
#define IMMUNE_MS (15 * 60000)          /* medicine taken: well for at least this long */
#define MOON_X 0.935f
#define MOON_Y 0.20f
#define TUCK_MS 600.0f

void happy_add(struct scene *s, float d)
{
    if (!fun.happy_at) { fun.happy = 0.7f; fun.happy_at = s->now; }
    float was = fun.happy;
    fun.happy = clampf(fun.happy + d, 0, 1);
    if ((int)ceilf(fun.happy * 4 - 0.01f) != (int)ceilf(was * 4 - 0.01f)) fun.happy_pulse = s->now;   /* a face lit or gone: it beats */
}

/* each frame, before what it does by itself: happiness and dirt over time, falling ill, the goodnight visit */
void care_update(struct scene *s, int idle, int bedtime, int sleepy)
{
    if (!fun.happy_at) { fun.happy = 0.7f; fun.happy_at = s->now; }
    if (!fun.care_at) fun.care_at = s->now;
    float hrs = (s->now - fun.care_at) / 3600000.0f;
    fun.care_at = s->now;
    if (hrs > 0 && hrs < 24 && !sleepy) {                       /* (asleep: neither sadder nor grubbier) */
        float rate = 1 / SAD_HRS;
        if (fun.dirt > 0.6f) rate *= 2;
        if (fun.sick) rate *= 3;
        if (fun.wants && fun.full < 0.1f) rate *= 2;            /* starving */
        happy_add(s, -(rate + 1.2f * poo_count()) * hrs);       /* (a poop lying about: 0.02 a minute) */
        if (!bedtime) fun.dirt = fminf(1, fun.dirt + hrs / GRUBBY_HRS + 0.25f * poo_count() * hrs);
    }
    if (!fun.sick && s->now >= fun.immune_until) {              /* poorly: its mess left too long, or filthy */
        int ill = fun.dirt >= 0.999f;
        for (int i = 0; i < NPOO; i++) if (fun.poo[i].out == 1 && s->now - fun.poo[i].at > POO_SICK_MS) ill = 1;
        if (ill) {
            fun.sick = 1; fun.sick_at = s->now; fun.cough_at = s->now + 8000;
            if (idle && !sleepy) mood(s, F_SNEEZE, 1600);
        }
    }
    if (fun.cheer_at && s->now >= fun.cheer_at && idle) { fun.cheer_at = 0; mood(s, F_CHEER, 1500); }
    if (fun.night_visit_at && s->now >= fun.night_visit_at) {   /* tucked in: a princess tiptoes by to say goodnight */
        fun.night_visit_at = 0;
        if (idle && fun.tucked && !fun.pw_start) princess_night(s);
    }
    (void)idle;
    if (fun.sponge_armed && s->now - fun.armed_at2 > 15000) fun.sponge_armed = 0;
}

/* the morning: the blanket off once the night is over (tucked in early, before eight, it stays on until then) */
void care_morning(struct scene *s, int night, int mins)
{
    if (fun.tucked && !night && mins >= 6 * 60 + 30 && mins < 19 * 60 + 15) { fun.tucked = 0; fun.tuck_at = s->now; }
}

long long care_due(struct scene *s)
{
    long long d = 0;
    soon(&d, fun.cheer_at, s->now); soon(&d, fun.night_visit_at, s->now);
    if (fun.sick) soon(&d, fun.cough_at, s->now);
    if (s->now - fun.happy_pulse < 3500) soon(&d, fun.happy_pulse + 3500, s->now);   /* the faces sliding away */
    if (s->now < fun.meter_until + 2500) soon(&d, fun.meter_until + 2500, s->now);  /* the hearts sliding away */
    if (s->now < fun.offer_until) soon(&d, fun.offer_until, s->now);
    return d;
}

int care_moving(struct scene *s)
{
    if (fun.sponge_held || fun.sponge_armed || s->now < fun.auto_until) return 1;
    if (s->now - fun.clean_at < 900 || s->now - fun.happy_pulse < 1200 || s->now - fun.tuck_at < (long long)TUCK_MS + 50) return 1;
    for (int i = 0; i < NPUFF; i++) if (fun.puff[i].at && s->now - fun.puff[i].at < 1400) return 1;
    return 0;
}

void care_puff(struct scene *s, float x, float y, int heart)  /* a bubble (or a purred heart) floating up from x, y */
{
    int i = fun.npuff++ % NPUFF;
    fun.puff[i].x = x; fun.puff[i].y = y; fun.puff[i].at = s->now; fun.puff[i].heart = heart;
    fun.puff[i].r = (0.012f + 0.014f * frand(s)) * s->h;
}

/* bathed clean: a sparkle round it, a happy wiggle */
static void clean_done(struct scene *s)
{
    fun.dirt = 0; fun.clean_at = s->now; fun.auto_until = 0;
    mood(s, F_CHEER, 1500); happy_add(s, 0.2f);
}
/* the sponge over the face: cleaner by how far it went, bubbles where it is, eyes squeezed shut */
static void scrub(struct scene *s, float px, float py, float cx, float cy)
{
    float d = hypotf(px - fun.scx, py - fun.scy);
    fun.scx = px; fun.scy = py;
    if (fabsf(px - cx) > 0.36f * s->w || fabsf(py - cy) > 0.32f * s->h || d > 0.2f * s->w) return;   /* (not on it, or a jump) */
    if (fun.dirt <= 0) return;
    fun.dirt -= d / (2.2f * s->w);
    if (s->now - fun.puff_at > 60) { care_puff(s, px + (frand(s) - 0.5f) * 0.05f * s->h, py, 0); fun.puff_at = s->now; }
    if (fun.mood == F_BATH && s->now < fun.until) fun.until = s->now + 900; else mood(s, F_BATH, 900);
    if (fun.dirt <= 0) clean_done(s);
}

int pouch_item(struct scene *s, int bedtime)                  /* whose turn it is in the pouch */
{
    if (fun.sponge_held || fun.sponge_armed || s->now < fun.auto_until) return PI_SPONGE;
    if (bedtime || fun.game_at || poo_left()) return PI_NONE;
    if (fun.sick) return PI_MED;
    if (fun.dirt > SPONGE_AT) return PI_SPONGE;
    if (fun.wants || s->now < fun.offer_until) return PI_TREAT;
    return PI_NONE;
}

void care_cure(struct scene *s)                                 /* medicine in the mouth: bleh, then well again */
{
    fun.sick = 0; fun.immune_until = s->now + IMMUNE_MS;
    mood(s, F_YUCK, 1000); fun.cheer_at = s->now + 1100; happy_add(s, 0.1f);
}

/* ---- the drawings ---- */

void medicine(struct scene *s, float x, float y, float r)      /* a syrup bottle: pink, a white label with a red cross */
{
    d_rect(s, x - 0.55f * r, y - 0.65f * r, x + 0.55f * r, y + 0.9f * r, 0.25f * r, 0xF48FB1, 255);
    d_rect(s, x - 0.28f * r, y - 1.0f * r, x + 0.28f * r, y - 0.6f * r, 0.08f * r, 0xF8BBD0, 255);   /* the neck */
    d_rect(s, x - 0.36f * r, y - 1.3f * r, x + 0.36f * r, y - 0.95f * r, 0.1f * r, 0xECEFF1, 255);   /* the cap */
    d_rect(s, x - 0.42f * r, y - 0.25f * r, x + 0.42f * r, y + 0.6f * r, 0.08f * r, 0xFFFFFF, 255);
    d_rect(s, x - 0.08f * r, y - 0.12f * r, x + 0.08f * r, y + 0.47f * r, 0, 0xE53935, 255);
    d_rect(s, x - 0.3f * r, y + 0.1f * r, x + 0.3f * r, y + 0.26f * r, 0, 0xE53935, 255);
}

void sponge_draw(struct scene *s, float x, float y, float r)   /* yellow foam, a green scrubbing side, holes */
{
    d_rect(s, x - 1.1f * r, y - 0.35f * r, x + 1.1f * r, y + 0.75f * r, 0.3f * r, 0xFFD54F, 255);
    d_rect(s, x - 1.1f * r, y - 0.8f * r, x + 1.1f * r, y - 0.25f * r, 0.25f * r, 0x66BB6A, 255);
    d_dot(s, x - 0.5f * r, y + 0.15f * r, 0.13f * r, 0xF9A825, 255);
    d_dot(s, x + 0.35f * r, y + 0.4f * r, 0.1f * r, 0xF9A825, 255);
    d_dot(s, x + 0.6f * r, y + 0.05f * r, 0.08f * r, 0xF9A825, 255);
}

/* One little story a minute, at the sleeping face's own pace. No extra frame timer. */
int dream_draw(struct scene *s)
{
    if (!fun.dream_at) fun.dream_at = s->now + 8000;
    long long age = s->now - fun.dream_at;
    if (age < 0) return 0;
    if (age >= 60000) {
        fun.dream_kind = (fun.dream_kind + age / 60000) % 3;
        fun.dream_at += age / 60000 * 60000;
        age %= 60000;
    }
    if (age >= 12000) return 0;
    float t = age / 12000.0f, q = fminf(1, fminf(t, 1 - t) * 8);
    float u = s->h * 0.10f, x = 0.18f * s->w, y = (0.18f + 0.008f * sinf(t * 12.57f)) * s->h;
    uint32_t sky = gfx_scale(0x293754, q), wool = gfx_scale(0xB1C4E4, q), gold = gfx_scale(0xF0BD67, q);
    ids(PET0 + 860, PET0 + 940);
    d_dot(s, x + 2.1f * u, y + 1.5f * u, 0.13f * u, sky, 255);
    d_dot(s, x + 1.6f * u, y + 1.0f * u, 0.23f * u, sky, 255);
    d_rect(s, x - 2.35f * u, y - 0.85f * u, x + 2.35f * u, y + u, 0.9f * u, sky, 255);
    for (int i = -1; i <= 1; i++)
        d_dot(s, x + i * u, y - 0.4f * u, (i ? 0.85f : 1.12f) * u, sky, 255);

    if (fun.dream_kind == 0) {                                  /* a sheep hops the fence twice */
        float p = fmodf(t * 2, 1), a = x - 1.55f * u * cosf(t * 6.2832f);
        float dir = clampf(sinf(t * 6.2832f) * 5, -1, 1);
        float b = y + (0.32f - 1.1f * powf(sinf(p * 3.1416f), 6)) * u;
        for (int i = -1; i <= 1; i += 2) {
            d_seg(s, x + i * 0.3f * u, y + 0.14f * u, x + i * 0.3f * u, y + 0.82f * u, 0.1f * u, gold, 255);
            d_seg(s, a + i * 0.22f * u, b, a + i * 0.28f * u, b + 0.43f * u, 0.1f * u, wool, 255);
        }
        d_seg(s, x - 0.46f * u, y + 0.36f * u, x + 0.46f * u, y + 0.36f * u, 0.1f * u, gold, 255);
        for (int i = -1; i <= 1; i++) d_dot(s, a + i * 0.24f * u, b, 0.31f * u, wool, 255);
        d_dot(s, a, b - 0.14f * u, 0.3f * u, wool, 255);
        d_dot(s, a + dir * 0.48f * u, b - 0.09f * u, 0.23f * u, gfx_scale(0x69779A, q), 255);
        d_dot(s, a + dir * 0.55f * u, b - 0.13f * u, 0.055f * u, wool, 255);
    } else if (fun.dream_kind == 1) {                          /* a tiny balloon drifts between clouds */
        float a = x + (2 * t - 1) * 1.3f * u, b = y - (0.35f + 0.2f * sinf(t * 12.57f)) * u;
        for (int i = -1; i <= 1; i += 2) {
            d_dot(s, x + 1.55f * i * u, y + 0.35f * u, 0.25f * u, wool, 255);
            d_dot(s, x + 1.24f * i * u, y + 0.42f * u, 0.18f * u, wool, 255);
            d_seg(s, a + i * 0.3f * u, b + 0.3f * u, a + i * 0.14f * u, b + 0.85f * u, 0.045f * u, wool, 255);
        }
        d_dot(s, a, b, 0.54f * u, gfx_scale(0xDB759C, q), 255);
        d_rect(s, a - 0.16f * u, b - 0.53f * u, a + 0.16f * u, b + 0.53f * u, 0.16f * u, gold, 255);
        d_rect(s, a - 0.21f * u, b + 0.78f * u, a + 0.21f * u, b + 1.06f * u, 0.07f * u, gold, 255);
    } else {                                                    /* a shooting star with a coloured tail */
        for (int i = 6; i >= 0; i--) {
            float p = t - i * 0.035f;
            if (p < 0) continue;
            float a = x + (2 * p - 1) * 1.65f * u, b = y + (0.28f - sinf(p * 3.1416f)) * u;
            if (!i) sparkle(s, a, b, 0.47f * u, gold);
            else d_dot(s, a, b, (0.15f - i * 0.018f) * u, gfx_scale(bright[i % 5], q * 0.72f), 255);
        }
    }
    return t > 0.25f && t < 0.85f;
}

static void blanket(struct scene *s, float q)                  /* a patchwork quilt pulled up to its nose */
{
    float w = s->w, h = s->h, top = h - (h - 0.80f * h) * q, cell = 0.12f * w;   /* up to its chin: under the mouth (0.70 h, a yawn to 0.76) */
    ids(PET0 + 200, PET0 + 300);
    d_rect(s, -U(4), top, w + U(4), h + U(10), 0, 0x5C6BC0, 255);
    for (int i = 0; i * cell < w; i++)                          /* the patches, every other one lighter */
        for (int j = 0; j < 3; j++)
            if ((i + j) % 2) d_rect(s, i * cell + U(3), top + 0.05f * h + j * 0.12f * h, (i + 1) * cell - U(3), top + 0.05f * h + (j + 1) * 0.12f * h - U(6), U(6), 0x7986CB, 255);
    for (int i = 0; i * 0.04f * h < w + 0.04f * h; i++) d_dot(s, i * 0.04f * h, top, 0.022f * h, 0x9FA8DA, 255);   /* the hem, scalloped */
    d_rect(s, -U(4), top - 0.008f * h, w + U(4), top + 0.02f * h, 0, 0x9FA8DA, 255);
    for (int i = 0; i < 3; i++) heart(s, (0.18f + 0.32f * i) * w, top + 0.11f * h + (i % 2) * 0.12f * h, 0.018f * h, 0xF8BBD0);
}

/* the moon as it is tonight: its phase from the date (a new moon 2000-01-06 18:14 UTC, 29.53 days a month), the lit
 * part row by row between the limb and the terminator, a few craters where it is lit, the dark part a faint disc so
 * the button is there at a new moon too; on some nights (picked by the date) clouds drift across it */
#define SYNODIC 29.530588853
static float moon_phase(void)                                  /* 0 new, 0.25 first quarter, 0.5 full, 0.75 last quarter */
{
    static time_t minute = -1;
    static float phase;
    time_t now = face_time_override ? face_time_override : time(NULL);
    if (minute != now / 60) {
        minute = now / 60;
        double d = difftime(now, (time_t)947182440) / (86400.0 * SYNODIC);
        phase = (float)(d - floor(d));
    }
    return phase;
}
static void lit_span(float r, float yy, float ph, float *x0, float *x1)   /* the lit row at yy (from the middle) */
{
    float hw = sqrtf(fmaxf(0, r * r - yy * yy)), c = cosf(ph * 6.2832f);
    if (ph < 0.5f) { *x0 = hw * c; *x1 = hw; }                  /* waxing: lit on the right, growing leftwards */
    else { *x0 = -hw; *x1 = -hw * c; }                         /* waning: lit on the left, shrinking */
}
static void cloud(struct scene *s, float x, float y, float r, uint32_t rgb, int a)   /* a puffy one: three bumps on a flat base */
{
    d_rect(s, x - 1.5f * r, y - 0.1f * r, x + 1.5f * r, y + 0.6f * r, 0.35f * r, rgb, a);
    d_dot(s, x - 0.75f * r, y, 0.6f * r, rgb, a);
    d_dot(s, x + 0.1f * r, y - 0.35f * r, 0.8f * r, rgb, a);
    d_dot(s, x + 0.9f * r, y + 0.05f * r, 0.55f * r, rgb, a);
}
static void moon(struct scene *s, float x, float y, float r, int dim)
{
    float ph = moon_phase(), k = dim ? 0.5f : 1, tw = 0.6f + 0.4f * fabsf(sinf(s->now / 700.0f));
    uint32_t lit = gfx_scale(0xFFE9A8, k), crater = gfx_scale(0xE6CC80, k);
    ids(PET0 + 460, PET0 + 540);
    d_dot(s, x, y, r, gfx_scale(0x2B2F3A, k), 255);              /* the dark side, faint */
    const int rows = 40;                                        /* (a row a pixel or so: no steps at the limb) */
    for (int i = 0; i < rows; i++) {
        float y0 = -r + 2 * r * i / rows, y1 = -r + 2 * r * (i + 1) / rows, x0, x1;
        lit_span(r, (y0 + y1) / 2, ph, &x0, &x1);
        if (x1 - x0 > 0.3f) d_rect(s, x + x0, y + y0 - 0.3f, x + x1, y + y1 + 0.3f, 0, lit, 255);
    }
    static const float cr[4][3] = { { -0.35f, -0.3f, 0.2f }, { 0.3f, 0.25f, 0.16f }, { -0.1f, 0.45f, 0.12f }, { 0.4f, -0.4f, 0.1f } };
    for (int i = 0; i < 4; i++) {                               /* craters, only on the lit part */
        float cx = cr[i][0] * r, cy = cr[i][1] * r, cs = cr[i][2] * r, x0, x1;
        lit_span(r, cy, ph, &x0, &x1);
        if (cx - cs > x0 && cx + cs < x1) d_dot(s, x + cx, y + cy, cs, crater, 255);
    }
    if (!dim && ph > 0.1f && ph < 0.9f) {                       /* twinkling stars beside it (not at a new moon: none to see) */
        sparkle(s, x - 1.3f * r, y - 0.9f * r, 0.26f * r * tw, 0xFFE082);
        sparkle(s, x - 1.1f * r, y + 1.1f * r, 0.2f * r * (1.6f - tw), 0xFFE082);
    }
    struct tm tm; face_tm(&tm);
    int night = tm.tm_hour < 12 ? tm.tm_yday - 1 : tm.tm_yday;  /* (after midnight: still last evening's sky) */
    unsigned hsh = (unsigned)(tm.tm_year * 367 + night) * 2654435761u;
    if ((hsh >> 16) % 3 == 0) {                                 /* a cloudy night: two clouds drifting across, slowly */
        for (int i = 0; i < 2; i++) {
            float q = fmodf((float)(s->now % 6000000) / (i ? 70000.0f : 48000.0f) + i * 0.5f + (hsh & 255) / 255.0f, 1);
            float cxp = x - 1.6f * r + q * 4.0f * r,   /* (not over the picture beside it) */ cyp = y + (i ? 0.45f : -0.2f) * r;
            cloud(s, cxp, cyp, (i ? 0.55f : 0.7f) * r, gfx_scale(i ? 0x8A93A6 : 0xA7B0C2, k), 235);
        }
    }
}

int moon_shown(struct scene *s, int mins, int night)           /* evenings and nights: the lights-out button */
{
    (void)s;
    return fun.tucked || night || mins >= 19 * 60 + 15;
}

/* the happiness meter: four little faces down beside the hearts, smiling as they light */
int care_attention(struct scene *s)                             /* the happy faces wanted: sad, or a face just lit or gone */
{
    return fun.happy < 0.4f || s->now - fun.happy_pulse < 3500;
}
void care_meter(struct scene *s, float x)
{
    float h = s->h, r = 0.019f * h;
    int n = (int)ceilf(fun.happy * 4 - 0.01f);
    float pulse = s->now - fun.happy_pulse < 1200 ? 1 + 0.18f * fabsf(sinf((s->now - fun.happy_pulse) / 150.0f)) : 1;
    ids(PET0 + 40, PET0 + 80);
    for (int i = 0; i < 4; i++) {
        int lit = 3 - i < n;
        float y = (0.09f + 0.075f * i) * h, rr = r * (lit ? pulse : 1);
        d_dot(s, x, y, rr, lit ? 0xFFD23F : 0x3A3F48, 255);
        uint32_t f = lit ? 0x5D4037 : 0x23272E;
        d_dot(s, x - 0.35f * rr, y - 0.2f * rr, 0.13f * rr, f, 255);
        d_dot(s, x + 0.35f * rr, y - 0.2f * rr, 0.13f * rr, f, 255);
        if (lit) d_arc(s, x, y - 0.05f * rr, 0.5f * rr, 0.13f * rr, 0.5f, 2.64f, f, 255);
        else d_rect(s, x - 0.35f * rr, y + 0.3f * rr, x + 0.35f * rr, y + 0.42f * rr, 0.06f * rr, f, 255);
    }
}

/* over the face, after it: grime, bubbles and hearts, the sponge, a sweat drop when poorly, the moon, the blanket */
void care_draw(struct scene *s, int bedtime, int sleepy, float cx, float cy, uint32_t c)
{
    float w = s->w, h = s->h;
    struct tm tm; face_tm(&tm);
    int mins = tm.tm_hour * 60 + tm.tm_min, night = mins >= 20 * 60 || mins < 6 * 60 + 30;
    (void)c;
    ids(PET0 + 0, PET0 + 40);
    if (fun.dirt > 0.15f && !sleepy) {                          /* grime on its face, more as it gets grubbier */
        static const float at[6][2] = { { -0.28f, -0.10f }, { 0.27f, 0.13f }, { -0.06f, 0.21f }, { 0.31f, -0.14f }, { -0.33f, 0.16f }, { 0.09f, -0.24f } };
        int n = (int)(fun.dirt * 7); if (n > 6) n = 6;
        for (int i = 0; i < n; i++) {
            float x = cx + at[i][0] * w, y = cy + at[i][1] * h, r = 0.016f * h;   /* a mud smear: flat, streaky, grey-brown */
            d_rect(s, x - 1.6f * r, y - 0.35f * r, x + 1.4f * r, y + 0.35f * r, 0.35f * r, 0x8D7B68, 150);
            d_rect(s, x - 0.9f * r, y + 0.25f * r, x + 1.9f * r, y + 0.75f * r, 0.25f * r, 0x8D7B68, 110);
            d_dot(s, x + 2.3f * r, y + 0.5f * r, 0.22f * r, 0x8D7B68, 130);
        }
    }
    if (fun.sick && !sleepy) {                                  /* poorly: a sweat drop by its eye, bobbing */
        float x = cx - 0.2f * w, y = cy - 0.17f * h + 0.006f * h * sinf(s->now / 400.0f), r = 0.016f * h;
        d_dot(s, x, y, r, 0x81D4FA, 255);
        d_tri(s, x - 0.9f * r, y - 0.3f * r, x + 0.9f * r, y - 0.3f * r, x, y - 2.2f * r, 0x81D4FA, 255);
        d_dot(s, x - 0.3f * r, y + 0.1f * r, 0.25f * r, 0xE1F5FE, 255);
    }
    ids(PET0 + 80, PET0 + 140);
    for (int i = 0; i < NPUFF; i++) {                           /* bubbles rising, popping; hearts drifting up */
        if (!fun.puff[i].at) continue;
        float q = (s->now - fun.puff[i].at) / 1400.0f;
        if (q >= 1) { fun.puff[i].at = 0; continue; }
        float x = fun.puff[i].x + 0.01f * h * sinf(q * 7 + i), y = fun.puff[i].y - q * 0.12f * h, r = fun.puff[i].r * (1 + 0.3f * q);
        if (fun.puff[i].heart) heart(s, x, y, r, gfx_scale(0xFF6F91, 1 - q));
        else {
            d_arc(s, x, y, r, 0.16f * r, 0, 6.2832f, 0xBBDEFB, (int)(230 * (1 - q)));
            d_dot(s, x - 0.35f * r, y - 0.35f * r, 0.18f * r, 0xFFFFFF, (int)(200 * (1 - q)));
        }
    }
    if (s->now - fun.clean_at < 900) {                          /* bathed: sparkling clean */
        float q = (s->now - fun.clean_at) / 900.0f;
        for (int i = 0; i < 6; i++) {
            float a = i * 1.047f + q, d = (0.2f + 0.12f * q) * h;
            sparkle(s, cx + 1.4f * d * cosf(a), cy + d * sinf(a), 0.025f * h * (1 - q), 0xFFF59D);
        }
    }
    ids(PET0 + 140, PET0 + 160);
    {                                                           /* the sponge out of the pouch (peeking there: face.c) */
        float x = 0, y = 0, r = 0.04f * h; int out = 1;
        if (s->now < fun.auto_until) {                          /* tapped onto the face: it scrubs round by itself */
            float t = (fun.auto_until - s->now) / 180.0f;
            x = cx + 0.17f * w * cosf(t); y = cy + 0.1f * h * sinf(t);
            scrub(s, x, y, cx, cy);
        } else if (fun.sponge_held) { x = fun.spx; y = fun.spy; }
        else if (fun.sponge_armed) { x = POUCH_X * w; y = (POUCH_Y - 0.17f) * h + 0.008f * h * sinf(s->now / 200.0f); }   /* picked: up out of it, bobbing */
        else out = 0;
        if (out) sponge_draw(s, x, y, r);
    }
    ids(PET0 + 160, PET0 + 180);
    if (moon_shown(s, mins, night)) moon(s, MOON_X * w, MOON_Y * h, 0.045f * h, fun.tucked);
    float tq = clampf((s->now - fun.tuck_at) / TUCK_MS, 0, 1); tq = fun.tucked ? tq : 1 - tq;
    if (fun.tuck_at && tq > 0) blanket(s, 1 - (1 - tq) * (1 - tq));
    (void)bedtime;
}

/* lights out: the whole screen dimmed, the clock and a passing princess too (drawn last) */
void care_dim(struct scene *s)
{
    float tq = clampf((s->now - fun.tuck_at) / TUCK_MS, 0, 1); tq = fun.tucked ? tq : 1 - tq;
    if (!fun.tuck_at || tq <= 0) return;
    ids(PET0 + 300, PET0 + 302);
    d_rect(s, -U(4), -U(4), s->w + U(4), s->h + U(4), 0, 0x000000, (int)(120 * tq));
}

void care_hits(struct scene *s, int bedtime, float cx, float cy)
{
    float w = s->w, h = s->h;
    struct tm tm; face_tm(&tm);
    int mins = tm.tm_hour * 60 + tm.tm_min, night = mins >= 20 * 60 || mins < 6 * 60 + 30;
    (void)bedtime;
    if (fun.sponge_armed) hit(s, cx - 0.3f * w, cy - 0.25f * h, cx + 0.3f * w, cy + 0.3f * h, A_FUN, 32);   /* the face: scrub it */
    if (fun.sponge_held || fun.sponge_armed) {                  /* (in the pouch: face.c's hit, where it peeks) */
        float x = fun.sponge_held ? fun.spx : POUCH_X * w, y = fun.sponge_held ? fun.spy : (POUCH_Y - 0.17f) * h;
        hit_free(s, x - 0.07f * h, y - 0.07f * h, fminf(w, x + 0.07f * h), y + 0.07f * h, A_FUN, 31);
    }
    if (moon_shown(s, mins, night)) hit(s, MOON_X * w - 0.07f * h, MOON_Y * h - 0.07f * h, w, MOON_Y * h + 0.07f * h, A_FUN, 30);
}

int care_act(struct scene *s, int arg, int ev, float px, float py)
{
    float cx = s->w / 2.0f, cy = 0.43f * s->h;
    if (arg == 30) {                                            /* the moon: lights out (again: lights on) */
        if (ev != EV_TAP) return 0;
        fun.tucked = !fun.tucked; fun.tuck_at = s->now;
        if (fun.tucked) {
            mood(s, F_YAWN, 2000);
            if (fun.night_day != fun.day) { fun.night_day = fun.day; fun.night_visit_at = s->now + 6000; }   /* once a night */
        }
        return 1;
    }
    if (arg == 31) {                                            /* the sponge: carried over the face; tapped, picked */
        if (ev == EV_DRAG) {
            if (!s->dragging) return 1;
            if (!fun.sponge_held) { fun.sponge_held = 1; fun.scx = px; fun.scy = py; }
            fun.spx = px; fun.spy = py; fun.follow = 1; fun.fx = px; fun.fy = py;
            scrub(s, px, py, cx, cy);
        } else if (ev == EV_DROP) {
            if (fun.sponge_held) { fun.sponge_held = 0; fun.follow = 0; }
            else { fun.sponge_armed = !fun.sponge_armed; fun.armed_at2 = s->now; }   /* tapped: then tap the face */
        } else return 0;
        return 1;
    }
    if (arg == 32) {                                            /* the face, the sponge picked: it scrubs round by itself */
        if (ev != EV_TAP) return 0;
        fun.sponge_armed = 0; fun.auto_until = s->now + 2800;
        fun.scx = cx + 0.17f * s->w * cosf(2800 / 180.0f); fun.scy = cy + 0.1f * s->h * sinf(2800 / 180.0f);
        return 1;
    }
    return 0;
}
