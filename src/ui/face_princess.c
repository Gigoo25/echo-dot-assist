/* See face_int.h: the princesses, the figures and their companions, and a visit: out of the magic door, her own
 * little move, a wave (or a kiss) to the face, and away. */
#include "face_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* a stylised fairy-tale princess (original shapes, evoked by colour and hair), about two and a half heads tall: hair
 * behind, a bell skirt in bands with folds and a scalloped hem, a bodice, puffed sleeves, arms with the hands at the
 * waist, a face with bangs, big eyes and a tiara.  k picks one of the roster; Ariel a tail, Rapunzel hair to the
 * ground, Elsa a braid and a cape, Moana a flower, Merida wild curls, Anna two braids and a cape, Mulan a bun with a
 * comb, Jasmine trousers and a long ponytail, Snow White a bob, a collar and a bow; Peach a crown and a blue brooch, Daisy
 * a flipped bob and a flower brooch, Rosalina her hair over one eye and a star wand.  P/Q: a point as fractions of her height from
 * her middle and the ground */
#define NPRINCESS 16
/* how she stands, set by the visit before each princess(): one arm up (0 down .. 1 over her head, on the side "pr_side"),
 * its hand waving (radians), the other arm the same (pr_arm2, pr_wave2), the skirt flared out (1: as it hangs), turned
 * about (radians: 0 facing us, pi her back) */
static float pr_arm, pr_wave, pr_flare = 1, pr_arm2, pr_wave2, pr_turn; static int pr_side = 1;
/* the swing of her skirt's hem and her hair's ends, sideways (of her height: trailing as she walks, a little always),
 * and her own clock (ms) for the hem's ripple */
static float pr_sway, pr_t;
static float pr_hand[2][2], pr_parasol;
static int pr_leapt;                                            /* her move done (Tiana's frog: landed in front of her) */                         /* where each hand is (left, right), drawn; a parasol open in one (0..1) */
/* turned, she narrows (sxk: her width, never under 0.45 or she is a line; mirrored past a quarter turn: her back) */
#define P(f) (x + (f) * ht * sxk)
/* turned in earnest: a point of her l across and d towards us (of her height), turned by pr_turn (tc, tsn) */
#define PX(l, d) (x + ((l) * tc + (d) * tsn) * ht)
#define Q(f) (g - (f) * ht)
/* what is behind her facing us, and over her with her back to us: capes, the hair's fall, a ponytail, curls, a bow */
static void behind(struct scene *s, float x, float g, float ht, float sxk, int k, float hy, float ys, uint32_t hr_)
{
    static const float hend[NPRINCESS] = { 0.60f, -1, 0.30f, 0.44f, 0, 0.26f, -1, 0.30f, 0.38f, -1, -1, -1, 0.66f, 0.36f, 0.58f, 0.30f };        /* where the hair behind ends; -1: worn up */
    if (k == 0) d_quad(s, P(-0.07f), ys, P(0.07f), ys, P(0.24f), g, P(-0.24f), g, 0xC4EAFB, 235);   /* Elsa's sheer cape */
    if (k == 9) d_quad(s, P(-0.08f), ys, P(0.08f), ys, P(0.19f), Q(0.28f), P(-0.19f), Q(0.28f), 0xC2185B, 255);   /* Anna's cape */
    if (k == 11) for (int i = 0; i < 4; i++) {                  /* Jasmine: a long ponytail down her back, tied in bands */
        float py = hy + (0.12f + 0.15f * i) * ht, sh = 0.3f * i * pr_sway * ht;   /* (swinging more towards its end) */
        d_rect(s, P(-0.075f + 0.012f * i) + sh, py - 0.07f * ht, P(0.075f - 0.012f * i) + sh, py + 0.08f * ht, 0.06f * ht, hr_, 255);
        d_rect(s, P(-0.045f) + sh, py + 0.065f * ht, P(0.045f) + sh, py + 0.08f * ht, 0.006f * ht, 0x26A69A, 255);
    }
    if (k == 8) d_arc(s, P(0.05f), Q(0.58f), 0.20f * ht, 0.025f * ht, 3.6f, 5.9f, 0x795548, 255); /* Merida's bow on her back */
    if (hend[k] >= 0) {                                         /* the hair behind: a rounded fall, waves at its edges */
        float bot = hend[k] > 0 ? Q(hend[k]) : g, mid = hy + 0.12f * ht, sh = 1.3f * pr_sway * ht;   /* (its end swings) */
        if (k == 4 || bot - mid < 0.25f * ht) d_rect(s, P(-0.17f), hy - 0.06f * ht, P(0.17f), bot, 0.12f * ht, hr_, 255);   /* (to the ground, or short: still) */
        else {                                                  /* still at the head, its end swinging: a rounded top, a fall, a rounded end */
            d_rect(s, P(-0.17f), hy - 0.06f * ht, P(0.17f), mid + 0.12f * ht, 0.12f * ht, hr_, 255);
            d_quad(s, P(-0.17f), mid, P(0.17f), mid, P(0.17f) + sh, bot - 0.12f * ht, P(-0.17f) + sh, bot - 0.12f * ht, hr_, 255);
            d_rect(s, P(-0.17f) + sh, bot - 0.24f * ht, P(0.17f) + sh, bot, 0.12f * ht, hr_, 255);
        }
        if (k == 5 || k == 7 || k == 3)                         /* waves and curls */
            for (int i = 0; i < 4; i++) {
                float yy = hy + 0.08f * ht + i * (bot - hy - 0.1f * ht) / 3.0f, cs = sh * clampf((yy - mid) / (bot - mid), 0, 1);
                float cr = (k == 3 ? 0.032f : 0.042f) * ht;
                d_dot(s, P(-0.165f) + cs, yy, cr, hr_, 255); d_dot(s, P(0.165f) + cs, yy, cr, hr_, 255);
            }
        if (k == 4) {                                           /* Rapunzel: more of it on the ground, with flowers */
            d_rect(s, P(-0.42f), Q(0.05f), P(0.0f), g, 0.025f * ht, hr_, 255);
            d_dot(s, P(-0.42f), Q(0.035f), 0.04f * ht, hr_, 255);
            for (int i = 0; i < 4; i++) d_dot(s, P(-0.13f + (i & 1) * 0.26f), Q(0.62f - i * 0.14f), 0.022f * ht, i & 2 ? 0xFFFFFF : 0xF48FB1, 255);
        }
    }
    if (k == 8) for (int i = 0; i < 11; i++) {                  /* Merida: a mane of wild curls to the waist */
        float a = 3.3f + i * 0.30f, rr = 0.21f * ht;
        d_dot(s, x + rr * sxk * cosf(a), hy - 0.01f * ht - rr * 0.9f * sinf(a) * (sinf(a) < 0 ? 1 : -1), 0.07f * ht, hr_, 255);
    }
    if (k == 8) for (int i = 0; i < 4; i++) {
        d_dot(s, P(-0.19f + 0.02f * (i & 1)), hy + (0.10f + 0.07f * i) * ht, 0.06f * ht, hr_, 255);
        d_dot(s, P(0.19f - 0.02f * (i & 1)), hy + (0.10f + 0.07f * i) * ht, 0.06f * ht, hr_, 255);
    }
}
/* an arm, "a" raised (0: down, the hand at her waist .. 1: up by her head), its forearm leaning out by "wave" (-1..1);
 * side: -1, 1 */
/* drawn in two passes: "near" 0 the arm turned behind her (before her body), 1 the one in front; tc, tsn: her turn */
static void arm(struct scene *s, float x, float ht, float tc, float tsn, float ys, float yw, int side, float a, float wave, uint32_t skin, uint32_t slv, int bare, int near)
{
    float e = (float)side, a2 = a * a * (3 - 2 * a);           /* (eased up and down) */
    /* at rest the elbow hangs by her side, the hand in front of her waist; raised, the upper arm goes out and a little
     * up and the forearm stands from the elbow, swinging from it as a hand waves, the hand by her head.  Each point
     * across (l) and towards us (d), then turned */
    float el = e * (0.13f + 0.085f * a2), ed = 0.03f * (1 - a2), sy = ys + 0.04f * ht, ely = sy + (0.11f - 0.14f * a2) * ht;
    float th = (0.2f + 0.38f * wave) * a2, fl = 0.15f;          /* the forearm's lean from upright, outwards + */
    float ul = el + e * fl * sinf(th), uy = ely - fl * ht * cosf(th), ry = yw + 0.035f * ht;
    float hl = e * 0.03f + (ul - e * 0.03f) * a2, hd = 0.10f * (1 - a2), hy2 = ry + (uy - ry) * a2;
    float dep = (-el * tsn + ed * tc) + (-hl * tsn + hd * tc);  /* (towards us: in front of her or behind) */
    if ((dep > -0.04f) != near) return;
    float sx = PX(e * 0.095f, 0), elx = PX(el, ed), hx = PX(hl, hd);
    d_seg(s, sx, sy, elx, ely, 0.044f * ht, skin, 255);
    d_dot(s, elx, ely, 0.021f * ht, skin, 255);                 /* the elbow, round */
    d_seg(s, elx, ely, hx, hy2, 0.040f * ht, skin, 255);
    float pr = 0.032f * ht, ux = (hx - elx), uy2 = (hy2 - ely), un = fmaxf(1e-3f, sqrtf(ux * ux + uy2 * uy2)), o = e * tc < 0 ? -1.0f : 1.0f;
    ux /= un; uy2 /= un;
    d_dot(s, hx + ux * 0.01f * ht, hy2 + uy2 * 0.01f * ht, pr, skin, 255);   /* the palm, open */
    d_dot(s, hx - o * uy2 * 0.028f * ht, hy2 + o * ux * 0.028f * ht, 0.013f * ht, skin, 255);   /* the thumb, out */
    if (!bare) d_dot(s, PX(e * 0.085f, 0), ys + 0.03f * ht, 0.05f * ht, slv, 255);   /* her sleeve over the shoulder */
    pr_hand[side > 0][0] = hx; pr_hand[side > 0][1] = hy2;
}
/* a point on a round skirt of radius r (of her height) at "u" across it facing us, turned: where it shows, and whether
 * it is on the side towards us */
static int cyl(float u, float r, float *o)
{
    float ph = asinf(clampf(u / fmaxf(r, 1e-3f), -1, 1)) + pr_turn;
    *o = r * sinf(ph);
    return cosf(ph) > 0.1f;
}
struct expression { float look, tilt, blink, wink, smile, kiss; };

