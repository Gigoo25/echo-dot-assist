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
 * comb, Jasmine trousers and a long ponytail, Snow White a bob, a collar and a bow.  P/Q: a point as fractions of her height from
 * her middle and the ground */
#define NPRINCESS 13
/* how she stands, set by the visit before each princess(): one arm up (0 down .. 1 over her head, on the side "pr_side"),
 * its hand waving (radians), the skirt flared out (1: as it hangs) */
static float pr_arm, pr_wave, pr_flare = 1; static int pr_side = 1;
#define P(f) (x + (f) * ht)
#define Q(f) (g - (f) * ht)
static void princess(struct scene *s, float x, float g, float ht, int k)
{
    static const uint32_t gown[NPRINCESS] = { 0x8FD3EE, 0x5E9BE0, 0x26A69A, 0xF4C430, 0xB388EB, 0xFF8FB1, 0x6FB33F, 0xE8D2A6, 0x2E6E5E,
                                              0x2C3E70, 0x4E8C9E, 0x3CC7C0, 0xFFE066 };
    static const uint32_t hair[NPRINCESS] = { 0xF4EBD0, 0xF7D774, 0xE53935, 0x6D4C41, 0xF7D774, 0xF5D06B, 0x2B2220, 0x2B2220, 0xD4561C,
                                              0xB5562B, 0x1E1A1A, 0x1E1A1A, 0x1A1414 };
    static const float flare[NPRINCESS] = { 0.13f, 0.21f, 0, 0.21f, 0.17f, 0.19f, 0.19f, 0.14f, 0.13f, 0.17f, 0.15f, 0, 0.20f };   /* the skirt's half-width at the hem */
    static const float hend[NPRINCESS] = { 0.60f, -1, 0.30f, 0.44f, 0, 0.26f, -1, 0.30f, 0.38f, -1, -1, -1, 0.66f };        /* where the hair behind ends; -1: worn up */
    uint32_t gw = gown[k], gd = gfx_scale(gw, 0.80f), gl = gfx_mix(gw, 0xFFFFFF, 0.45f), hr_ = hair[k], hd = gfx_mix(hr_, 0x8D6E4A, 0.30f);
    uint32_t skin = k == 6 ? 0x9A6440 : k == 7 ? 0xC68642 : k == 11 ? 0xC98E5F : k == 12 ? 0xFBE1D2 : 0xF6CFAE, sd = gfx_scale(skin, 0.90f);
    float hy = Q(0.79f), hr = 0.15f * ht, yw = Q(0.50f), ys = Q(0.63f);   /* head centre and radius, waist, shoulders */
    int bare = k == 2 || k == 7 || k == 11;                     /* no sleeves: Ariel's shells, Moana's and Jasmine's tops */
    uint32_t bod = k == 9 ? 0x2B2B3A : k == 10 ? 0xF4A7B9 : k == 12 ? 0x2350A8 : gd;   /* bodice and sleeves */
    uint32_t slv = k == 9 ? 0x2B2B3A : k == 10 ? 0xF8D3DC : k == 12 ? 0x3D6FD0 : gl;

    if (k == 0) d_quad(s, P(-0.07f), ys, P(0.07f), ys, P(0.24f), g, P(-0.24f), g, 0xC4EAFB, 235);   /* Elsa's sheer cape */
    if (k == 9) d_quad(s, P(-0.08f), ys, P(0.08f), ys, P(0.19f), Q(0.28f), P(-0.19f), Q(0.28f), 0xC2185B, 255);   /* Anna's cape */
    if (k == 11) for (int i = 0; i < 4; i++) {                  /* Jasmine: a long ponytail down her back, tied in bands */
        float py = hy + (0.12f + 0.15f * i) * ht;
        d_rect(s, P(-0.055f + 0.008f * i), py - 0.07f * ht, P(0.055f - 0.008f * i), py + 0.08f * ht, 0.05f * ht, hr_, 255);
        d_rect(s, P(-0.045f), py + 0.065f * ht, P(0.045f), py + 0.08f * ht, 0.006f * ht, 0x26A69A, 255);
    }
    if (k == 8) d_arc(s, P(0.05f), Q(0.58f), 0.20f * ht, 0.025f * ht, 3.6f, 5.9f, 0x795548, 255); /* Merida's bow on her back */
    if (hend[k] >= 0) {                                         /* the hair behind: a rounded fall, waves at its edges */
        float bot = hend[k] > 0 ? Q(hend[k]) : g;
        d_rect(s, P(-0.17f), hy - 0.06f * ht, P(0.17f), bot, 0.12f * ht, hr_, 255);
        if (k == 5 || k == 7 || k == 3)                         /* waves and curls */
            for (int i = 0; i < 4; i++) {
                float yy = hy + 0.08f * ht + i * (bot - hy - 0.1f * ht) / 3.0f;
                float cr = (k == 3 ? 0.032f : 0.042f) * ht;
                d_dot(s, P(-0.165f), yy, cr, hr_, 255); d_dot(s, P(0.165f), yy, cr, hr_, 255);
            }
        if (k == 4) {                                           /* Rapunzel: more of it on the ground, with flowers */
            d_rect(s, P(-0.42f), Q(0.05f), P(0.0f), g, 0.025f * ht, hr_, 255);
            d_dot(s, P(-0.42f), Q(0.035f), 0.04f * ht, hr_, 255);
            for (int i = 0; i < 4; i++) d_dot(s, P(-0.13f + (i & 1) * 0.26f), Q(0.62f - i * 0.14f), 0.022f * ht, i & 2 ? 0xFFFFFF : 0xF48FB1, 255);
        }
    }
    if (k == 8) for (int i = 0; i < 11; i++) {                  /* Merida: a mane of wild curls to the waist */
        float a = 3.3f + i * 0.30f, rr = 0.21f * ht;
        d_dot(s, x + rr * cosf(a), hy - 0.01f * ht - rr * 0.9f * sinf(a) * (sinf(a) < 0 ? 1 : -1), 0.07f * ht, hr_, 255);
    }
    if (k == 8) for (int i = 0; i < 4; i++) {
        d_dot(s, P(-0.19f + 0.02f * (i & 1)), hy + (0.10f + 0.07f * i) * ht, 0.06f * ht, hr_, 255);
        d_dot(s, P(0.19f - 0.02f * (i & 1)), hy + (0.10f + 0.07f * i) * ht, 0.06f * ht, hr_, 255);
    }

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
        float f = flare[k] * pr_flare, y0 = yw, w0 = 0.065f;
        for (int i = 1; i <= 4; i++) {
            float t = i / 4.0f, w1 = 0.065f + (f - 0.065f) * sqrtf(t), y1 = yw + (g - yw) * t;
            d_quad(s, P(-w0), y0 - 0.5f, P(w0), y0 - 0.5f, P(w1), y1, P(-w1), y1, gw, 255);
            y0 = y1; w0 = w1;
        }
        d_quad(s, P(-0.02f), yw, P(0.02f), yw, P(0.5f * f), g, P(0.25f * f), g, gl, 90);   /* light on one side */
        d_seg(s, P(-0.03f), yw + 0.04f * ht, P(-0.55f * f), Q(0.02f), 0.012f * ht, gd, 160);  /* folds */
        d_seg(s, P(0.035f), yw + 0.04f * ht, P(0.70f * f), Q(0.02f), 0.012f * ht, gd, 160);
        int n = (int)(f * 2 / 0.05f);                           /* the hem, scalloped */
        for (int i = 0; i <= n; i++) d_dot(s, P(-f + 0.01f + i * (2 * f - 0.02f) / n), Q(0.012f), 0.026f * ht, k == 7 ? 0xD84315 : gl, 255);
        if (k == 6) for (int i = 0; i < 4; i++) d_tri(s, P(-f + 0.03f + i * 0.5f * f), Q(0.13f), P(-f + 0.03f + (i + 1) * 0.5f * f), Q(0.13f), P(-f + 0.03f + (i + 0.5f) * 0.5f * f), Q(0.03f), gd, 255);   /* Tiana: petals */
        if (k == 9) for (int i = 0; i < 3; i++) d_dot(s, P(-0.10f + 0.10f * i), Q(0.09f), 0.018f * ht, 0xE57373, 255);   /* Anna: rosemaling on the hem */
        if (k == 0) for (int i = 0; i < 5; i++) sparkle(s, P(-0.09f + 0.045f * i), Q(0.10f + 0.07f * (i & 1) + 0.03f * i), 0.018f * ht, 0xFFFFFF);   /* Elsa: frost */
    }

    d_rect(s, P(-0.026f), hy + 0.6f * hr, P(0.026f), ys + 0.02f * ht, 0.01f * ht, sd, 255);   /* the neck */
    if (bare) d_rect(s, P(-0.085f), ys, P(0.085f), yw, 0.04f * ht, skin, 255);           /* shoulders and middle */
    else d_dot(s, x, ys + 0.004f * ht, 0.05f * ht, skin, 255);                          /* a neckline */
    if (k == 2) { d_dot(s, P(-0.035f), ys + 0.05f * ht, 0.035f * ht, 0x8E5BD6, 255); d_dot(s, P(0.035f), ys + 0.05f * ht, 0.035f * ht, 0x8E5BD6, 255); }
    else if (k == 7) d_rect(s, P(-0.075f), ys + 0.025f * ht, P(0.075f), ys + 0.085f * ht, 0.02f * ht, 0xD84315, 255);   /* Moana: a red top */
    else if (k == 11) {                                         /* Jasmine: a short top off the shoulders */
        d_rect(s, P(-0.08f), ys + 0.025f * ht, P(0.08f), ys + 0.075f * ht, 0.02f * ht, gw, 255);
        d_dot(s, P(-0.09f), ys + 0.04f * ht, 0.03f * ht, gw, 255); d_dot(s, P(0.09f), ys + 0.04f * ht, 0.03f * ht, gw, 255);
    }
    else {                                                      /* the bodice, its neckline a sweetheart */
        d_quad(s, P(-0.075f), ys + 0.02f * ht, P(0.075f), ys + 0.02f * ht, P(0.055f), yw + 0.01f * ht, P(-0.055f), yw + 0.01f * ht, bod, 255);
        d_dot(s, P(-0.022f), ys + 0.018f * ht, 0.024f * ht, skin, 255); d_dot(s, P(0.022f), ys + 0.018f * ht, 0.024f * ht, skin, 255);
        d_dot(s, P(-0.085f), ys + 0.03f * ht, 0.048f * ht, slv, 255);   /* puffed sleeves */
        d_dot(s, P(0.085f), ys + 0.03f * ht, 0.048f * ht, slv, 255);
        if (k == 12) {                                          /* Snow White: red slashes in them */
            d_seg(s, P(-0.10f), ys + 0.01f * ht, P(-0.08f), ys + 0.06f * ht, 0.012f * ht, 0xD32F2F, 255);
            d_seg(s, P(0.10f), ys + 0.01f * ht, P(0.08f), ys + 0.06f * ht, 0.012f * ht, 0xD32F2F, 255);
        }
        if (k == 9) for (int i = 0; i < 3; i++) d_dot(s, P(-0.03f + 0.03f * i), ys + 0.07f * ht, 0.010f * ht, 0xE57373, 255);   /* Anna: embroidery */
    }
    if (k == 10) d_rect(s, P(-0.07f), yw - 0.025f * ht, P(0.07f), yw + 0.02f * ht, 0.01f * ht, 0xD32F2F, 255);   /* Mulan: a wide red sash */
    else d_rect(s, P(-0.06f), yw - 0.012f * ht, P(0.06f), yw + 0.012f * ht, 0.01f * ht, k == 8 ? 0xC9A227 : k == 7 ? 0x6D4C41 : k == 11 ? 0xFFC107 : gfx_mix(gw, 0xFFD54F, 0.6f), 255);   /* the sash */
    for (int e = -1; e <= 1; e += 2) {                          /* arms, the hands together; or one raised, waving */
        if (e == pr_side && pr_arm > 0.01f) continue;          /* the raised one: last, in front of her hair (below) */
        else {
            d_seg(s, P(0.10f * e), ys + 0.05f * ht, P(0.03f * e), yw + 0.03f * ht, 0.034f * ht, skin, 255);
            d_dot(s, P(0.022f * e), yw + 0.035f * ht, 0.024f * ht, skin, 255);
        }
    }
    if (k == 3) {                                               /* Belle: a rose in her hands */
        d_seg(s, P(0.01f), yw + 0.04f * ht, P(0.05f), Q(0.60f), 0.012f * ht, 0x2E7D32, 255);
        d_dot(s, P(0.035f), Q(0.55f), 0.014f * ht, 0x43A047, 255);
        d_dot(s, P(0.055f), Q(0.62f), 0.034f * ht, 0xE53935, 255);
        d_dot(s, P(0.055f), Q(0.62f), 0.016f * ht, 0xB71C1C, 255);
    }
    if (k == 1) d_seg(s, P(-0.026f), ys - 0.035f * ht, P(0.026f), ys - 0.035f * ht, 0.014f * ht, 0x1E3A6E, 255);   /* Cinderella: a choker */
    if (k == 7) d_dot(s, x, ys + 0.005f * ht, 0.022f * ht, 0x4FC3F7, 255);                /* Moana: the necklace */

    d_dot(s, x, hy - 0.015f * ht, 1.08f * hr, hr_, 255);        /* hair round the head */
    if (k == 12) {                                              /* Snow White: a bob, and a high white collar in front of it */
        d_rect(s, P(-0.165f), hy - 0.06f * ht, P(0.165f), hy + 0.10f * ht, 0.07f * ht, hr_, 255);
        d_quad(s, P(-0.04f), ys + 0.01f * ht, P(0.04f), ys + 0.01f * ht, P(0.18f), hy + 0.03f * ht, P(-0.18f), hy + 0.03f * ht, 0xFFFFFF, 255);
    }
    if (k < 9 && k != 0 && k != 1 && k != 6) {                  /* locks falling in front of the shoulders */
        d_seg(s, P(-0.12f), hy, P(-0.13f), ys + 0.06f * ht, 0.05f * ht, hr_, 255);
        d_seg(s, P(0.12f), hy, P(0.13f), ys + 0.06f * ht, 0.05f * ht, hr_, 255);
    }
    if (k == 0) {                                               /* Elsa: a braid over the shoulder, its plaits crossing */
        d_seg(s, P(0.10f), hy + 0.06f * ht, P(0.125f), Q(0.42f), 0.055f * ht, hr_, 255);
        for (int i = 0; i < 5; i++) {
            float by = hy + (0.10f + 0.07f * i) * ht, bx = P(0.104f + 0.0055f * i);
            d_seg(s, bx - 0.022f * ht, by - 0.012f * ht, bx + 0.010f * ht, by + 0.018f * ht, 0.008f * ht, hd, 255);
        }
        d_dot(s, P(0.127f), Q(0.41f), 0.018f * ht, 0x81D4FA, 255);   /* its tie */
    }
    if (k == 9) for (int e = -1; e <= 1; e += 2) {              /* Anna: two braids, one over each shoulder */
        d_seg(s, P(0.11f * e), hy + 0.05f * ht, P(0.12f * e), Q(0.50f), 0.048f * ht, hr_, 255);
        for (int i = 0; i < 4; i++) {
            float by = hy + (0.09f + 0.065f * i) * ht, bx = P((0.112f + 0.002f * i) * e);
            d_seg(s, bx - 0.019f * ht, by - 0.011f * ht, bx + 0.009f * ht, by + 0.016f * ht, 0.007f * ht, hd, 255);
        }
        d_dot(s, P(0.12f * e), Q(0.50f), 0.016f * ht, 0x4CAF50, 255);
    }
    d_dot(s, x, hy + 0.01f * ht, hr, skin, 255);                /* the face */
    d_arc(s, x, hy + 0.015f * ht, 0.80f * hr, 0.50f * hr, 3.30f, 6.12f, hr_, 255);   /* bangs */
    if (k == 0 || k == 4) d_tri(s, P(-0.02f), hy - 0.13f * ht, P(-0.12f), hy - 0.02f * ht, P(0.06f), hy - 0.08f * ht, hr_, 255);   /* swept to one side */
    if (k == 1 || k == 6 || k == 10) d_dot(s, x, hy - 0.17f * ht, 0.08f * ht, hr_, 255); /* an updo */
    if (k == 10) {                                              /* Mulan: a comb through her bun, a blossom beside it */
        d_seg(s, P(-0.10f), hy - 0.20f * ht, P(0.10f), hy - 0.14f * ht, 0.016f * ht, 0xF06292, 255);
        d_dot(s, P(0.10f), hy - 0.14f * ht, 0.022f * ht, 0xF8BBD0, 255);
    }
    if (k == 3) d_dot(s, x, hy - 0.15f * ht, 0.06f * ht, hd, 255);                       /* Belle: half up */
    for (int e = -1; e <= 1; e += 2) {                          /* eyes with a shine and lashes */
        float ex = P(0.052f * e), ey = hy + 0.025f * ht;
        d_rect(s, ex - 0.018f * ht, ey - 0.027f * ht, ex + 0.018f * ht, ey + 0.027f * ht, 0.018f * ht, 0x2B1E1E, 255);
        d_dot(s, ex - 0.006f * ht, ey - 0.010f * ht, 0.008f * ht, 0xFFFFFF, 255);
        d_seg(s, ex + 0.010f * e * ht, ey - 0.020f * ht, ex + 0.027f * e * ht, ey - 0.024f * ht, 0.008f * ht, 0x2B1E1E, 255);
        d_dot(s, P(0.090f * e), hy + 0.075f * ht, 0.026f * ht, 0xF48A8A, 120);   /* rosy cheeks */
    }
    d_arc(s, x, hy + 0.070f * ht, 0.035f * ht, 0.012f * ht, 0.35f, 2.79f, 0xC2453A, 255);  /* a smile */
    if (k == 11) {                                              /* Jasmine: a headband with a jewel, gold earrings */
        d_arc(s, x, hy + 0.015f * ht, 0.96f * hr, 0.10f * hr, 3.45f, 5.97f, 0x26A69A, 255);
        d_dot(s, x, hy - 0.13f * ht, 0.022f * ht, 0x29B6F6, 255);
        d_dot(s, P(-0.14f), hy + 0.07f * ht, 0.016f * ht, 0xFFC107, 255); d_dot(s, P(0.14f), hy + 0.07f * ht, 0.016f * ht, 0xFFC107, 255);
    } else if (k == 12) {                                       /* Snow White: a red headband and its bow */
        d_arc(s, x, hy + 0.015f * ht, 0.96f * hr, 0.10f * hr, 3.45f, 5.97f, 0xD32F2F, 255);
        float bx = P(0.09f), by = hy - 0.12f * ht;
        d_tri(s, bx, by, bx - 0.06f * ht, by - 0.04f * ht, bx - 0.05f * ht, by + 0.03f * ht, 0xD32F2F, 255);
        d_tri(s, bx, by, bx + 0.06f * ht, by - 0.04f * ht, bx + 0.05f * ht, by + 0.03f * ht, 0xD32F2F, 255);
        d_dot(s, bx, by, 0.016f * ht, 0xB71C1C, 255);
    } else if (k == 7) {                                        /* Moana: a flower behind the ear */
        float fx = P(0.12f), fy = hy + 0.01f * ht;
        for (int i = 0; i < 5; i++) d_dot(s, fx + 0.025f * ht * cosf(i * 1.2566f), fy + 0.025f * ht * sinf(i * 1.2566f), 0.02f * ht, 0xFFF3F6, 255);
        d_dot(s, fx, fy, 0.014f * ht, 0xFFC107, 255);
    } else if (k < 8) {                                         /* a little tiara (Merida, Anna and Mulan wear none) */
        float ty = hy - 0.115f * ht;
        d_rect(s, P(-0.07f), ty - 0.008f * ht, P(0.07f), ty + 0.008f * ht, 0.008f * ht, 0xFFC107, 255);
        d_tri(s, P(-0.065f), ty, P(-0.025f), ty, P(-0.045f), ty - 0.05f * ht, 0xFFC107, 255);
        d_tri(s, P(-0.03f), ty, P(0.03f), ty, x, ty - 0.075f * ht, 0xFFC107, 255);
        d_tri(s, P(0.025f), ty, P(0.065f), ty, P(0.045f), ty - 0.05f * ht, 0xFFC107, 255);
        d_dot(s, x, ty - 0.022f * ht, 0.016f * ht, k == 0 ? 0x81D4FA : 0xFF4F81, 255);
    }
    if (pr_arm > 0.01f) {                                       /* the raised arm, waving: in front of everything */
        float e = (float)pr_side, a = pr_arm, a2 = a * a * (3 - 2 * a);   /* (eased up and down) */
        float sx = P(0.095f * e), sy = ys + 0.04f * ht;         /* the shoulder */
        /* at rest the elbow hangs by her side, the hand at her waist; raised, the upper arm goes out and a little up and
         * the forearm stands from the elbow, swinging from it as a hand waves (pr_wave -1..1), the hand by her head */
        float elx = sx + e * (0.035f + 0.085f * a2) * ht, ely = sy + (0.11f - 0.14f * a2) * ht;
        float th = (0.2f + 0.38f * pr_wave) * a2;               /* the forearm's lean from upright, outwards + */
        float fl = 0.15f * ht, rx = P(0.03f * e), ry = yw + 0.035f * ht;   /* (the rest pose's hand) */
        float upx = elx + e * fl * sinf(th), upy = ely - fl * cosf(th);
        float hx = rx + (upx - rx) * a2, hy2 = ry + (upy - ry) * a2;
        d_seg(s, sx, sy, elx, ely, 0.044f * ht, skin, 255);
        d_dot(s, elx, ely, 0.021f * ht, skin, 255);             /* the elbow, round */
        d_seg(s, elx, ely, hx, hy2, 0.040f * ht, skin, 255);
        float pr = 0.032f * ht, ux = (hx - elx), uy = (hy2 - ely), ul = fmaxf(1e-3f, sqrtf(ux * ux + uy * uy));
        ux /= ul; uy /= ul;
        d_dot(s, hx + ux * 0.01f * ht, hy2 + uy * 0.01f * ht, pr, skin, 255);   /* the palm, open */
        d_dot(s, hx - e * uy * 0.028f * ht + ux * 0.0f, hy2 + e * ux * 0.028f * ht, 0.013f * ht, skin, 255);   /* the thumb, out */
        if (!bare) d_dot(s, P(0.085f * e), ys + 0.03f * ht, 0.05f * ht, slv, 255);   /* her sleeve over the shoulder */
    }
}
#undef P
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
        if (fun.pw_on && fun.pw_phase == 1) break;
        float fx = x - dir * 0.5f * ht;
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
    default: break;
    }
}
#define PW_MS 8000                                              /* the base time to cross the screen; each her own pace */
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
    if (fun.pw_gait == G_DANCE) {                               /* the same distance, in bursts */
        float k = floorf(d / 1000), r = fmodf(d, 1000) / 1000;
        d = (k + fminf(1, r / 0.6f)) * 1000;
        if (e < v->t_in) d = fminf(d, (float)v->t_in);
    }
    return e < v->t_in ? v->x0 + fun.pw_dir * d * v->speed : v->xs + fun.pw_dir * d * v->speed;
}
static void princess_send(struct scene *s, float from, int dir)  /* one comes: from the door at "from", walking "dir" */
{
    fun.pw_kind = (int)(frand(s) * NPRINCESS) % NPRINCESS;
    fun.pw_dir = dir; fun.pw_from = from; fun.pw_start = s->now;
    fun.pw_gait = rides(fun.pw_kind) ? (frand(s) < 0.5f ? G_OWN : G_SKIP) : (int)(frand(s) * NGAIT) % NGAIT;
    fun.pw_two = -1;                                            /* a friend along: Anna and Elsa together, or anyone now and then */
    if (fun.pw_kind == 0 || fun.pw_kind == 9) { if (frand(s) < 0.6f) fun.pw_two = 9 - fun.pw_kind; }
    else if (!rides(fun.pw_kind) && frand(s) < 0.3f) {
        int k = (int)(frand(s) * NPRINCESS) % NPRINCESS;
        if (k != fun.pw_kind && !rides(k)) fun.pw_two = k;
    }
    fun.pw_gift = frand(s) < 0.45f;                             /* some blow the face a kiss: a heart floats over */
    if (tst_kind >= 0) { fun.pw_kind = tst_kind % NPRINCESS; tst_kind = -1; }   /* (the test page's pick) */
    if (tst_two > -2) { fun.pw_two = tst_two; tst_two = -2; }
    if (tst_gait >= 0) { fun.pw_gait = tst_gait % NGAIT; tst_gait = -1; }
    fun.pw_waved = 0; fun.pw_night = 0; fun.pw_fed = 0;
    fun.pw_dance = s->music && s->mstate == 1;                  /* music on: she dances along, and the face with her */
    if (fun.pw_dance && !rides(fun.pw_kind)) fun.pw_gait = G_DANCE;
    fun.pw_treat = -1;                                          /* or brings it a treat, when it has room for one */
    if (!fun.pw_gift && !fun.sick && !poo_left() && fun.full < 0.9f && frand(s) < 0.6f) fun.pw_treat = fun.treat_kind;
    struct visit v; visit_plan(&v); fun.pw_dur = v.t_out;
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
        if (!poo_left() && !fun.sick && fun.full < 0.95f) { feed(s, fun.pw_treat); mood(s, F_MUNCH, 2000); }
    }
    fun.pw_on = 1;
    return 1;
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
        for (int i = 0; i < 6; i++) {
            float an = t * 4 + i * 1.047f;
            sparkle(s, x + 0.4f * ht * cosf(an), g - 0.7f * ht + 0.3f * ht * sinf(an), 0.05f * ht, (i + (int)(a * 8)) % 2 ? 0xFF8FB1 : 0x8FB1FF);
        }
        break;
    case 6: {                                                   /* Tiana: her frog leaps right over her */
        float q = clampf(a * 1.3f, 0, 1), fx = x - dir * 0.5f * ht + dir * q * 1.0f * ht, fy = g - 0.1f * ht - 1.3f * ht * sinf(q * 3.1416f);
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
    default: break;
    }
    (void)w; (void)h;
}
/* one of them where she is now: her gait walking, her move stopped, her wave; "lead" the one in front */
static void princess_one(struct scene *s, int k, float xf, float e, int lead, float grow)
{
    float w = s->w, h = s->h;
    const struct pwalk *g = &pwalk[k];
    struct visit v; visit_plan(&v);
    float sway = g->sway, bobh = g->bob, step = g->step;
    pr_arm = 0; pr_wave = 0; pr_flare = 1;
    int toward = xf < 0.5f ? 1 : -1;                            /* the face's side of her */
    pr_side = toward;
    float dx = 0, dy = 0;
    if (fun.pw_phase == 0) {                                    /* walking, in this visit's way */
        switch (fun.pw_gait) {
        case G_SKIP: bobh = rides(k) ? 0.022f : 0.038f; step = rides(k) ? 110 : 130; break;
        case G_TIPTOE: bobh = 0.007f; step = 95; break;
        case G_TWIRL: pr_flare = 1 + 0.25f * fabsf(sinf(e / 260)); sway = 0.01f; break;
        case G_DANCE: pr_flare = 1 + 0.15f * fabsf(sinf(e / 300)); bobh = 0.015f; step = 250; break;
        default: break;
        }
    } else if (fun.pw_phase == 1) {                             /* her move */
        float a = (e - v.t_in) / ACT_MS;
        if (fun.pw_dance) {                                     /* music on: a dance in place of her move, on the beat */
            float bt = e * 3.1416f / 500;
            pr_flare = 1 + 0.3f * fabsf(sinf(bt)); dy = -0.025f * fabsf(sinf(bt)); dx = 0.012f * sinf(bt / 2);
            pr_arm = sinf(bt / 2) > 0 ? 0.9f : 0.25f; pr_side = sinf(bt / 4) > 0 ? 1 : -1;
        } else princess_act(s, k, xf * w, 0.99f * h, 0.19f * h * grow, fun.pw_dir, toward, a, &dx, &dy);
        bobh = 0; sway = 0;
    } else {                                                    /* the wave, to the face */
        float b = (e - v.t_act) / WAVE_MS;
        pr_arm = clampf(b * 4, 0, 1) * clampf((1 - b) * 5, 0, 1); pr_side = toward; pr_wave = sinf(b * 6 * 6.2832f / 2);
        bobh = 0; sway = 0;
        if (lead && fun.pw_gift && b > 0.45f && b < 0.95f) {                 /* a kiss blown: a heart drifting to the face */
            float q = clampf((b - 0.45f) / 0.5f, 0, 1), hx = xf * w + toward * 0.04f * h, hy = 0.8f * h;
            float fx = hx + (0.5f * w - hx) * q, fy = hy + (0.45f * h - hy) * q - 0.12f * h * sinf(q * 3.1416f);
            heart(s, fx, fy, 0.025f * h * (1 + 0.3f * q), 0xFF6F91);
        }
    }
    float x = (xf + dx + sway * sinf(e / 300.0f)) * w;
    float bob = step > 0 ? bobh * fabsf(sinf(e / step)) : bobh * sinf(e / 400.0f);
    float gy = 0.99f * h - bob * h + dy * h, ht = 0.19f * h * grow;
    princess_prop(s, x, gy, ht, k, fun.pw_dir, e);              /* her horse, waves, snow... */
    if (k == 8) princess(s, x, gy - 0.065f * h * grow, 0.17f * h * grow, 8);   /* Merida rides: her skirt over the horse's side */
    else if (k == 11) princess(s, x, gy - 0.026f * h * grow, 0.18f * h * grow, 11);   /* Jasmine stands on her carpet */
    else princess(s, x, gy, ht, k);
    pr_arm = 0; pr_flare = 1;
}
/* draw them in front of everything (called after the clock); out of the door, they grow from small as they step out */
void princess_draw(struct scene *s)
{
    if (!fun.pw_on) return;
    float e = (float)(s->now - fun.pw_start), door = fun.pw_from > 0 && fun.pw_from < 1;
    float grow = door ? 0.55f + 0.45f * clampf(e / 600, 0, 1) : 1;
    ids(720, 900);
    if (fun.pw_two >= 0) {                                      /* the friend: a step behind, out of the door after her */
        float e2 = e - 700;
        if (e2 > 0 || !door) {
            float g2 = door ? 0.55f + 0.45f * clampf(e2 / 600, 0, 1) : 1;
            float off = 0.10f * (door ? clampf(e2 / 900, 0, 1) : 1);
            princess_one(s, fun.pw_two, fun.pw_x - fun.pw_dir * off, e, 0, g2);
        }
    }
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
/* the magic door: now and then by day at one side, at the foot of the screen, sparkling; tapped, it opens and a
 * princess (or two) steps out */
void door_update(struct scene *s, int allow)
{
    if (fun.door_side && !fun.door_open_at && ((fun.door_side > 0 && fun.pouch) || (fun.door_side < 0 && fun.can))) fun.door_side = 0;   /* its corner taken */
    if (!allow || fun.pouch || fun.can) { if (!fun.door_open_at) fun.door_side = 0; return; }   /* (the pouch, the can: their corners) */
    if (!fun.door_next) fun.door_next = s->now + (long long)((10 + frand(s) * 20) * 60000);   /* the first: 10-30 min in */
    if (!fun.door_side && !fun.pw_start && s->now >= fun.door_next) {
        fun.door_side = 1;   /* (the foot on the right: the left is the big holiday picture's) */ fun.door_at = s->now; fun.door_open_at = 0;
        fun.door_next = s->now + (long long)((60 + frand(s) * 90) * 60000);   /* then every hour or two and a half */
    }
    if (fun.door_side && !fun.door_open_at && s->now - fun.door_at > DOOR_MS) fun.door_side = 0;   /* not noticed: gone again */
    if (fun.door_open_at && s->now - fun.door_open_at > 3200) { fun.door_side = 0; fun.door_open_at = 0; }   /* she is out: it closes and goes */
}
float door_x(struct scene *s) { return fun.door_side < 0 ? 0.075f * s->w : 0.925f * s->w; }
void door_draw(struct scene *s)
{
    if (!fun.door_side) return;
    float w = s->w, h = s->h, x = door_x(s), dw = 0.034f * w, top = 0.80f * h, bot = 0.995f * h;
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
void door_tap(struct scene *s)                          /* opened: out she comes, walking in over the screen */
{
    if (!fun.door_side || fun.door_open_at) return;
    fun.door_open_at = s->now;
    princess_send(s, door_x(s) / s->w, -fun.door_side);
    fun.pw_start = s->now + 350;                                /* (once the door is open) */
    mood(s, F_SURPRISE, 900);
}