static void princess(struct scene *s, float x, float g, float ht, int k, struct expression f)
{
    static const uint32_t gown[NPRINCESS] = { 0x8FD3EE, 0x5E9BE0, 0x26A69A, 0xF4C430, 0xB388EB, 0xFF8FB1, 0x6FB33F, 0xE8D2A6, 0x2E6E5E,
                                              0x2C3E70, 0x4E8C9E, 0x3CC7C0, 0xFFE066, 0xF48FB1, 0xFFB300, 0x9EE6EE };
    static const uint32_t hair[NPRINCESS] = { 0xF4EBD0, 0xF7D774, 0xE53935, 0x6D4C41, 0xF7D774, 0xF5D06B, 0x2B2220, 0x2B2220, 0xD4561C,
                                              0xB5562B, 0x1E1A1A, 0x1E1A1A, 0x1A1414, 0xF7D774, 0xA0522D, 0xF3EBCF };
    static const float flare[NPRINCESS] = { 0.13f, 0.21f, 0, 0.21f, 0.17f, 0.19f, 0.19f, 0.14f, 0.13f, 0.17f, 0.15f, 0, 0.20f, 0.21f, 0.19f, 0.22f };   /* the skirt's half-width at the hem */
    uint32_t gw = gown[k], gd = gfx_scale(gw, 0.80f), gl = gfx_mix(gw, 0xFFFFFF, 0.45f), hr_ = hair[k], hd = gfx_mix(hr_, 0x8D6E4A, 0.30f);
    uint32_t skin = k == 6 ? 0x9A6440 : k == 7 ? 0xC68642 : k == 11 ? 0xC98E5F : k == 12 || k == 15 ? 0xFBE1D2 : 0xF6CFAE, sd = gfx_scale(skin, 0.90f);
    /* turned: her body narrows only as far as its own depth (sxk); the skirt and her head are round and keep their width */
    float tc = cosf(pr_turn), tsn = sinf(pr_turn), sxk = (tc < 0 ? -1 : 1) * sqrtf(tc * tc + 0.36f * tsn * tsn);
    float hy = Q(0.79f), hr = 0.15f * ht, yw = Q(0.50f), ys = Q(0.63f);   /* head centre and radius, waist, shoulders */
    int bare = k == 2 || k == 7 || k == 11;                     /* no sleeves: Ariel's shells, Moana's and Jasmine's tops */
    uint32_t bod = k == 14 ? 0xFFCA28 : k == 15 ? 0x7FD6E0 : k == 9 ? 0x2B2B3A : k == 10 ? 0xF4A7B9 : k == 12 ? 0x2350A8 : gd;   /* bodice and sleeves */
    uint32_t slv = k == 14 ? 0xFFE082 : k == 9 ? 0x2B2B3A : k == 10 ? 0xF8D3DC : k == 12 ? 0x3D6FD0 : gl;

    int back = cosf(pr_turn) < 0;
    float hb = x - 0.045f * ht * tsn;                           /* (her hair's fall hangs behind her head as she turns) */
    if (!back) behind(s, hb, g, ht, sxk, k, hy, ys, hr_);
    for (int e = -1; e <= 1; e += 2)                            /* an arm turned behind her */
        arm(s, x, ht, tc, tsn, ys, yw, e, e == pr_side ? pr_arm : pr_arm2, e == pr_side ? pr_wave : pr_wave2, skin, slv, bare, 0);

    if (k == 2) {                                               /* Ariel: a tail curving to a fluke */
        d_quad(s, P(-0.075f), yw, P(0.075f), yw, P(0.085f), Q(0.30f), P(-0.085f), Q(0.30f), gw, 255);
        d_quad(s, P(-0.085f), Q(0.30f), P(0.085f), Q(0.30f), P(0.05f), Q(0.12f), P(-0.04f), Q(0.12f), gw, 255);
        for (int i = 0; i < 3; i++) d_arc(s, x, Q(0.44f - i * 0.10f), 0.06f * ht, 0.012f * ht, 0.5f, 2.6f, gd, 200);   /* scales */
        d_tri(s, P(0.0f), Q(0.14f), P(-0.17f), g, P(0.0f), Q(0.03f), 0x4DB6AC, 255);
        d_tri(s, P(0.0f), Q(0.14f), P(0.17f), g, P(0.0f), Q(0.03f), 0x4DB6AC, 255);
    } else if (k == 11) {                                       /* Jasmine: billowing trousers gathered at the ankles */
        for (int e = -1; e <= 1; e += 2) {                      /* each leg: from the waist out to a billow, in to the ankle */
            float cx = P(0.065f * e), by = Q(0.22f), bw = 0.072f * ht;
            d_quad(s, P(0.004f * e), yw - 0.01f * ht, P(0.085f * e), yw - 0.01f * ht, cx + e * bw, by, cx - e * bw, by, gw, 255);
            d_dot(s, cx, by, bw, gw, 255);
            d_quad(s, cx - bw, by, cx + bw, by, P(0.035f * e) + 0.032f * ht, Q(0.07f), P(0.035f * e) - 0.032f * ht, Q(0.07f), gw, 255);
            d_seg(s, P(0.03f * e), yw + 0.05f * ht, cx + e * 0.02f * ht, by + 0.03f * ht, 0.012f * ht, gd, 150);   /* a fold */
            d_rect(s, P(0.035f * e) - 0.035f * ht, Q(0.075f), P(0.035f * e) + 0.035f * ht, Q(0.05f), 0.01f * ht, 0xFFC107, 255);   /* cuffs */
            d_rect(s, P(0.035f * e) - 0.035f * ht, Q(0.05f), P(0.035f * e) + 0.045f * ht, g, 0.02f * ht, 0x26A69A, 255);   /* slippers */
        }
    } else {                                                    /* a bell skirt in bands, waist to hem */
#define PS(f) (x + (f) * ht)                                 /* (round: as wide whichever way she faces) */
        /* the hem swings (sw) and each side breathes a little out and in, out of step */
        float f = flare[k] * pr_flare, y0 = yw, w0 = 0.065f, sw = pr_sway * ht, x0s = 0;
        float bl = 1 + 0.035f * sinf(pr_t / 340), br = 1 + 0.035f * sinf(pr_t / 340 + 1.9f);
        for (int i = 1; i <= 4; i++) {
            float t = i / 4.0f, w1 = 0.065f + (f - 0.065f) * sqrtf(t), y1 = yw + (g - yw) * t, x1s = sw * t * t;
            d_quad(s, PS(-w0 * (w0 > 0.07f ? bl : 1)) + x0s, y0 - 0.5f, PS(w0 * (w0 > 0.07f ? br : 1)) + x0s, y0 - 0.5f, PS(w1 * br) + x1s, y1, PS(-w1 * bl) + x1s, y1, gw, 255);
            y0 = y1; w0 = w1; x0s = x1s;
        }
        d_quad(s, PS(-0.02f), yw, PS(0.02f), yw, PS(0.5f * f) + sw, g, PS(0.25f * f) + sw, g, gl, 90);   /* light on one side (the light stays) */
        for (int i = 0; i < 5; i++) {                           /* folds all round, going round as she turns: those facing us */
            float ph = 0.55f + i * 1.2566f + pr_turn, cs = cosf(ph);
            if (cs > 0.12f) d_seg(s, PS(0.035f * sinf(ph)), yw + 0.04f * ht, PS(0.9f * f * sinf(ph)) + sw, Q(0.02f), 0.012f * ht, gd, (int)(160 * fminf(1, cs * 2)));
        }
        int n = (int)(f * 2 / 0.05f);                           /* the hem, scalloped, rippling */
        for (int i = 0; i <= n; i++) {
            float u = -f + 0.01f + i * (2 * f - 0.02f) / n;
            d_dot(s, PS(u * (u < 0 ? bl : br)) + sw, Q(0.012f) + 0.005f * ht * sinf(pr_t / 160 + i * 0.9f), 0.026f * ht, k == 7 ? 0xD84315 : gl, 255);
        }
        if (k == 6) for (int i = 0; i < 4; i++) d_tri(s, PS(-f + 0.03f + i * 0.5f * f), Q(0.13f), PS(-f + 0.03f + (i + 1) * 0.5f * f), Q(0.13f), PS(-f + 0.03f + (i + 0.5f) * 0.5f * f), Q(0.03f), gd, 255);   /* Tiana: petals */
        float cu;                                               /* (what is on its front goes round with her) */
        if (k == 9) for (int i = 0; i < 3; i++) if (cyl(-0.10f + 0.10f * i, 0.8f * f, &cu)) d_dot(s, PS(cu) + sw, Q(0.09f), 0.018f * ht, 0xE57373, 255);   /* Anna: rosemaling on the hem */
        if (k == 0) for (int i = 0; i < 5; i++) if (cyl(-0.09f + 0.045f * i, 0.75f * f, &cu)) sparkle(s, PS(cu) + sw, Q(0.10f + 0.07f * (i & 1) + 0.03f * i), 0.018f * ht, 0xFFFFFF);   /* Elsa: frost */
        if (k == 13) d_quad(s, PS(-0.11f), Q(0.36f), PS(0.11f), Q(0.36f), PS(0.16f), Q(0.30f), PS(-0.16f), Q(0.30f), gd, 255);   /* Peach: a deeper pink panel round her hips */
        if (k == 14) d_quad(s, PS(-0.17f), Q(0.12f), PS(0.17f), Q(0.12f), PS(0.19f), Q(0.035f), PS(-0.19f), Q(0.035f), 0xF57C00, 255);   /* Daisy: an orange band at the hem */
        if (k == 15) for (int i = 0; i < 4; i++) if (cyl(-0.12f + 0.08f * i, 0.8f * f, &cu)) sparkle(s, PS(cu) + sw, Q(0.08f + 0.06f * (i & 1) + 0.04f * i), 0.016f * ht, 0xFFF59D);   /* Rosalina: stars on it */
    }

#undef PS
    d_rect(s, P(-0.026f), hy + 0.6f * hr, P(0.026f), ys + 0.02f * ht, 0.01f * ht, sd, 255);   /* the neck */
    if (bare) d_rect(s, P(-0.085f), ys, P(0.085f), yw, 0.04f * ht, skin, 255);           /* shoulders and middle */
    else d_dot(s, PX(0, 0.03f), ys + 0.004f * ht, 0.05f * ht, skin, 255);              /* a neckline */
    if (k == 2) { d_dot(s, P(-0.035f), ys + 0.05f * ht, 0.035f * ht, 0x8E5BD6, 255); d_dot(s, P(0.035f), ys + 0.05f * ht, 0.035f * ht, 0x8E5BD6, 255); }
    else if (k == 7) d_rect(s, P(-0.075f), ys + 0.025f * ht, P(0.075f), ys + 0.085f * ht, 0.02f * ht, 0xD84315, 255);   /* Moana: a red top */
    else if (k == 11) {                                         /* Jasmine: a short top off the shoulders */
        d_rect(s, P(-0.08f), ys + 0.025f * ht, P(0.08f), ys + 0.075f * ht, 0.02f * ht, gw, 255);
        d_dot(s, P(-0.09f), ys + 0.04f * ht, 0.03f * ht, gw, 255); d_dot(s, P(0.09f), ys + 0.04f * ht, 0.03f * ht, gw, 255);
    }
    else {                                                      /* the bodice, its neckline a sweetheart */
        for (int pass = 0; pass < 2; pass++) {                  /* puffed sleeves: one turned away behind her bodice */
            if (pass) {
                d_quad(s, P(-0.075f), ys + 0.02f * ht, P(0.075f), ys + 0.02f * ht, P(0.055f), yw + 0.01f * ht, P(-0.055f), yw + 0.01f * ht, bod, 255);
                if (!back) { d_dot(s, PX(-0.022f, 0.05f), ys + 0.018f * ht, 0.024f * ht, skin, 255); d_dot(s, PX(0.022f, 0.05f), ys + 0.018f * ht, 0.024f * ht, skin, 255); }
            }
            for (int e = -1; e <= 1; e += 2) {
                if ((-e * 0.085f * tsn > -0.02f) != pass) continue;
                d_dot(s, PX(0.085f * e, 0), ys + 0.03f * ht, 0.048f * ht, slv, 255);
                if (k == 12) d_seg(s, PX(0.10f * e, 0), ys + 0.01f * ht, PX(0.08f * e, 0), ys + 0.06f * ht, 0.012f * ht, 0xD32F2F, 255);   /* Snow White: red slashes in them */
            }
        }
        if (k == 9 && !back) for (int i = 0; i < 3; i++) d_dot(s, PX(-0.03f + 0.03f * i, 0.06f), ys + 0.07f * ht, 0.010f * ht, 0xE57373, 255);   /* Anna: embroidery */
    }
    if (k == 10) d_rect(s, P(-0.07f), yw - 0.025f * ht, P(0.07f), yw + 0.02f * ht, 0.01f * ht, 0xD32F2F, 255);   /* Mulan: a wide red sash */
    else d_rect(s, P(-0.06f), yw - 0.012f * ht, P(0.06f), yw + 0.012f * ht, 0.01f * ht, k == 8 ? 0xC9A227 : k == 7 ? 0x6D4C41 : k == 11 ? 0xFFC107 : gfx_mix(gw, 0xFFD54F, 0.6f), 255);   /* the sash */
    for (int e = -1; e <= 1; e += 2)                            /* arms down, the hands together in front (raised: last, below) */
        if ((e == pr_side ? pr_arm : pr_arm2) <= 0.01f) arm(s, x, ht, tc, tsn, ys, yw, e, 0, 0, skin, slv, bare, 1);
    if (k == 3 && !back && pr_arm <= 0.01f && pr_arm2 <= 0.01f) {   /* Belle: a rose in her hands */
        d_seg(s, PX(0.01f, 0.11f), yw + 0.04f * ht, PX(0.05f, 0.11f), Q(0.60f), 0.012f * ht, 0x2E7D32, 255);
        d_dot(s, PX(0.035f, 0.11f), Q(0.55f), 0.014f * ht, 0x43A047, 255);
        d_dot(s, PX(0.055f, 0.11f), Q(0.62f), 0.034f * ht, 0xE53935, 255);
        d_dot(s, PX(0.055f, 0.11f), Q(0.62f), 0.016f * ht, 0xB71C1C, 255);
    }
    float fx = PX(0, 0.055f);                                   /* (her front, turned) */
    if (k == 1) d_seg(s, P(-0.026f), ys - 0.035f * ht, P(0.026f), ys - 0.035f * ht, 0.014f * ht, 0x1E3A6E, 255);   /* Cinderella: a choker */
    if (k == 7 && !back) d_dot(s, fx, ys + 0.005f * ht, 0.022f * ht, 0x4FC3F7, 255);      /* Moana: the necklace */
    if (k == 13 && !back) { d_dot(s, fx, ys + 0.03f * ht, 0.024f * ht, 0xFFC107, 255); d_dot(s, fx, ys + 0.03f * ht, 0.016f * ht, 0x42A5F5, 255); }   /* Peach: a blue brooch */
    if (k == 14 && !back) {                                     /* Daisy: a flower brooch */
        for (int i = 0; i < 5; i++) d_dot(s, fx + 0.016f * ht * cosf(i * 1.2566f), ys + 0.03f * ht + 0.016f * ht * sinf(i * 1.2566f), 0.012f * ht, 0x4DD0C8, 255);
        d_dot(s, fx, ys + 0.03f * ht, 0.009f * ht, 0xFFF59D, 255);
    }
    if (k == 15 && !back) sparkle(s, fx, ys + 0.03f * ht, 0.022f * ht, 0xFFE082);  /* Rosalina: a star brooch */
    if (k == 15 && !back && pr_arm <= 0.01f && pr_arm2 <= 0.01f) {   /* Rosalina: her star wand in her hands */
        d_seg(s, PX(0.015f, 0.11f), yw + 0.04f * ht, PX(0.11f, 0.11f), Q(0.66f), 0.012f * ht, 0xFFE082, 255);
        sparkle(s, PX(0.115f, 0.11f), Q(0.68f), 0.04f * ht, 0xFFD54F);
    }
    if (back) behind(s, hb, g, ht, sxk, k, hy, ys, hr_);        /* her back to us: her hair and cape over her */

    x += ht * 0.022f * f.tilt * tc;
    d_dot(s, x, hy - 0.015f * ht, 1.08f * hr, hr_, 255);        /* hair round the head */
    if (k == 12) {                                              /* Snow White: a bob, and a high white collar in front of it */
        d_rect(s, P(-0.165f), hy - 0.06f * ht, P(0.165f), hy + 0.10f * ht, 0.07f * ht, hr_, 255);
        if (tc > 0.85f) d_quad(s, P(-0.04f), ys + 0.01f * ht, P(0.04f), ys + 0.01f * ht, P(0.18f), hy + 0.03f * ht, P(-0.18f), hy + 0.03f * ht, 0xFFFFFF, 255);   /* (behind her bob: from the back and side on, hidden; side on it stuck out past her face) */
    }
    if (!back && ((k < 9 && k != 0 && k != 1 && k != 6) || k == 13 || k == 15)) {         /* locks falling in front of the shoulders */
        for (int e = -1; e <= 1; e += 2) if (-e * 0.12f * tsn + 0.05f * tc > -0.01f)   /* (one turned away: behind her) */
            d_seg(s, PX(0.12f * e, 0.05f), hy, PX(0.13f * e, 0.05f) + 0.4f * pr_sway * ht, ys + 0.06f * ht, 0.05f * ht, hr_, 255);
    }
    if (k == 14) for (int e = -1; e <= 1; e += 2)               /* Daisy: her bob flipped out at the ends */
        d_tri(s, PX(0.14f * e, 0), Q(0.60f), PX(0.20f * e, 0) + 0.5f * pr_sway * ht, Q(0.55f), PX(0.12f * e, 0) + 0.5f * pr_sway * ht, Q(0.55f), hr_, 255);
    if (k == 0 && !back && -0.11f * tsn + 0.05f * tc > -0.01f) {   /* Elsa: a braid over the shoulder, its plaits crossing */
        float bs = 0.7f * pr_sway * ht;                         /* (its end swinging) */
        d_seg(s, PX(0.10f, 0.05f), hy + 0.06f * ht, PX(0.125f, 0.05f) + bs, Q(0.42f), 0.055f * ht, hr_, 255);
        for (int i = 0; i < 5; i++) {
            float by = hy + (0.10f + 0.07f * i) * ht, bx = PX(0.104f + 0.0055f * i, 0.05f) + bs * (i + 1) / 5.5f;
            d_seg(s, bx - 0.022f * ht, by - 0.012f * ht, bx + 0.010f * ht, by + 0.018f * ht, 0.008f * ht, hd, 255);
        }
        d_dot(s, PX(0.127f, 0.05f) + bs, Q(0.41f), 0.018f * ht, 0x81D4FA, 255);   /* its tie */
    }
    if (k == 9) for (int e = -1; e <= 1; e += 2) {              /* Anna: two braids, one over each shoulder (from the back: down her sides) */
        if (!back && -e * 0.115f * tsn + 0.05f * tc < -0.01f) continue;
        float bs = 0.6f * pr_sway * ht;
        d_seg(s, PX(0.11f * e, 0.05f), hy + 0.05f * ht, PX(0.12f * e, 0.05f) + bs, Q(0.50f), 0.048f * ht, hr_, 255);
        for (int i = 0; i < 4; i++) {
            float by = hy + (0.09f + 0.065f * i) * ht, bx = PX((0.112f + 0.002f * i) * e, 0.05f) + bs * (i + 1) / 4.5f;
            d_seg(s, bx - 0.019f * ht, by - 0.011f * ht, bx + 0.009f * ht, by + 0.016f * ht, 0.007f * ht, hd, 255);
        }
        d_dot(s, PX(0.12f * e, 0.05f) + bs, Q(0.50f), 0.016f * ht, 0x4CAF50, 255);
    }
    /* the head is round: turned, her face goes round it (a smaller disc moving to its edge), the eyes, cheeks and smile
     * on the ball of it, the far eye gone round; what sits on her face (bangs, a fringe, a headband) goes with it */
    float x0 = x, sxk0 = sxk, fr = 1 - 0.25f * fabsf(tsn);
    if (k == 1 || k == 6 || k == 10) d_dot(s, x, hy - 0.17f * ht, 0.08f * ht, hr_, 255); /* an updo */
    if (k == 3) d_dot(s, x, hy - 0.15f * ht, 0.06f * ht, hd, 255);                       /* Belle: half up */
    x += 0.36f * hr * tsn; sxk = (tc < 0 ? -1 : 1) * fmaxf(0.5f, fabsf(tc));
    if (!back) {
        d_dot(s, x, hy + 0.01f * ht, fr * hr, skin, 255);       /* the face */
        d_arc(s, x, hy + 0.015f * ht, 0.80f * fr * hr, 0.50f * fr * hr, 3.30f, 6.12f, hr_, 255);   /* bangs */
    }
    if (back) for (int e = -1; e <= 1; e++)                    /* the back of her head: strands from the crown, not a bare ball */
        d_seg(s, x0 + e * 0.30f * hr, hy - 0.80f * hr, x0 + e * 0.55f * hr, hy + 0.75f * hr, 0.014f * ht, gfx_scale(hr_, 0.72f), 255);
    if (!back && (k == 0 || k == 4)) d_tri(s, P(-0.02f), hy - 0.13f * ht, P(-0.12f), hy - 0.02f * ht, P(0.06f), hy - 0.08f * ht, hr_, 255);   /* swept to one side */
    if (k == 10) {                                              /* Mulan: a comb through her bun, a blossom beside it */
        d_seg(s, P(-0.10f), hy - 0.20f * ht, P(0.10f), hy - 0.14f * ht, 0.016f * ht, 0xF06292, 255);
        d_dot(s, P(0.10f), hy - 0.14f * ht, 0.022f * ht, 0xF8BBD0, 255);
    }
    for (int e = -1; e <= 1; e += 2) {                          /* eyes with a shine and lashes, on the ball of her head */
        float pe = e * 0.36f + pr_turn, ce = cosf(pe), pc = e * 0.64f + pr_turn;
        float tilt = e * 0.013f * ht * f.tilt * tc;
        if (!back && cosf(pc) > 0.15f)
            d_dot(s, x0 + hr * sinf(pc), hy + 0.075f * ht + tilt, 0.026f * ht, 0xF48A8A, 120 + 100 * f.smile);
        if (back || ce < 0.2f) continue;
        float ex = x0 + hr * sinf(pe) + 0.014f * ht * f.look * ce, ey = hy + 0.025f * ht + tilt;
        float ew = 0.018f * ht * fmaxf(0.45f, ce);
        float lid = 1 - fmaxf(f.blink, e > 0 ? f.wink : 0);
        if (lid < 0.25f) {
            d_arc(s, ex, ey + ew, ew * 1.2f, 0.013f * ht, 3.6f, 5.82f, 0x2B1E1E, 255);
        } else {
            float eh = 0.027f * ht * lid;
            d_rect(s, ex - ew, ey - eh, ex + ew, ey + eh, fminf(ew, eh), 0x2B1E1E, 255);
            d_dot(s, ex - 0.006f * ht * ce, ey - 0.010f * ht * lid, 0.008f * ht * lid, 0xFFFFFF, 255);
            d_seg(s, ex + 0.010f * e * ht * ce, ey - 0.7f * eh, ex + 0.027f * e * ht * ce, ey - eh, 0.008f * ht, 0x2B1E1E, 255);
        }
    }
    if (!back) {
        float mx = x0 + 0.9f * hr * tsn - f.tilt * 0.01f * ht * tc, my = hy + 0.07f * ht;
        float r = (0.035f + 0.01f * f.smile) * ht * fmaxf(0.4f, tc);
        if (f.kiss > 0.5f) d_dot(s, mx, my + 0.02f * ht, 0.018f * ht, 0xC2453A, 255);
        else {
            if (f.smile > 0.5f) d_dot(s, mx, my + 0.02f * ht, r * 0.55f * f.smile, 0xA63445, 255);
            d_arc(s, mx, my, r * (1 - f.kiss), 0.012f * ht, 0.35f, 2.79f, 0xC2453A, 255);
        }
    }
    if (!back && k == 15) {                                     /* Rosalina: her hair swept down over one eye */
        d_tri(s, P(-0.04f), hy - 0.13f * ht, P(0.15f), hy - 0.06f * ht, P(0.10f), hy + 0.06f * ht, hr_, 255);
        d_tri(s, P(0.15f), hy - 0.06f * ht, P(0.13f), hy + 0.10f * ht, P(0.10f), hy + 0.06f * ht, hr_, 255);
    }
    if (k == 11) {                                              /* Jasmine: a headband with a jewel, gold earrings */
        d_arc(s, x, hy + 0.015f * ht, 0.96f * hr, 0.10f * hr, 3.45f, 5.97f, 0x26A69A, 255);
        d_dot(s, x, hy - 0.13f * ht, 0.022f * ht, 0x29B6F6, 255);
        for (int e = -1; e <= 1; e += 2) if (cosf(e * 1.4f + pr_turn) > -0.25f) d_dot(s, x0 + 0.95f * hr * sinf(e * 1.4f + pr_turn), hy + 0.07f * ht, 0.016f * ht, 0xFFC107, 255);
    } else if (k == 12) {                                       /* Snow White: a red headband and its bow */
        d_arc(s, x, hy + 0.015f * ht, 0.96f * hr, 0.10f * hr, 3.45f, 5.97f, 0xD32F2F, 255);
        float bx = P(0.09f), by = hy - 0.12f * ht;
        d_tri(s, bx, by, bx - 0.06f * ht, by - 0.04f * ht, bx - 0.05f * ht, by + 0.03f * ht, 0xD32F2F, 255);
        d_tri(s, bx, by, bx + 0.06f * ht, by - 0.04f * ht, bx + 0.05f * ht, by + 0.03f * ht, 0xD32F2F, 255);
        d_dot(s, bx, by, 0.016f * ht, 0xB71C1C, 255);
    } else if (k == 7) {                                        /* Moana: a flower behind the ear */
        float fx = x0 + hr * sinf(0.93f + pr_turn), fy = hy + 0.01f * ht;
        for (int i = 0; i < 5; i++) d_dot(s, fx + 0.025f * ht * cosf(i * 1.2566f), fy + 0.025f * ht * sinf(i * 1.2566f), 0.02f * ht, 0xFFF3F6, 255);
        d_dot(s, fx, fy, 0.014f * ht, 0xFFC107, 255);
    } else if (k >= 13) {                                       /* a crown: Peach gold, Daisy gold with a flower, Rosalina silver with a star */
        float ty = hy - 0.12f * ht;
        uint32_t cc = k == 15 ? 0xE0E6EE : 0xFFC107, jw = k == 13 ? 0xE53935 : k == 14 ? 0x26C6DA : 0x4FC3F7;
        d_rect(s, P(-0.065f), ty - 0.035f * ht, P(0.065f), ty + 0.012f * ht, 0.006f * ht, cc, 255);
        for (int i = 0; i < 3; i++) d_tri(s, P(-0.065f + 0.0433f * i), ty - 0.03f * ht, P(-0.0217f + 0.0433f * i), ty - 0.03f * ht, P(-0.0433f + 0.0433f * i), ty - 0.075f * ht, cc, 255);
        d_dot(s, x, ty - 0.012f * ht, 0.016f * ht, jw, 255);
        if (k == 13) { d_dot(s, P(-0.045f), ty - 0.012f * ht, 0.01f * ht, 0x42A5F5, 255); d_dot(s, P(0.045f), ty - 0.012f * ht, 0.01f * ht, 0x42A5F5, 255); }
        if (k == 15) sparkle(s, x, ty - 0.10f * ht, 0.03f * ht, 0xFFE082);
        if (!back) {                                            /* earrings */
            uint32_t ec = k == 13 ? 0x42A5F5 : k == 14 ? 0x4DD0C8 : 0xFFE082;
            for (int e = -1; e <= 1; e += 2) if (cosf(e * 1.4f + pr_turn) > -0.25f) d_dot(s, x0 + 0.95f * hr * sinf(e * 1.4f + pr_turn), hy + 0.07f * ht, 0.016f * ht, ec, 255);
        }
    } else if (k < 8) {                                         /* a little tiara (Merida, Anna and Mulan wear none) */
        float ty = hy - 0.115f * ht;
        d_rect(s, P(-0.07f), ty - 0.008f * ht, P(0.07f), ty + 0.008f * ht, 0.008f * ht, 0xFFC107, 255);
        d_tri(s, P(-0.065f), ty, P(-0.025f), ty, P(-0.045f), ty - 0.05f * ht, 0xFFC107, 255);
        d_tri(s, P(-0.03f), ty, P(0.03f), ty, x, ty - 0.075f * ht, 0xFFC107, 255);
        d_tri(s, P(0.025f), ty, P(0.065f), ty, P(0.045f), ty - 0.05f * ht, 0xFFC107, 255);
        d_dot(s, x, ty - 0.022f * ht, 0.016f * ht, k == 0 ? 0x81D4FA : 0xFF4F81, 255);
    }
    x = x0; sxk = sxk0;
    for (int e = -1; e <= 1; e += 2) {                          /* the raised arms: in front of everything */
        float a = e == pr_side ? pr_arm : pr_arm2, wv = e == pr_side ? pr_wave : pr_wave2;
        if (a > 0.01f) arm(s, x, ht, tc, tsn, ys, yw, e, a, wv, skin, slv, bare, 1);
    }
    if (pr_parasol > 0) {                                       /* Peach's parasol, held up by its crook over her head */
        float o = pr_parasol, hx = pr_hand[pr_side > 0][0], hy3 = pr_hand[pr_side > 0][1];
        /* opening as an umbrella does: furled, a slim cone down the shaft; the ribs lifting, the cone spreads into a dome */
        float px = hx - pr_side * 0.06f * ht * o, py = hy3 - 0.30f * ht, rx = (0.025f + 0.175f * o) * ht, ry = (0.02f + 0.11f * o) * ht;
        float dr = (1 - o) * 0.14f * ht, tw = (0.012f + 0.008f * o) * ht;   /* (how far the edge still hangs down; the cone's foot) */
        uint32_t cv = 0xF8BBD0, rb = 0xEC6FA0;
        d_seg(s, px, py - ry - 0.035f * ht, hx, hy3 + 0.02f * ht, 0.011f * ht, 0x8D6E63, 255);   /* the shaft, tip to crook */
        d_arc(s, hx + pr_side * 0.022f * ht, hy3 + 0.02f * ht, 0.022f * ht, 0.012f * ht, 0, 3.1416f, 0x8D6E63, 255);   /* its crook */
        for (int i = 0; i < 12; i++) {                          /* the canopy's top: a low dome, wedges overlapping (no seams) */
            float a0 = 3.1416f + i * 0.2618f, a1 = fminf(6.2832f, a0 + 0.36f);
            d_tri(s, px, py, px + rx * cosf(a0), py + ry * sinf(a0), px + rx * cosf(a1), py + ry * sinf(a1), cv, 255);
        }
        if (dr > 0.5f) d_quad(s, px - rx, py - 0.5f, px + rx, py - 0.5f, px + tw, py + dr, px - tw, py + dr, cv, 255);   /* still furled below */
        for (int i = 0; i < 5; i++) {                           /* its ribs, from the tip out to points along the edge */
            float u = -1 + i * 0.5f, ex = px + rx * u + (px + tw * u - (px + rx * u)) * (1 - o), ey = py + 0.012f * ht * o + dr;
            float mx = px + rx * 0.62f * u, my = py - ry * sqrtf(fmaxf(0, 1 - 0.62f * 0.62f * u * u)) * 0.92f;
            if (i && i < 4) { d_seg(s, px, py - ry, mx, my, 0.007f * ht, rb, 255); d_seg(s, mx, my, ex, ey, 0.007f * ht, rb, 255); }
            if (o > 0.6f) d_tri(s, ex - 0.02f * ht * o, ey - 0.016f * ht, ex + 0.02f * ht * o, ey - 0.016f * ht, ex, ey, rb, 255);   /* a point */
        }
        d_dot(s, px, py - ry - 0.035f * ht, 0.012f * ht, rb, 255); /* the tip */
        d_dot(s, hx, hy3, 0.03f * ht, skin, 255);               /* her hand round the shaft */
    }
    if (k == 4 && -0.105f * tsn > -0.03f) {                    /* Rapunzel: her little chameleon on her shoulder (turned away: behind her) */
        float cy = ys - 0.035f * ht, o = tc < 0 ? -1.0f : 1.0f;   /* (o: which way he faces) */
        uint32_t gc = 0x7CC242, gk = 0x5A9E2E;
        d_arc(s, PX(0.045f, 0), cy + 0.012f * ht, 0.016f * ht, 0.009f * ht, o > 0 ? 1.2f : -1.0f, o > 0 ? 5.6f : 3.4f, gk, 255);   /* the tail, curled */
        d_rect(s, PX(0.055f, 0), cy - 0.017f * ht, PX(0.135f, 0), cy + 0.015f * ht, 0.016f * ht, gc, 255);   /* the body */
        d_rect(s, PX(0.07f, 0), cy + 0.002f * ht, PX(0.125f, 0), cy + 0.015f * ht, 0.007f * ht, 0xC5E86C, 255);   /* his belly */
        d_seg(s, PX(0.075f, 0), cy + 0.01f * ht, PX(0.07f, 0), cy + 0.028f * ht, 0.008f * ht, gk, 255);   /* feet, gripping */
        d_seg(s, PX(0.12f, 0), cy + 0.01f * ht, PX(0.125f, 0), cy + 0.028f * ht, 0.008f * ht, gk, 255);
        d_dot(s, PX(0.15f, 0), cy - 0.012f * ht, 0.024f * ht, gc, 255);   /* the head */
        d_dot(s, PX(0.153f, 0), cy - 0.02f * ht, 0.015f * ht, 0xFFFFFF, 255);   /* a big round eye */
        d_dot(s, PX(0.153f, 0) + o * 0.004f * ht, cy - 0.02f * ht, 0.008f * ht, 0x1A1A1A, 255);
        d_arc(s, PX(0.157f, 0), cy - 0.004f * ht, 0.010f * ht, 0.004f * ht, o > 0 ? 0.2f : 1.4f, o > 0 ? 1.7f : 2.9f, gk, 255);   /* a grin */
    }
}
#undef P
#undef PX
#undef Q
/* her companion or effect, drawn beside her as she crosses: Merida's horse, Moana's waves, Elsa's snow, and so on */
static void princess_prop(struct scene *s, float x, float g, float ht, int k, int dir, float e)
{
    float t = e / 1000.0f;
    switch (k) {
    case 0:                                                     /* Elsa: snowflakes drifting after her */
        for (int i = 0; i < 5; i++) {
            float f = fmodf(t * 0.4f + i * 0.2f, 1);
            sparkle(s, x - dir * (0.2f + i * 0.18f) * ht, g - 0.9f * ht + f * 0.8f * ht, 0.05f * ht, 0xCFE8FF);
        }
        break;
    case 1: {                                                   /* Cinderella: a pumpkin carriage behind */
        float px = x - dir * 0.9f * ht;
        d_dot(s, px, g - 0.22f * ht, 0.24f * ht, 0xF57C00, 255);
        d_seg(s, px, g - 0.44f * ht, px, g - 0.52f * ht, 0.05f * ht, 0x6D4C41, 255);
        d_dot(s, px - 0.14f * ht, g, 0.07f * ht, 0x5D4037, 255); d_dot(s, px + 0.14f * ht, g, 0.07f * ht, 0x5D4037, 255);
        break;
    }
    case 2:                                                     /* Ariel: bubbles rising */
        for (int i = 0; i < 5; i++) {
            float f = fmodf(t * 0.5f + i * 0.2f, 1);
            d_arc(s, x + (i - 2) * 0.12f * ht, g - 0.3f * ht - f * 0.9f * ht, 0.05f * ht, 0.015f * ht, 0, 6.2832f, 0x9FD8EF, 200);
        }
        break;
    case 3:                                                     /* Belle: her rose is in her hands (princess()) */
        break;
    case 4: {                                                   /* Rapunzel: a floating lantern above */
        float lx = x + dir * 0.3f * ht, ly = g - 1.25f * ht - 0.05f * ht * sinf(t * 2);
        d_rect(s, lx - 0.09f * ht, ly - 0.12f * ht, lx + 0.09f * ht, ly + 0.10f * ht, 0.03f * ht, 0xFFB74D, 255);
        d_dot(s, lx, ly, 0.05f * ht, 0xFFF3C4, 255);
        break;
    }
    case 5:                                                     /* Aurora: fairy sparkles around */
        for (int i = 0; i < 4; i++) {
            float a = t * 2 + i * 1.57f;
            sparkle(s, x + 0.3f * ht * cosf(a), g - 0.7f * ht + 0.25f * ht * sinf(a), 0.05f * ht, i % 2 ? 0xFF8FB1 : 0x8FB1FF);
        }
        break;
    case 6: {                                                   /* Tiana: a frog on a lily pad at her feet (leaping: princess_act) */
        if (fun.pw_on && fun.pw_phase == 1 && !fun.pw_dance) break;   /* (leaping: princess_act) */
        float fx = x + (pr_leapt ? dir : -dir) * 0.5f * ht;     /* behind her; over her head, in front of her for good */
        d_dot(s, fx, g - 0.02f * ht, 0.16f * ht, 0x4CAF50, 255);
        d_dot(s, fx, g - 0.16f * ht, 0.10f * ht, 0x66BB6A, 255);
        d_dot(s, fx - 0.05f * ht, g - 0.24f * ht, 0.035f * ht, 0xFFFFFF, 255); d_dot(s, fx + 0.05f * ht, g - 0.24f * ht, 0.035f * ht, 0xFFFFFF, 255);
        break;
    }
    case 7:                                                     /* Moana: waves rolling at her feet */
        for (int i = 0; i < 3; i++) {
            float wx = x - dir * (i * 0.35f) * ht + 0.1f * ht * sinf(t * 3 + i);
            d_arc(s, wx, g - 0.02f * ht, 0.18f * ht, 0.04f * ht, 3.34f, 6.08f, 0x4FC3F7, 230);
        }
        break;
    case 8: {                                                   /* Merida's horse, carrying her (she is drawn seated on it) */
        float hx = x, hb = g - 0.45f * ht, ph = t * 8;
        uint32_t coat = 0x8D6E63, dk = 0x4E342E;
        d_seg(s, hx - dir * 0.30f * ht, hb - 0.08f * ht, hx - dir * (0.44f + 0.03f * sinf(ph * 0.5f)) * ht, hb + 0.22f * ht, 0.07f * ht, dk, 255);   /* the tail */
        for (int i = 0; i < 4; i++) {                           /* legs, in pairs out of step, with hooves */
            float lx = hx + ((i & 2) ? dir : -dir) * (0.22f - 0.05f * (i & 1)) * ht, sw = 0.06f * ht * sinf(ph + (i == 0 || i == 3 ? 0 : 3.1416f));
            d_seg(s, lx, hb + 0.05f * ht, lx + sw, g - 0.03f * ht, 0.065f * ht, (i & 1) ? gfx_scale(coat, 0.85f) : coat, 255);
            d_rect(s, lx + sw - 0.04f * ht, g - 0.05f * ht, lx + sw + 0.04f * ht, g, 0.015f * ht, dk, 255);
        }
        d_rect(s, hx - 0.32f * ht, hb - 0.15f * ht, hx + 0.32f * ht, hb + 0.15f * ht, 0.15f * ht, coat, 255);   /* the body */
        d_quad(s, hx + dir * 0.18f * ht, hb - 0.10f * ht, hx + dir * 0.32f * ht, hb + 0.04f * ht, hx + dir * 0.50f * ht, hb - 0.36f * ht, hx + dir * 0.36f * ht, hb - 0.44f * ht, coat, 255);   /* neck */
        d_seg(s, hx + dir * 0.42f * ht, hb - 0.44f * ht, hx + dir * 0.60f * ht, hb - 0.30f * ht, 0.14f * ht, coat, 255);   /* head */
        d_dot(s, hx + dir * 0.60f * ht, hb - 0.30f * ht, 0.07f * ht, gfx_scale(coat, 0.8f), 255);   /* muzzle */
        d_tri(s, hx + dir * 0.36f * ht, hb - 0.48f * ht, hx + dir * 0.44f * ht, hb - 0.50f * ht, hx + dir * 0.38f * ht, hb - 0.60f * ht, coat, 255);   /* ear */
        d_dot(s, hx + dir * 0.47f * ht, hb - 0.43f * ht, 0.022f * ht, 0x1A1A1A, 255);   /* eye */
        d_seg(s, hx + dir * 0.36f * ht, hb - 0.46f * ht, hx + dir * 0.20f * ht, hb - 0.12f * ht, 0.07f * ht, dk, 255);   /* mane */
        break;
    }
    case 9: {                                                   /* Anna: a snowman friend hopping after her */
        float sx = x - dir * 0.55f * ht, sy = g - 0.04f * ht * fabsf(sinf(t * 6));
        d_seg(s, sx - 0.08f * ht, sy - 0.30f * ht, sx - 0.20f * ht, sy - (0.40f + 0.05f * sinf(t * 6)) * ht, 0.018f * ht, 0x6D4C41, 255);   /* stick arms */
        d_seg(s, sx + 0.08f * ht, sy - 0.30f * ht, sx + 0.20f * ht, sy - (0.40f - 0.05f * sinf(t * 6)) * ht, 0.018f * ht, 0x6D4C41, 255);
        d_dot(s, sx, sy - 0.12f * ht, 0.12f * ht, 0xFFFFFF, 255);
        d_dot(s, sx, sy - 0.31f * ht, 0.09f * ht, 0xF5F9FF, 255);
        d_dot(s, sx, sy - 0.47f * ht, 0.08f * ht, 0xFFFFFF, 255);
        for (int i = 0; i < 3; i++) d_seg(s, sx, sy - 0.54f * ht, sx + (i - 1) * 0.04f * ht, sy - 0.62f * ht, 0.010f * ht, 0x6D4C41, 255);   /* twig hair */
        d_dot(s, sx - 0.028f * ht, sy - 0.49f * ht, 0.012f * ht, 0x1A1A1A, 255); d_dot(s, sx + 0.028f * ht, sy - 0.49f * ht, 0.012f * ht, 0x1A1A1A, 255);
        d_tri(s, sx, sy - 0.47f * ht, sx, sy - 0.44f * ht, sx + dir * 0.09f * ht, sy - 0.455f * ht, 0xFF8F00, 255);   /* carrot nose */
        d_arc(s, sx, sy - 0.45f * ht, 0.035f * ht, 0.008f * ht, 0.4f, 2.7f, 0x1A1A1A, 255);
        d_dot(s, sx, sy - 0.29f * ht, 0.012f * ht, 0x1A1A1A, 255); d_dot(s, sx, sy - 0.24f * ht, 0.012f * ht, 0x1A1A1A, 255);
        break;
    }
    case 10:                                                    /* Mulan: cherry blossom petals drifting past */
        for (int i = 0; i < 7; i++) {
            float f = fmodf(t * 0.35f + i * 0.143f, 1);
            float px = x - dir * (0.1f + f * 0.9f) * ht + 0.06f * ht * sinf(t * 3 + i * 2), py = g - (1.2f - f * 1.0f) * ht - 0.1f * ht * (i % 3);
            d_dot(s, px, py, 0.028f * ht, i & 1 ? 0xF8BBD0 : 0xF48FB1, 230);
            d_dot(s, px + 0.02f * ht, py - 0.012f * ht, 0.018f * ht, 0xFCE4EC, 230);
        }
        break;
    case 11: {                                                  /* Jasmine: the flying carpet she rides, rippling, tassels at its ends */
        float cy = g - 0.07f * ht, seg = 0.13f;
        for (int i = 0; i < 5; i++) {
            float x0 = x + (-0.325f + i * seg) * ht, x1 = x0 + seg * ht;
            float y0 = cy + 0.03f * ht * sinf(t * 7 - dir * i * 0.9f), y1 = cy + 0.03f * ht * sinf(t * 7 - dir * (i + 1) * 0.9f);
            d_quad(s, x0, y0 - 0.025f * ht, x1, y1 - 0.025f * ht, x1, y1 + 0.025f * ht, x0, y0 + 0.025f * ht, 0x7B1FA2, 255);
            d_seg(s, x0, y0 + 0.022f * ht, x1, y1 + 0.022f * ht, 0.012f * ht, 0xFFC107, 255);
            if (i == 0) for (int j = 0; j < 2; j++) d_seg(s, x0, y0 + (j ? 0.015f : -0.015f) * ht, x0 - 0.04f * ht, y0 + (j ? 0.03f : -0.005f) * ht, 0.010f * ht, 0xFFC107, 255);
            if (i == 4) for (int j = 0; j < 2; j++) d_seg(s, x1, y1 + (j ? 0.015f : -0.015f) * ht, x1 + 0.04f * ht, y1 + (j ? 0.03f : -0.005f) * ht, 0.010f * ht, 0xFFC107, 255);
        }
        break;
    }
    case 12:                                                    /* Snow White: two bluebirds fluttering about her */
        for (int i = 0; i < 2; i++) {
            float a = t * 1.6f + i * 3.1416f, bx = x + 0.32f * ht * cosf(a), by = g - (0.95f + 0.12f * sinf(a * 2)) * ht, fl = sinf(t * 22 + i);
            int fd = sinf(a) > 0 ? -1 : 1;                      /* which way it flies round */
            float u = 1.4f * ht;                                /* a bird's own size */
            d_dot(s, bx, by, 0.040f * u, 0x42A5F5, 255);
            d_dot(s, bx + fd * 0.035f * u, by - 0.025f * u, 0.026f * u, 0x42A5F5, 255);
            d_tri(s, bx + fd * 0.055f * u, by - 0.03f * u, bx + fd * 0.055f * u, by - 0.015f * u, bx + fd * 0.08f * u, by - 0.022f * u, 0xFFB300, 255);
            d_tri(s, bx - 0.02f * u, by - 0.01f * u, bx + 0.02f * u, by - 0.01f * u, bx - fd * 0.01f * u, by - (0.01f + 0.06f * fl) * u, 0x1E88E5, 255);   /* the wing */
            d_tri(s, bx - fd * 0.03f * u, by, bx - fd * 0.08f * u, by - 0.02f * u, bx - fd * 0.08f * u, by + 0.02f * u, 0x1E88E5, 255);   /* tail */
        }
        break;
    case 13: {                                                  /* Peach: a little red-capped mushroom hopping after her */
        float mx = x - dir * 0.5f * ht, my = g - 0.06f * ht * fabsf(sinf(t * 5));
        d_rect(s, mx - 0.06f * ht, my - 0.13f * ht, mx + 0.06f * ht, my, 0.03f * ht, 0xFFF3E0, 255);   /* the stalk */
        d_dot(s, mx - 0.022f * ht, my - 0.08f * ht, 0.012f * ht, 0x1A1A1A, 255); d_dot(s, mx + 0.022f * ht, my - 0.08f * ht, 0.012f * ht, 0x1A1A1A, 255);
        d_arc(s, mx, my - 0.13f * ht, 0.06f * ht, 0.12f * ht, 3.1416f, 6.2832f, 0xE53935, 255);     /* the cap */
        d_rect(s, mx - 0.12f * ht, my - 0.145f * ht, mx + 0.12f * ht, my - 0.12f * ht, 0.012f * ht, 0xE53935, 255);
        d_dot(s, mx - 0.06f * ht, my - 0.18f * ht, 0.022f * ht, 0xFFFFFF, 255); d_dot(s, mx + 0.05f * ht, my - 0.20f * ht, 0.025f * ht, 0xFFFFFF, 255);
        break;
    }
    case 14:                                                    /* Daisy: daisies popping up behind her */
        for (int i = 0; i < 4; i++) {
            float dx = x - dir * (0.35f + 0.25f * i) * ht, gr = clampf(fmodf(t * 1.2f + i * 0.25f, 1) * 3, 0, 1);
            float fy = g - 0.14f * ht * gr;
            d_seg(s, dx, g, dx, fy, 0.012f * ht, 0x43A047, 255);
            for (int j = 0; j < 6; j++) d_dot(s, dx + 0.03f * ht * gr * cosf(j * 1.047f), fy + 0.03f * ht * gr * sinf(j * 1.047f), 0.018f * ht * gr, 0xFFFFFF, 255);
            d_dot(s, dx, fy, 0.016f * ht * gr, 0xFFC107, 255);
        }
        break;
    case 15: {                                                  /* Rosalina: a little star friend floating at her side */
        float lx = x - dir * 0.35f * ht, ly = g - 0.9f * ht - 0.06f * ht * sinf(t * 2.5f);
        sparkle(s, lx, ly, 0.11f * ht, 0xFFE082);
        d_dot(s, lx, ly, 0.05f * ht, 0xFFE082, 255);
        d_dot(s, lx - 0.018f * ht, ly - 0.005f * ht, 0.009f * ht, 0x1A1A1A, 255); d_dot(s, lx + 0.018f * ht, ly - 0.005f * ht, 0.009f * ht, 0x1A1A1A, 255);
        for (int i = 0; i < 3; i++) sparkle(s, x + (i - 1) * 0.3f * ht, g - (0.4f + 0.3f * fabsf(sinf(t * 1.5f + i))) * ht, 0.03f * ht, 0xB3E5FC);
        break;
    }
    default: break;
    }
}
#define PW_MS 8000                                              /* the base time to cross the screen; each her own pace */
#define GAP 0.10f                                               /* a friend's step behind (of the width) */
/* a friend's step behind this one: more behind those trailing something along the ground (Cinderella's carriage, Moana's
 * waves), so the friend walks behind it and not in it; heights as princess_one's (0.19 h) */
static float pair_gap(struct scene *s, int k)
{
    float trail = k == 1 ? 1.6f : k == 7 ? 1.5f : 0;
    return fmaxf(GAP, trail * 0.19f * s->h / s->w);
}
#define ACT_MS 2600                                             /* stopped: her own move */
#define WAVE_MS 1900                                            /* then a wave to the face */
#define DOOR_MS (4 * 60000)                                     /* the magic door stays up this long, untapped */
/* how each one walks: dur x the base, bob height (h), step period (ms, 0 = a glide), sway (w) */
static const struct pwalk { float dur, bob, step, sway; } pwalk[NPRINCESS] = {
    { 1.25f, 0.000f,   0, 0.005f },   /* Elsa: a smooth glide, hardly a step */
    { 0.90f, 0.012f, 150, 0.002f },   /* Cinderella: light, quick steps */
    { 1.10f, 0.006f, 220, 0.010f },   /* Ariel: a swaying glide */
    { 1.00f, 0.010f, 180, 0.003f },   /* Belle: graceful */
    { 0.80f, 0.030f, 120, 0.006f },   /* Rapunzel: a bouncy skip */
    { 1.30f, 0.006f, 260, 0.006f },   /* Aurora: dreamy, slow */
    { 0.85f, 0.014f, 150, 0.002f },   /* Tiana: brisk and steady */
    { 0.80f, 0.022f, 130, 0.004f },   /* Moana: a big, energetic stride */
    { 0.95f, 0.010f, 170, 0.003f },   /* Merida: a steady ride */
    { 0.85f, 0.018f, 140, 0.004f },   /* Anna: eager, bouncing along */
    { 1.00f, 0.008f, 200, 0.002f },   /* Mulan: poised, measured steps */
    { 1.15f, 0.012f,   0, 0.005f },   /* Jasmine: the carpet's floating glide */
    { 1.05f, 0.012f, 170, 0.004f },   /* Snow White: a light, cheerful step */
    { 1.05f, 0.010f, 170, 0.004f },   /* Peach: graceful */
    { 0.85f, 0.026f, 130, 0.005f },   /* Daisy: bouncy, full of beans */
    { 1.25f, 0.000f,   0, 0.006f },   /* Rosalina: floating along */
};
enum { G_OWN, G_SKIP, G_TIPTOE, G_TWIRL, G_DANCE, NGAIT };      /* how she walks this visit */
static int rides(int k) { return k == 8 || k == 11; }           /* Merida's horse, Jasmine's carpet */
/* the visit, in time: out of the door (or in from the edge) to her spot, her move, a wave, and off the far side */
struct visit { float x0, xs, x1, speed; long long t_in, t_act, t_wave, t_out; };
static void visit_plan(struct visit *v)
{
    v->x0 = fun.pw_from; v->x1 = fun.pw_dir > 0 ? 1.12f : -0.12f;
    v->xs = fun.pw_dir > 0 ? 0.30f : 0.70f;                     /* her spot: a third of the way in, clear of the clock */
    if ((v->xs - v->x0) * fun.pw_dir < 0.05f) v->xs = v->x0 + 0.05f * fun.pw_dir;
    float gs = fun.pw_gait == G_SKIP ? 1.2f : fun.pw_gait == G_TIPTOE ? 0.75f : 1;
    v->speed = 1.16f / (PW_MS * pwalk[fun.pw_kind].dur) * gs;  /* fraction of w per ms */
    v->t_in = (long long)(fabsf(v->xs - v->x0) / v->speed);
    v->t_act = v->t_in + ACT_MS; v->t_wave = v->t_act + WAVE_MS;
    v->t_out = v->t_wave + (long long)(fabsf(v->x1 - v->xs) / v->speed);
}
/* where she is (fraction of w) at e ms; dancing: stop and go, a step every second */
static float visit_x(const struct visit *v, float e)
{
    float d;
    if (e < v->t_in) d = e;
    else if (e < v->t_wave) return v->xs;
    else d = e - v->t_wave;
    /* Slow into the stop and push off again, without changing the length of the visit. */
    float left = e < v->t_in ? v->t_in - d : d;
    if (left < 300) {
        float u = 1 - left / 300;
        d += (e < v->t_in ? 1 : -1) * left * u * u;
    }
    if (fun.pw_gait == G_DANCE) {                               /* the same distance, in bursts */
        float k = floorf(d / 1000), r = fmodf(d, 1000) / 1000;
        float beat = fminf(1, r / 0.6f);
        d = (k + beat * beat * (3 - 2 * beat)) * 1000;
        if (e < v->t_in) d = fminf(d, (float)v->t_in);
    }
    return e < v->t_in ? v->x0 + fun.pw_dir * d * v->speed : v->xs + fun.pw_dir * d * v->speed;
}
static void princess_send(struct scene *s, float from, int dir)  /* one comes: from the door at "from", walking "dir" */
{
    fun.pw_kind = (int)(frand(s) * NPRINCESS) % NPRINCESS;
    fun.pw_dir = dir; fun.pw_from = from; fun.pw_start = s->now;
    fun.pw_gait = rides(fun.pw_kind) ? (frand(s) < 0.5f ? G_OWN : G_SKIP) : (int)(frand(s) * NGAIT) % NGAIT;
    /* a friend along, now and then: anyone with anyone (but the riders), Anna and Elsa most often with each other */
    fun.pw_two = -1;
    int sis = fun.pw_kind == 0 || fun.pw_kind == 9;
    if (sis && frand(s) < 0.5f) fun.pw_two = 9 - fun.pw_kind;
    else if (!rides(fun.pw_kind) && frand(s) < 0.3f) {
        int k = (int)(frand(s) * (NPRINCESS - 3)) % (NPRINCESS - 3);   /* any of the others on foot: the roster but her and the riders */
        for (int j = 0; j <= k; j++) if (j == fun.pw_kind || rides(j)) k++;
        if (k < NPRINCESS) fun.pw_two = k;
    }
    fun.pw_gift = frand(s) < 0.45f;                             /* some blow the face a kiss: a heart floats over */
    if (tst_kind >= 0) { fun.pw_kind = tst_kind % NPRINCESS; tst_kind = -1; }   /* (the test page's pick) */
    if (tst_two > -2) { fun.pw_two = tst_two < NPRINCESS ? tst_two : -1; tst_two = -2; }
    if (tst_gait >= 0) { fun.pw_gait = tst_gait % NGAIT; tst_gait = -1; }
    fun.pw_tap[0] = fun.pw_tap[1] = 0;
    fun.pw_waved = 0; fun.pw_night = 0; fun.pw_fed = 0;
    fun.pw_dance = s->music && s->mstate == 1;                  /* music on: she dances along, and the face with her */
    if (fun.pw_dance && !rides(fun.pw_kind)) fun.pw_gait = G_DANCE;
    fun.pw_treat = -1;                                          /* or brings it a treat, when it has room for one */
    if (!fun.pw_gift && !fun.sick && !poo_left() && fun.wants && frand(s) < 0.6f) fun.pw_treat = fun.treat_kind;
    struct visit v; visit_plan(&v); fun.pw_dur = v.t_out;
    if (fun.pw_two >= 0) fun.pw_dur += (long long)(pair_gap(s, fun.pw_kind) / v.speed);   /* (until the friend behind her is off too) */
}
/* tucked in: one tiptoes in from the edge, blows a kiss and goes; it smiles in its sleep */
void princess_night(struct scene *s)
{
    int dir = frand(s) < 0.5f ? 1 : -1;
    princess_send(s, dir > 0 ? -0.12f : 1.12f, dir);
    fun.pw_night = 1; fun.pw_two = -1; fun.pw_gift = 1; fun.pw_treat = -1; fun.pw_dance = 0;
    fun.pw_gait = rides(fun.pw_kind) ? G_OWN : G_TIPTOE;
    struct visit v; visit_plan(&v); fun.pw_dur = v.t_out;
}
/* advance the visit; sets pw_on/pw_x for the eyes to follow, pw_phase (0 walking, 1 her move, 2 waving). returns whether
 * one is on screen */
int princess_update(struct scene *s, int allow)
{
    if (!allow) { fun.pw_start = 0; fun.pw_on = 0; return 0; }
    if (!fun.pw_start) { fun.pw_on = 0; return 0; }
    float e = (float)(s->now - fun.pw_start);
    if (e < 0) { fun.pw_on = 0; return 1; }                     /* the door still opening */
    if (e >= fun.pw_dur) { fun.pw_start = 0; fun.pw_on = 0; return 0; }   /* gone; the next from the door */
    struct visit v; visit_plan(&v);
    fun.pw_x = visit_x(&v, e);
    fun.pw_phase = e < v.t_in ? 0 : e < v.t_act ? 1 : e < v.t_wave ? 2 : 0;
    if (fun.pw_phase == 2 && !fun.pw_waved) {                   /* she waves: the face, all smiles (a kiss: heart eyes after) */
        fun.pw_waved = 1;
        if (!fun.pw_night) { mood(s, F_WAVE, fun.pw_gift ? WAVE_MS - 500 : WAVE_MS + 400); happy_add(s, 0.05f); }
    }
    if (fun.pw_phase == 2 && fun.pw_gift && !fun.pw_night && e >= v.t_wave - 520 && fun.mood == F_WAVE) mood(s, F_HEARTS, 1600);
    if (fun.pw_phase == 2 && fun.pw_night && e >= v.t_wave - 300) fun.night_smile_until = s->now + 6000;   /* the kiss landed */
    if (fun.pw_treat >= 0 && !fun.pw_fed && fun.pw_phase == 2 && e >= v.t_act + 0.95f * WAVE_MS) {   /* her treat reached its mouth */
        fun.pw_fed = 1;
        if (!poo_left() && !fun.sick && fun.wants) { feed(s, fun.pw_treat); mood(s, F_MUNCH, 2000); }
    }
    fun.pw_on = 1;
    return 1;
}
/* dancing, on a beat of 500 ms (bt: radians, a beat each pi): one arm curved over her head, the other open to the
 * side, changing over smoothly every two beats; she sways with it and dips on each beat */
static void dance_pose(float bt, float *dy)
{
    float c = clampf(sinf(bt / 4) * 2.2f, -1, 1), p = 0.5f + 0.5f * c;   /* (held, then swapped) */
    p = p * p * (3 - 2 * p);
    pr_side = 1;
    pr_arm = 0.7f + 0.3f * p; pr_wave = 2.2f - 2.6f * p;        /* up: high, curved a little in; open: out to the side */
    pr_arm2 = 1.0f - 0.3f * p; pr_wave2 = -0.4f + 2.6f * p;
    pr_turn = 0.30f * (2 * p - 1);                              /* turned a little to the open arm */
    *dy = 0.012f * fabsf(sinf(bt));
}
/* her own move, stopped (a: 0..1 through it): sets how she stands, draws what comes with it. dy: lifted (-) or dipped (+),
 * in h; dx: stepping about, in w */
static void princess_act(struct scene *s, int k, float x, float g, float ht, int dir, int toward, float a, float *dx, float *dy)
{
    float w = s->w, h = s->h, s1 = sinf(a * 3.1416f), t = a * ACT_MS / 1000.0f;
    switch (k) {
    case 0:                                                     /* Elsa: a sweep of the arm, snow flying from her hand */
        pr_arm = s1; pr_side = toward;
        for (int i = 0; i < 9; i++) {
            float q = clampf(a * 1.6f - i * 0.06f, 0, 1), an = -0.9f + i * 0.2f, r = q * 0.75f * ht;
            if (q > 0 && q < 1) sparkle(s, x + toward * (0.2f * ht + r * cosf(an)), g - 0.95f * ht + r * sinf(an), 0.06f * ht * (1 - q * 0.5f), 0xCFE8FF);
        }
        break;
    case 1:                                                     /* Cinderella: a twirl, the skirt flaring, sparkles round her */
        pr_flare = 1 + 0.45f * s1; *dx = 0.006f * sinf(a * 25);
        pr_turn = toward * 4 * 3.1416f * a * a * (3 - 2 * a);  /* twice round, slow at either end, arms out */
        pr_arm = pr_arm2 = 0.7f * s1; pr_wave = pr_wave2 = 2.2f;
        for (int i = 0; i < 6; i++) {
            float an = a * 9 + i * 1.047f;
            sparkle(s, x + 0.35f * ht * cosf(an), g - 0.25f * ht - 0.6f * ht * a + 0.06f * ht * sinf(an), 0.045f * ht * s1, 0xFFF3C4);
        }
        break;
    case 2:                                                     /* Ariel: a leap, a burst of bubbles */
        *dy = -0.10f * sinf(clampf(a * 1.4f, 0, 1) * 3.1416f);
        for (int i = 0; i < 10; i++) {
            float f = fmodf(a * 1.5f + i * 0.1f, 1);
            d_arc(s, x + (i - 4.5f) * 0.09f * ht + 0.03f * ht * sinf(t * 5 + i), g - 0.1f * ht - f * 1.3f * ht, 0.04f * ht * (0.6f + f), 0.012f * ht, 0, 6.2832f, 0x9FD8EF, (int)(220 * (1 - f)));
        }
        break;
    case 3:                                                     /* Belle: a curtsy, the skirt spread, rose petals falling */
        *dy = 0.04f * s1; pr_flare = 1 + 0.25f * s1;
        for (int i = 0; i < 5; i++) {
            float f = fmodf(a + i * 0.2f, 1);
            d_dot(s, x + (i - 2) * 0.15f * ht + 0.05f * ht * sinf(t * 4 + i), g - 1.1f * ht + f * 1.0f * ht, 0.025f * ht, 0xE53935, (int)(255 * s1));
        }
        break;
    case 4:                                                     /* Rapunzel: lanterns let go, floating up; she bounces */
        *dy = -0.02f * fabsf(sinf(a * 9.42f));
        for (int i = 0; i < 4; i++) {
            float q = clampf(a * 1.4f - i * 0.12f, 0, 1);
            if (q <= 0) continue;
            float lx = x + (i - 1.5f) * 0.3f * ht + 0.05f * ht * sinf(t * 2 + i), ly = g - 0.8f * ht - q * 1.6f * ht;
            d_rect(s, lx - 0.07f * ht, ly - 0.09f * ht, lx + 0.07f * ht, ly + 0.08f * ht, 0.025f * ht, 0xFFB74D, (int)(255 * (1 - q * 0.6f)));
            d_dot(s, lx, ly, 0.04f * ht, 0xFFF3C4, (int)(255 * (1 - q * 0.6f)));
        }
        break;
    case 5:                                                     /* Aurora: a dance, side to side, the fairies' colours swapping */
        *dx = 0.02f * sinf(a * 12.57f); pr_flare = 1 + 0.2f * fabsf(sinf(a * 12.57f));
        dance_pose(a * 12.57f, dy);
        for (int i = 0; i < 6; i++) {
            float an = t * 4 + i * 1.047f;
            sparkle(s, x + 0.4f * ht * cosf(an), g - 0.7f * ht + 0.3f * ht * sinf(an), 0.05f * ht, (i + (int)(a * 8)) % 2 ? 0xFF8FB1 : 0x8FB1FF);
        }
        break;
    case 6: {                                                   /* Tiana: her frog leaps right over her */
        /* (as big as he sits on his lily pad, princess_prop; the pad he leaves sinks, one floats up where he lands) */
        float q = clampf(a * 1.3f, 0, 1), fx = x - dir * 0.5f * ht + dir * q * 1.0f * ht, fy = g - 0.16f * ht - 1.2f * ht * sinf(q * 3.1416f);
        d_dot(s, x - dir * 0.5f * ht, g - 0.02f * ht, 0.16f * ht * (1 - clampf(q * 4, 0, 1)), 0x4CAF50, 255);
        d_dot(s, x + dir * 0.5f * ht, g - 0.02f * ht, 0.16f * ht * clampf((q - 0.6f) * 2.5f, 0, 1), 0x4CAF50, 255);
        d_dot(s, fx, fy, 0.10f * ht, 0x66BB6A, 255);
        d_dot(s, fx - 0.05f * ht, fy - 0.08f * ht, 0.035f * ht, 0xFFFFFF, 255); d_dot(s, fx + 0.05f * ht, fy - 0.08f * ht, 0.035f * ht, 0xFFFFFF, 255);
        d_seg(s, fx - dir * 0.08f * ht, fy + 0.05f * ht, fx - dir * 0.2f * ht, fy + 0.1f * ht, 0.03f * ht, 0x4CAF50, 255);
        break;
    }
    case 7: {                                                   /* Moana: a wave rising up behind her and curling over */
        float q = s1, wx = x - dir * 0.3f * ht;
        pr_arm = 0.8f * s1; pr_side = -dir;
        d_arc(s, wx, g, (0.35f + 0.45f * q) * ht, 0.10f * ht, 3.3f, 3.3f + 2.4f * q, 0x4FC3F7, 230);
        d_arc(s, wx, g, (0.25f + 0.35f * q) * ht, 0.06f * ht, 3.4f, 3.4f + 2.2f * q, 0xB3E5FC, 200);
        break;
    }
    case 8: {                                                   /* Merida: the horse rears up, an arrow flies off ahead */
        *dy = -0.05f * sinf(clampf(a * 2, 0, 1) * 3.1416f);
        float q = clampf((a - 0.35f) * 1.6f, 0, 1);
        if (q > 0 && q < 1) {
            float ax = x + dir * (0.3f + q * 3.0f) * ht, ay = g - 1.0f * ht - 0.3f * ht * sinf(q * 3.1416f);
            d_seg(s, ax - dir * 0.3f * ht, ay + 0.03f * ht, ax, ay, 0.02f * ht, 0x8D6E63, 255);
            d_tri(s, ax, ay - 0.04f * ht, ax, ay + 0.04f * ht, ax + dir * 0.08f * ht, ay, 0xB0BEC5, 255);
            d_tri(s, ax - dir * 0.3f * ht, ay - 0.01f * ht, ax - dir * 0.36f * ht, ay - 0.05f * ht, ax - dir * 0.36f * ht, ay + 0.06f * ht, 0xE53935, 255);
        }
        break;
    }
    case 9:                                                     /* Anna: jumping for joy, arm in the air */
        *dy = -0.05f * fabsf(sinf(a * 6.2832f)); pr_arm = 0.9f; pr_side = toward; pr_wave = 0;
        break;
    case 10:                                                    /* Mulan: a bow, petals swirling round her */
        *dy = 0.02f * s1;
        for (int i = 0; i < 8; i++) {
            float an = t * 3 + i * 0.785f, r = (0.35f + 0.1f * sinf(t * 2 + i)) * ht;
            d_dot(s, x + r * cosf(an), g - 0.6f * ht + 0.5f * r * sinf(an), 0.028f * ht, i & 1 ? 0xF8BBD0 : 0xF48FB1, 230);
        }
        break;
    case 11:                                                    /* Jasmine: the carpet loops up and round */
        *dy = -0.16f * s1; *dx = 0.05f * sinf(a * 6.2832f) * dir;
        break;
    case 12:                                                    /* Snow White: a song, notes rising, the birds about her */
        pr_arm = 0.5f * s1; pr_side = toward;
        for (int i = 0; i < 3; i++) {
            float f = fmodf(a * 1.5f + i * 0.33f, 1), nx = x + toward * (0.15f + f * 0.4f) * ht, ny = g - 1.05f * ht - f * 0.6f * ht;
            int al = (int)(255 * (1 - f));
            d_dot(s, nx, ny, 0.035f * ht, 0xF6D58E, al);
            d_seg(s, nx + 0.03f * ht, ny, nx + 0.03f * ht, ny - 0.15f * ht, 0.014f * ht, 0xF6D58E, al);
            d_seg(s, nx + 0.03f * ht, ny - 0.15f * ht, nx + 0.08f * ht, ny - 0.1f * ht, 0.014f * ht, 0xF6D58E, al);
        }
        break;
    case 13: {                                                  /* Peach: a parasol up, floating gently off the ground */
        pr_arm = 0.8f * s1; pr_side = toward; pr_wave = -0.5f; *dy = -0.07f * s1;   /* (drawn with her: princess()) */
        pr_parasol = clampf((s1 - 0.4f) * 3, 0, 1);
        break;
    }
    case 14:                                                    /* Daisy: a jump, arms up, daisies bursting round her */
        *dy = -0.06f * fabsf(sinf(a * 6.2832f)); pr_side = 1; pr_arm = pr_arm2 = 0.9f * s1; pr_wave = pr_wave2 = 0.5f;
        for (int i = 0; i < 6; i++) {
            float an = i * 1.047f + a, r = (0.25f + 0.3f * a) * ht, fx = x + r * cosf(an), fy = g - 0.6f * ht + r * sinf(an);
            int al = (int)(255 * s1);
            for (int j = 0; j < 5; j++) d_dot(s, fx + 0.025f * ht * cosf(j * 1.2566f), fy + 0.025f * ht * sinf(j * 1.2566f), 0.016f * ht, 0xFFFFFF, al);
            d_dot(s, fx, fy, 0.014f * ht, 0xFFC107, al);
        }
        break;
    case 15:                                                    /* Rosalina: a twirl of her wand, star bits spiralling up */
        pr_arm = s1; pr_side = toward; pr_wave = sinf(a * 18);
        for (int i = 0; i < 8; i++) {
            float q = fmodf(a * 1.3f + i * 0.125f, 1), an = q * 9 + i, r = (0.15f + 0.3f * q) * ht;
            sparkle(s, x + toward * 0.15f * ht + r * cosf(an), g - 1.0f * ht - q * 0.5f * ht + 0.4f * r * sinf(an), 0.035f * ht * (1 - q), i % 3 == 0 ? 0xFFE082 : i % 3 == 1 ? 0xB3E5FC : 0xF8BBD0);
        }
        break;
    default: break;
    }
    (void)w; (void)h;
}
static float visit_ease(float t)
{
    t = clampf(t, 0, 1);
    return t * t * (3 - 2 * t);
}

/* Hold a pose between two short, eased transitions. */
static float pose(float ms, float duration, float ramp)
{
    return visit_ease(ms / ramp) * visit_ease((duration - ms) / ramp);
}

/* one of them where she is now: her gait walking, her move stopped, her wave; "lead" the one in front */
static void princess_one(struct scene *s, int k, float xf, float e, int lead, float grow)
{
    float w = s->w, h = s->h;
    const struct pwalk *g = &pwalk[k];
    struct visit v; visit_plan(&v);
    float sway = g->sway, bobh = g->bob, step = g->step;
    pr_arm = 0; pr_wave = 0; pr_flare = 1; pr_arm2 = 0; pr_wave2 = 0; pr_turn = 0; pr_parasol = 0;
    int toward = xf < 0.5f ? 1 : -1;                            /* the face's side of her */
    pr_side = toward;
    float dx = 0, dy = 0;
    /* her own clock for how she moves: a friend steps a touch quicker and out of step, so the two are not a drill team */
    float ea = lead ? e : e * 1.08f + 370;
    float walk = e < v.t_in ? visit_ease((v.t_in - e) / 300) : visit_ease((e - v.t_wave) / 300);
    float wave = pose(e - v.t_act, WAVE_MS, 390);
    float hello = fun.pw_two < 0 ? 0 : pose(e - v.t_in - (lead ? 0 : 260), 950, 280);
    int me = lead ? 0 : 1, friend = 1 - me;
    float tap = fun.pw_tap[me] ? s->now - fun.pw_tap[me] : -1;
    float reply = pose(tap, 1100, 240);
    float echo = fun.pw_tap[friend] ? pose(s->now - fun.pw_tap[friend] - 300, 850, 260) : 0;
    float glance = fmaxf(hello, echo) * (lead ? -fun.pw_dir : fun.pw_dir);
    struct expression f = {0};
    f.look = clampf(glance + toward * wave, -1, 1);
    f.tilt = clampf(glance + toward * wave * 0.65f + reply * sinf(tap / 170), -1, 1);
    f.blink = pose(fmodf(ea + 229 * k, 3200 + 137 * (k % 5)), 195, 75);
    f.smile = fmaxf(reply, fmaxf(wave, fabsf(glance)));
    f.wink = pose(tap - 100, 480, 120);
    if (lead && fun.pw_gift) {
        f.kiss = pose(e - v.t_act - 510, 480, 120);
        f.blink = fmaxf(f.blink, f.kiss);
    }
    if (fun.pw_phase == 0) {                                    /* walking, in this visit's way */
        switch (fun.pw_gait) {
        case G_SKIP: {                                          /* arms swinging up in turn, one with each hop */
            bobh = rides(k) ? 0.022f : 0.038f; step = rides(k) ? 110 : 130;
            float ph = sinf(ea / step);
            pr_side = 1; pr_arm = 0.30f + 0.18f * ph; pr_arm2 = 0.30f - 0.18f * ph;   /* a small easy swing, one arm a hop */
            pr_wave = pr_wave2 = 1.2f;
            break;
        }
        case G_TIPTOE: bobh = 0.007f; step = 95; break;
        case G_TWIRL:                                           /* round and round as she goes, arms out */
            pr_flare = 1 + 0.25f * fabsf(sinf(ea / 260)); sway = 0.01f;
            pr_turn = fun.pw_dir * (e - (e < v.t_in ? v.t_in : v.t_wave)) * 6.2832f / 1300; pr_arm = pr_arm2 = 0.7f; pr_wave = pr_wave2 = 2.2f;
            break;
        case G_DANCE: {                                         /* dancing along: her arms in the dance's pose */
            pr_flare = 1 + 0.15f * fabsf(sinf(ea / 300)); bobh = 0.015f; step = 250;
            float ddy; dance_pose(ea * 3.1416f / 500, &ddy);
            break;
        }
        default: break;
        }
    } else if (fun.pw_phase == 1) {                             /* her move */
        float delay = lead ? 0 : 300;
        float a = clampf((e - v.t_in - delay) / (ACT_MS - delay), 0, 1);
        if (fun.pw_dance) {                                     /* music on: a dance in place of her move, on the beat */
            float bt = (e + (lead ? 0 : 1000)) * 3.1416f / 500; /* (a friend: on the same beat, the other arm up) */
            pr_flare = 1 + 0.3f * fabsf(sinf(bt)); dy = -0.025f * fabsf(sinf(bt)); dx = 0.012f * sinf(bt / 2);
            float ddy; dance_pose(bt, &ddy);
        } else princess_act(s, k, xf * w, 0.99f * h, 0.19f * h * grow, fun.pw_dir, toward, a, &dx, &dy);
        float strength = pose(e - v.t_in, ACT_MS, 220);
        dx *= strength; dy *= strength;
        pr_arm *= strength; pr_arm2 *= strength;
        pr_flare = 1 + (pr_flare - 1) * strength;
        if (fun.pw_dance) pr_turn *= strength;
        bobh = 0; sway = 0;
    } else {                                                    /* the wave, to the face */
        float b = (e - v.t_act) / WAVE_MS;
        pr_arm = wave; pr_side = toward; pr_wave = sinf((b + (lead ? 0 : 0.11f)) * (lead ? 6 : 5) * 6.2832f / 2);
        bobh = 0; sway = 0;
        if (lead && fun.pw_gift && b > 0.45f && b < 0.95f) {                 /* a kiss blown: a heart drifting to the face */
            float q = clampf((b - 0.45f) / 0.5f, 0, 1), hx = xf * w + toward * 0.04f * h, hy = 0.8f * h;
            float fx = hx + (0.5f * w - hx) * q, fy = hy + (0.45f * h - hy) * q - 0.12f * h * sinf(q * 3.1416f);
            heart(s, fx, fy, 0.025f * h * (1 + 0.3f * q), 0xFF6F91);
        }
    }
    if (!fun.pw_phase) {
        sway *= walk; bobh *= walk;
        pr_arm *= walk; pr_arm2 *= walk;
        pr_flare = 1 + (pr_flare - 1) * walk;
        if (fun.pw_gait == G_DANCE) pr_turn *= walk;
    }
    /* her skirt and hair: a slow sway of their own, trailing her as she walks (easing in and out at her stops), bouncing
     * with her steps; swung against her turn as she dances */
    {
        float wf = walk * visit_ease(e / 400);
        pr_t = ea;
        pr_sway = 0.010f * sinf(ea / 520) + wf * (-fun.pw_dir * 0.016f + (step > 0 ? 0.006f * sinf(ea / step) : 0));
        if ((fun.pw_phase == 0 && fun.pw_gait == G_DANCE) || (fun.pw_phase == 1 && fun.pw_dance) || (fun.pw_phase == 1 && k == 5)) pr_sway -= 0.05f * pr_turn;
        if (fun.pw_phase == 1 && k == 1) pr_sway += 0.03f * sinf(pr_turn);   /* (Cinderella's twirl) */
    }
    float x = (xf + dx + sway * sinf(ea / 300.0f)) * w;
    float bob = step > 0 ? bobh * fabsf(sinf(ea / step)) : bobh * sinf(ea / 400.0f);
    float gy = 0.99f * h - bob * h + dy * h, ht = 0.19f * h * grow;
    pr_leapt = !fun.pw_dance && e >= v.t_act;
    gy -= ht * (reply * 0.09f * fabsf(sinf(tap / 210)) + wave * 0.025f);
    princess_prop(s, x, gy, ht, k, fun.pw_dir, e + 450);        /* her horse, waves, snow... (a beat of their own) */
    if (k == 8) princess(s, x, gy - 0.065f * h * grow, 0.17f * h * grow, 8, f);   /* Merida rides: her skirt over the horse's side */
    else if (k == 11) princess(s, x, gy - 0.026f * h * grow, 0.18f * h * grow, 11, f);   /* Jasmine stands on her carpet */
    else princess(s, x, gy, ht, k, f);
    if (!fun.pw_night) {
        hit(s, x - 0.42f * ht, gy - (rides(k) ? 1.35f : 1.1f) * ht, x + 0.42f * ht, gy, A_FUN, lead ? 40 : 41);
        if (reply > 0) {
            float y = gy - (1.2f + 0.75f * tap / 1100) * ht;
            heart(s, x, y, 0.13f * ht * reply, 0xFF719B);
            for (int i = -1; i <= 1; i += 2)
                sparkle(s, x + i * 0.29f * ht, y + 0.12f * ht, 0.07f * ht * reply, 0xFFE087);
        }
    }
    pr_arm = 0; pr_arm2 = 0; pr_flare = 1; pr_turn = 0; pr_parasol = 0;
}
/* how far the clock at the foot is faded for a visit: they walk right through it, and digits round a princess were a
 * clutter; out over the first 400 ms, back over the last 400 */
float princess_cover(struct scene *s)
{
    if (!fun.pw_on) return 0;
    float e = (float)(s->now - fun.pw_start);
    return clampf(e / 400, 0, 1) * clampf((fun.pw_dur - e) / 400, 0, 1);
}
/* draw them in front of everything (called after the clock); out of the door, they grow from small as they step out */
void princess_draw(struct scene *s)
{
    if (!fun.pw_on) return;
    float e = (float)(s->now - fun.pw_start), door = fun.pw_from > 0 && fun.pw_from < 1;
    float grow = door ? 0.55f + 0.45f * visit_ease(e / 600) : 1;
    /* each her own block of ids: one of them and her things take up to ~130 shapes (Daisy's flowers), and two in one
     * block ran out of ids, the last shapes (the friend's parasol) silently not drawn */
    if (fun.pw_two >= 0) {                                      /* the friend: a step behind, out of the door after her */
        /* she walks the same way, as late as it takes the first to be a step (GAP) ahead, so she comes out of the door
         * (or in from the edge) too; and never nearer than that step, where the first one stops */
        struct visit v; visit_plan(&v);
        float gap = pair_gap(s, fun.pw_kind), lag = gap / v.speed, e2 = e - lag;
        if (e2 > 0) {
            float xl = visit_x(&v, e2), xg = fun.pw_x - fun.pw_dir * gap;
            float x2 = fun.pw_dir > 0 ? fminf(xl, xg) : fmaxf(xl, xg);
            float g2 = door ? 0.55f + 0.45f * visit_ease(e2 / 600) : 1;
            ids(720, 900);
            princess_one(s, fun.pw_two, x2, e, 0, g2);
        }
    }
    ids(PET0 + 560, PET0 + 820);                                /* (ids rising through the frame, as the scene diffs them) */
    princess_one(s, fun.pw_kind, fun.pw_x, e, 1, grow);
}
/* her treat for it, tossed from her hand to its mouth as she waves (after both are drawn: ids of the pet's own) */
void princess_gift_draw(struct scene *s)
{
    if (!fun.pw_on || fun.pw_treat < 0 || fun.pw_fed || fun.pw_phase != 2) return;
    float w = s->w, h = s->h, e = (float)(s->now - fun.pw_start);
    struct visit v; visit_plan(&v);
    float b = (e - v.t_act) / WAVE_MS;
    if (b <= 0.45f) return;
    int toward = fun.pw_x < 0.5f ? 1 : -1;
    float q = clampf((b - 0.45f) / 0.5f, 0, 1), hx = fun.pw_x * w + toward * 0.04f * h, hy = 0.8f * h;
    float fx = hx + (0.5f * w - hx) * q, fy = hy + (0.68f * h - hy) * q - 0.2f * h * sinf(q * 3.1416f);
    ids(PET0 + 400, PET0 + 460);
    zoom(fx, fy, 0.75f);
    treat(s, fun.pw_treat, fx, fy);
    zoom_off();
}
/* the magic door: now and then by day magic dust settles at the foot of the screen, at one side, and stays there until
 * it is tapped; then the door appears out of it, sparkling, and stays until tapped (left too long, back to dust); tapped,
 * it opens and a princess (or two) steps out.  While the pouch or the can has that corner, or the face is busy or asleep,
 * it is only out of sight: it is still there after */
/* the pouch's corner (side 1) or the can's (-1) in use: up, or still sliding down (both slide 400 ms) */
int corner_busy(struct scene *s, int side)
{
    return side > 0 ? fun.pouch || s->now - fun.pouch_at < 450 : fun.can || s->now - fun.can_at < 450;
}
#define DUST_IN_MS 900                                          /* the dust settling, the door rising out of it */
void door_update(struct scene *s, int allow)
{
    if (!fun.door_next) fun.door_next = s->now + (long long)((10 + frand(s) * 20) * 60000);   /* the first: 10-30 min in */
    int busy = corner_busy(s, 1) || corner_busy(s, -1);        /* (the pouch, the can: their corners) */
    int was = fun.door_hidden;
    fun.door_hidden = fun.door_side && !fun.door_open_at && (!allow || busy);
    if (was && !fun.door_hidden) fun.door_at = s->now - (fun.door_dust ? 0 : DUST_IN_MS);   /* back: fading in again (the door as it was) */
    if (!fun.door_side && !fun.pw_start && allow && !busy && s->now >= fun.door_next) {
        fun.door_side = 1;   /* (the foot on the right: the left is the big holiday picture's) */
        fun.door_dust = 1; fun.door_at = s->now; fun.door_open_at = 0; fun.door_hidden = 0;
    }
    if (fun.door_side && !fun.door_dust && !fun.door_open_at && !fun.door_hidden && s->now - fun.door_at > DOOR_MS) {
        fun.door_dust = 1; fun.door_at = s->now;                /* not opened: it sinks back into its dust */
    }
    if (fun.door_open_at && s->now - fun.door_open_at > 3200) {   /* she is out: it closes and goes; the next a while after */
        fun.door_side = 0; fun.door_open_at = 0; fun.door_dust = 0;
        fun.door_next = s->now + (long long)((60 + frand(s) * 90) * 60000);   /* every hour or two and a half */
    }
}
float door_x(struct scene *s) { return fun.door_side < 0 ? 0.075f * s->w : 0.925f * s->w; }
void door_draw(struct scene *s)
{
    if (!fun.door_side || fun.door_hidden) return;
    float w = s->w, h = s->h, x = door_x(s), dw = 0.034f * w, top = 0.80f * h, bot = 0.995f * h;
    if (fun.door_dust) {                                        /* magic dust: a twinkling swirl on the ground, drifting up and settling */
        float in = clampf((s->now - fun.door_at) / (float)DUST_IN_MS, 0, 1);
        ids(600, 640);
        for (int i = 0; i < 9; i++) {
            float ph = s->now / 900.0f + i * 0.698f, r = (0.012f + 0.004f * (i % 3)) * w, tw = 0.5f + 0.5f * fabsf(sinf(ph * 1.7f + i));
            float yy = 0.955f * h - (0.012f + 0.035f * fmodf(i * 0.37f + s->now / 4000.0f, 1)) * h;
            sparkle(s, x + r * 2.2f * cosf(ph), yy + r * 0.5f * sinf(ph), (0.010f + 0.006f * (i & 1)) * h * tw * in, i % 3 == 0 ? 0xFFE082 : i % 3 == 1 ? 0xF8BBD0 : 0xB3E5FC);
        }
        return;
    }
    float in = clampf((s->now - fun.door_at) / 500.0f, 0, 1), out = fun.door_open_at ? clampf((s->now - fun.door_open_at - 2600) / 600.0f, 0, 1) : 0;
    float k = in * (1 - out);                                   /* it fades in from nothing, and away once she is out */
    if (k <= 0) return;
    float open = fun.door_open_at ? clampf((s->now - fun.door_open_at) / 400.0f, 0, 1) : 0;
    int a = (int)(255 * k);
    ids(600, 640);
    d_rect(s, x - dw - 0.006f * w, top - 0.006f * w, x + dw + 0.006f * w, bot, dw + 0.006f * w, 0xC9A227, a);   /* the gold frame, arched */
    d_rect(s, x - dw, top, x + dw, bot, dw, open > 0 ? 0xFFE9A8 : 0x6D3F22, a);   /* the doorway: lit when open */
    float pw = 2 * dw * (1 - 0.85f * open), hx = fun.door_side < 0 ? x - dw : x + dw;   /* the door, swinging open on its hinge */
    float px0 = fun.door_side < 0 ? hx : hx - pw, px1 = fun.door_side < 0 ? hx + pw : hx;
    d_rect(s, px0, top + 0.012f * h, px1, bot, fminf(dw, pw / 2), 0x8D5A3C, a);
    if (open < 0.5f) {
        d_dot(s, fun.door_side < 0 ? px1 - 0.012f * w : px0 + 0.012f * w, top + 0.11f * h, 0.008f * h, 0xFFD54F, a);   /* the knob */
        d_rect(s, x - 0.01f * w, top + 0.03f * h, x + 0.01f * w, top + 0.07f * h, 0.004f * w, 0xFFE9A8, a);       /* a little window */
    }
    for (int i = 0; i < 4; i++) {                               /* sparkles about it */
        float ph = s->now / 600.0f + i * 1.7f, tw = fabsf(sinf(ph));
        sparkle(s, x + (i % 2 ? 1 : -1) * (dw + 0.02f * w) * (0.7f + 0.3f * cosf(ph * 0.7f)), top + (0.02f + 0.05f * i) * h, 0.013f * h * tw * k, 0xFFE082);
    }
}
void door_tap(struct scene *s)                          /* the dust: the door rises out of it; the door: out she comes */
{
    if (!fun.door_side || fun.door_open_at || fun.door_hidden) return;
    if (fun.door_dust) { fun.door_dust = 0; fun.door_at = s->now; mood(s, F_SURPRISE, 700); return; }
    fun.door_open_at = s->now;
    princess_send(s, door_x(s) / s->w, -fun.door_side);
    fun.pw_start = s->now + 350;                                /* (once the door is open) */
    mood(s, F_SURPRISE, 900);
}
