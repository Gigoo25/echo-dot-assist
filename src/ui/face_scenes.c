/* See face_int.h: the feasts' pictures beside the face, what falls on them, the hats, and the treats it eats. */
#include "face_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the scenes ---- */
static void wreath(struct scene *s, float x, float y, int lit)  /* the Advent wreath: four candles, the third rose */
{
    float w = s->w, h = s->h;
    static const uint32_t col[4] = { 0x7B3FBF, 0x7B3FBF, 0xE58FB8, 0x7B3FBF };
    for (int i = 0; i < 14; i++) {
        float a = 3.1416f + i * 0.2244f;                     /* the back half of the ring, behind the candles */
        d_dot(s, x + 0.085f * w * cosf(a), y + 0.035f * h * sinf(a), 0.03f * h, i % 2 ? 0x2E7D32 : 0x1B5E20, 255);
    }
    for (int i = 0; i < 4; i++) {
        float cx = x + (-0.054f + 0.036f * i) * w, top = y - 0.16f * h + (i == 0 || i == 3 ? 0.02f * h : 0);
        d_rect(s, cx - 0.011f * w, top, cx + 0.011f * w, y, 0.004f * w, col[i], 255);
        if (i < lit) flame(s, cx, top - 0.022f * h, 0.011f * h * (1 + 0.15f * sinf(s->now / 95.0f + i * 1.7f)));
        else d_rect(s, cx - 0.002f * w, top - 0.016f * h, cx + 0.002f * w, top, 0, 0x3E3E3E, 255);
    }
    for (int i = 0; i < 14; i++) {
        float a = i * 0.2244f;                               /* the front half */
        d_dot(s, x + 0.085f * w * cosf(a), y + 0.035f * h * sinf(a), 0.03f * h, i % 2 ? 0x1B5E20 : 0x2E7D32, 255);
    }
    for (int i = 0; i < 6; i++) d_dot(s, x + 0.085f * w * cosf(0.3f + i * 0.5f), y + 0.035f * h * sinf(0.3f + i * 0.5f) + 0.01f * h, 0.011f * h, 0xD32F2F, 255);
}
static void angel(struct scene *s, float x, float y)
{
    float h = s->h, t = (float)(s->now % 600000), flap = 0.22f * sinf(t / 260);
    y += 0.02f * h * sinf(t / 700);
    for (int sd = -1; sd <= 1; sd += 2) {                   /* the wings, behind */
        float bx = x + sd * 0.012f * h, by = y - 0.06f * h, a = sd < 0 ? 3.1416f + 0.55f + flap : -0.55f - flap;
        d_quad(s, bx, by + 0.03f * h, bx + 0.09f * h * cosf(a - sd * 0.5f), by + 0.09f * h * sinf(a - sd * 0.5f),
               bx + 0.16f * h * cosf(a), by + 0.16f * h * sinf(a), bx + 0.08f * h * cosf(a + sd * 0.55f), by + 0.08f * h * sinf(a + sd * 0.55f),
               0xFFF4D6, 255);
    }
    d_tri(s, x, y - 0.09f * h, x - 0.065f * h, y + 0.12f * h, x + 0.065f * h, y + 0.12f * h, 0xF7F7FF, 255);
    d_dot(s, x, y - 0.12f * h, 0.036f * h, 0xF2C14E, 255);
    d_dot(s, x, y - 0.112f * h, 0.03f * h, 0xF5CBA7, 255);
    d_arc(s, x, y - 0.175f * h, 0.028f * h, 0.008f * h, 0, 6.2832f, 0xFFD54F, 255);
    for (int i = 0; i < 3; i++) {
        float k = 0.5f + 0.5f * sinf(t / 380 + i * 2.1f);
        sparkle(s, x + (i - 1) * 0.11f * h, y - 0.2f * h + (i % 2) * 0.12f * h, 0.012f * h + 0.012f * h * k, 0xFFF3C4);
    }
}
static void road(struct scene *s, float x, float g)         /* Mary on the donkey, Joseph walking with his staff */
{
    float h = s->h, t = (float)(s->now % 600000), bob = 0.006f * h * fabsf(sinf(t / 260)), by = g - 0.085f * h - bob;
    for (int i = 0; i < 4; i++) {
        float lx = x + (-0.05f + 0.035f * i) * h, sw = 0.014f * h * sinf(t / 260 + (i % 2) * 3.1416f);
        d_seg(s, lx, by + 0.02f * h, lx + sw, g, 0.014f * h, 0x8A8A8A, 255);
    }
    d_seg(s, x + 0.068f * h, by - 0.01f * h, x + 0.09f * h, by + 0.035f * h + 0.006f * h * sinf(t / 300), 0.008f * h, 0x7A7A7A, 255);
    d_rect(s, x - 0.072f * h, by - 0.032f * h, x + 0.072f * h, by + 0.035f * h, 0.03f * h, 0x9E9E9E, 255);
    d_quad(s, x - 0.06f * h, by - 0.005f * h, x - 0.035f * h, by - 0.02f * h, x - 0.075f * h, by - 0.085f * h, x - 0.098f * h, by - 0.068f * h, 0x9E9E9E, 255);
    d_tri(s, x - 0.088f * h, by - 0.095f * h, x - 0.076f * h, by - 0.098f * h, x - 0.072f * h, by - 0.15f * h, 0x8A8A8A, 255);
    d_tri(s, x - 0.078f * h, by - 0.095f * h, x - 0.066f * h, by - 0.096f * h, x - 0.056f * h, by - 0.145f * h, 0x9E9E9E, 255);
    d_rect(s, x - 0.128f * h, by - 0.105f * h, x - 0.07f * h, by - 0.06f * h, 0.022f * h, 0xA8A8A8, 255);
    d_dot(s, x - 0.118f * h, by - 0.07f * h, 0.017f * h, 0x8A8A8A, 255);
    d_dot(s, x - 0.098f * h, by - 0.09f * h, 0.006f * h, 0x222222, 255);
    d_tri(s, x - 0.005f * h, by - 0.11f * h, x - 0.05f * h, by + 0.01f * h, x + 0.04f * h, by + 0.01f * h, 0x3F6FD8, 255);
    d_dot(s, x - 0.005f * h, by - 0.13f * h, 0.03f * h, 0x2F5BC0, 255);
    d_dot(s, x - 0.012f * h, by - 0.124f * h, 0.022f * h, 0xF5CBA7, 255);
    float jx = x + 0.13f * h;
    person(s, jx, g - bob, 0.2f * h, 0x8D5A3B, 0xC9A27E, 1);
    d_seg(s, jx - 0.06f * h, g - 0.27f * h - bob, jx - 0.064f * h, g, 0.008f * h, 0xA1887F, 255);
}
static void moon(struct scene *s, float x, float y, float r, int crescent)
{
    d_dot(s, x, y, r, 0xFFF3C4, 255);
    if (crescent) d_dot(s, x + 0.42f * r, y - 0.25f * r, 0.9f * r, BG, 255);
}
static void town(struct scene *s, float x, float g)         /* Bethlehem by night */
{
    float h = s->h;
    if (!fun.moon_up && fun.aside_l < 0.5f) moon(s, x + 0.22f * h, g - 0.62f * h, 0.05f * h, 1);   /* (evenings: the lights-out moon is the one; stepped aside, the town alone) */
    static const float hs[3][3] = { { -0.17f, 0.1f, 0.13f }, { -0.06f, 0.12f, 0.2f }, { 0.07f, 0.1f, 0.12f } };
    for (int i = 0; i < 3; i++) {
        float x0 = x + hs[i][0] * h, wd = hs[i][1] * h, ht = hs[i][2] * h, glow = 0.85f + 0.15f * sinf(s->now / 600.0f + i * 2.3f);
        d_rect(s, x0, g - ht, x0 + wd, g, 0, 0xCFA977, 255);
        d_rect(s, x0 - 0.006f * h, g - ht - 0.014f * h, x0 + wd + 0.006f * h, g - ht, 0, 0xB8925E, 255);
        d_rect(s, x0 + 0.22f * wd, g - ht + 0.03f * h, x0 + 0.48f * wd, g - ht + 0.065f * h, 0.006f * h, gfx_scale(0xFFD54F, glow), 255);
        d_rect(s, x0 + 0.58f * wd, g - 0.07f * h, x0 + 0.85f * wd, g, 0.02f * h, 0x6D4C41, 255);
    }
}
static void sheep(struct scene *s, float x, float y, float ph)
{
    float h = s->h, hy = y + 0.012f * h + 0.012f * h * sinf(s->now / 600.0f + ph);
    for (int i = 0; i < 4; i++) d_rect(s, x + (-0.035f + 0.022f * i) * h, y, x + (-0.028f + 0.022f * i) * h, y + 0.04f * h, 0.003f * h, 0x3E3E3E, 255);
    static const float fl[5][2] = { { -0.03f, 0 }, { 0, -0.016f }, { 0.03f, 0 }, { -0.015f, 0.012f }, { 0.015f, 0.012f } };
    for (int i = 0; i < 5; i++) d_dot(s, x + fl[i][0] * h, y + fl[i][1] * h, 0.026f * h, 0xF5F5F5, 255);
    d_rect(s, x - 0.07f * h, hy - 0.016f * h, x - 0.038f * h, hy + 0.017f * h, 0.012f * h, 0x3E3E3E, 255);
    d_dot(s, x - 0.04f * h, hy - 0.016f * h, 0.008f * h, 0x3E3E3E, 255);
}
static void shepherds(struct scene *s, float x, float g)
{
    float h = s->h;
    d_rect(s, x - 0.22f * h, g - 0.035f * h, x + 0.24f * h, g + 0.08f * h, 0.06f * h, 0x2E5E2E, 255);
    sheep(s, x - 0.09f * h, g - 0.075f * h, 0);
    sheep(s, x + 0.04f * h, g - 0.07f * h, 1.7f);
    float sx = x + 0.16f * h;
    person(s, sx, g - 0.02f * h, 0.19f * h, 0x8D6E63, 0xE0C9A6, 1);
    d_seg(s, sx + 0.06f * h, g - 0.25f * h, sx + 0.06f * h, g - 0.02f * h, 0.008f * h, 0xA1887F, 255);
    d_arc(s, sx + 0.04f * h, g - 0.25f * h, 0.02f * h, 0.008f * h, 3.1416f, 6.2832f, 0xA1887F, 255);
}
static void big_star(struct scene *s, float x, float y, float r, float beam_to)
{
    float t = (float)(s->now % 600000), k = 1 + 0.08f * sinf(t / 300);
    (void)beam_to;
    for (int i = 0; i < 8; i++) {
        float a = t / 3000 + i * 0.7854f;
        d_seg(s, x + 0.55f * r * cosf(a), y + 0.55f * r * sinf(a), x + 1.25f * r * k * cosf(a), y + 1.25f * r * k * sinf(a), 0.05f * r, 0xC9B27A, 255);
    }
    sparkle(s, x, y, r * k, 0xFFE082);
    d_dot(s, x, y, 0.22f * r, 0xFFF8E1, 255);
}
static void stable(struct scene *s, float x, float g, int baby)
{
    float h = s->h, t = (float)(s->now % 600000);
    d_rect(s, x - 0.12f * h, g - 0.17f * h, x + 0.12f * h, g, 0, 0x4E342E, 255);
    d_rect(s, x - 0.135f * h, g - 0.18f * h, x - 0.11f * h, g, 0, 0x6D4C41, 255);
    d_rect(s, x + 0.11f * h, g - 0.18f * h, x + 0.135f * h, g, 0, 0x6D4C41, 255);
    d_tri(s, x - 0.18f * h, g - 0.165f * h, x + 0.18f * h, g - 0.165f * h, x, g - 0.28f * h, 0x8D6E63, 255);
    d_rect(s, x - 0.18f * h, g - 0.178f * h, x + 0.18f * h, g - 0.16f * h, 0.006f * h, 0xC8A165, 255);
    d_rect(s, x - 0.12f * h, g - 0.014f * h, x + 0.12f * h, g + 0.004f * h, 0, 0xC8A165, 255);
    if (baby) for (int i = 0; i < 9; i++) {                 /* light shining from the manger */
        float a = 3.1416f + 0.12f + i * 0.36f, l = 0.1f * h * (1 + 0.12f * sinf(t / 400 + i));
        d_seg(s, x + 0.045f * h * cosf(a), g - 0.085f * h + 0.045f * h * sinf(a), x + l * cosf(a), g - 0.085f * h + l * sinf(a), 0.008f * h, 0xE6C25A, 255);
    }
    d_seg(s, x - 0.06f * h, g, x - 0.03f * h, g - 0.05f * h, 0.012f * h, 0x795548, 255);
    d_seg(s, x + 0.06f * h, g, x + 0.03f * h, g - 0.05f * h, 0.012f * h, 0x795548, 255);
    for (int i = 0; i < 4; i++) d_tri(s, x + (-0.055f + 0.03f * i) * h, g - 0.074f * h, x + (-0.035f + 0.03f * i) * h, g - 0.074f * h, x + (-0.045f + 0.03f * i) * h, g - 0.095f * h, 0xF2C14E, 255);
    if (baby) {
        d_rect(s, x - 0.03f * h, g - 0.1f * h, x + 0.035f * h, g - 0.07f * h, 0.015f * h, 0xF5F5F5, 255);
        d_dot(s, x - 0.035f * h, g - 0.087f * h, 0.018f * h, 0xF5CBA7, 255);
        d_arc(s, x - 0.035f * h, g - 0.09f * h, 0.03f * h, 0.005f * h, 0, 6.2832f, 0xFFD54F, 220);
    }
    d_quad(s, x - 0.068f * h, g - 0.075f * h, x + 0.068f * h, g - 0.075f * h, x + 0.046f * h, g - 0.04f * h, x - 0.046f * h, g - 0.04f * h, 0x8D6E63, 255);
}
static void crown(struct scene *s, float x, float y, uint32_t jewel)
{
    float h = s->h;
    d_tri(s, x - 0.045f * h, y - 0.03f * h, x - 0.02f * h, y - 0.03f * h, x - 0.04f * h, y - 0.075f * h, 0xFFC107, 255);
    d_tri(s, x - 0.015f * h, y - 0.03f * h, x + 0.015f * h, y - 0.03f * h, x, y - 0.085f * h, 0xFFC107, 255);
    d_tri(s, x + 0.02f * h, y - 0.03f * h, x + 0.045f * h, y - 0.03f * h, x + 0.04f * h, y - 0.075f * h, 0xFFC107, 255);
    d_rect(s, x - 0.045f * h, y - 0.032f * h, x + 0.045f * h, y, 0.004f * h, 0xFFB300, 255);
    d_dot(s, x, y - 0.016f * h, 0.008f * h, jewel, 255);
}
static void rainbow(struct scene *s, float x, float y)
{
    static const uint32_t col[5] = { 0xE53935, 0xFB8C00, 0xFDD835, 0x43A047, 0x1E88E5 };
    for (int i = 0; i < 5; i++) d_arc(s, x, y, (0.17f - 0.022f * i) * s->h, 0.022f * s->h, 3.1416f, 6.2832f, col[i], 255);
    d_dot(s, x - 0.13f * s->h, y, 0.028f * s->h, 0xF5F5F5, 255);
    d_dot(s, x - 0.16f * s->h, y + 0.004f * s->h, 0.024f * s->h, 0xF5F5F5, 255);
    d_dot(s, x + 0.13f * s->h, y, 0.028f * s->h, 0xF5F5F5, 255);
    d_dot(s, x + 0.16f * s->h, y + 0.004f * s->h, 0.024f * s->h, 0xF5F5F5, 255);
}
static void palm(struct scene *s, float x, float y, float ang, float len)   /* a palm branch, from x, y along ang */
{
    float c = cosf(ang), sn = sinf(ang), h = s->h;
    d_seg(s, x, y, x + len * c, y + len * sn, 0.008f * h, 0x558B2F, 255);
    for (int i = 1; i < 11; i++) {
        float f = i / 11.0f, px = x + len * f * c, py = y + len * f * sn, l = 0.075f * h * (1 - 0.6f * f);
        for (int sd = -1; sd <= 1; sd += 2) {
            float a = ang + sd * 0.9f - 0.15f * sd * f;
            d_seg(s, px, py, px + l * cosf(a), py + l * sinf(a), 0.009f * h, i % 2 ? 0x7CB342 : 0x689F38, 255);
        }
    }
}
static void lily(struct scene *s, float x, float g, float ht, float ph)  /* an Easter lily: a white trumpet with flared tips */
{
    float h = s->h, sw = 0.006f * h * sinf(s->now / 1300.0f + ph), fx = x + sw, fy = g - ht;
    d_seg(s, x, g, fx, fy + 0.01f * h, 0.007f * h, 0x388E3C, 255);
    d_quad(s, x, g - 0.02f * h, x + 0.035f * h, g - 0.09f * h, x + 0.042f * h, g - 0.085f * h, x + 0.004f * h, g - 0.02f * h, 0x43A047, 255);
    d_quad(s, x, g - 0.05f * h, x - 0.03f * h, g - 0.12f * h, x - 0.036f * h, g - 0.115f * h, x - 0.004f * h, g - 0.05f * h, 0x43A047, 255);
    d_quad(s, fx - 0.008f * h, fy + 0.012f * h, fx + 0.008f * h, fy + 0.012f * h, fx + 0.03f * h, fy - 0.045f * h, fx - 0.03f * h, fy - 0.045f * h, 0xF5F5F0, 255);
    d_tri(s, fx - 0.03f * h, fy - 0.045f * h, fx - 0.012f * h, fy - 0.045f * h, fx - 0.05f * h, fy - 0.065f * h, 0xFFFFFF, 255);
    d_tri(s, fx + 0.012f * h, fy - 0.045f * h, fx + 0.03f * h, fy - 0.045f * h, fx + 0.05f * h, fy - 0.065f * h, 0xFFFFFF, 255);
    d_tri(s, fx - 0.012f * h, fy - 0.045f * h, fx + 0.012f * h, fy - 0.045f * h, fx, fy - 0.075f * h, 0xFFFFFF, 255);
    d_dot(s, fx - 0.008f * h, fy - 0.05f * h, 0.004f * h, 0xFDD835, 255);
    d_dot(s, fx + 0.008f * h, fy - 0.052f * h, 0.004f * h, 0xFDD835, 255);
}
static void tomb(struct scene *s, float x, float g)         /* the empty tomb, the stone rolled away, the sun rising */
{
    float h = s->h, t = (float)(s->now % 600000), sx = x + 0.1f * h, sy = g - 0.05f * h;
    for (int i = 0; i < 9; i++) {                           /* the sunrise: rays fanned evenly over the hill, gently pulsing */
        float a = 3.1416f + 0.22f + i * 0.3375f, l = 0.17f * h + 0.02f * h * sinf(t / 700 + i * 0.9f);
        d_seg(s, sx + 0.085f * h * cosf(a), sy + 0.085f * h * sinf(a), sx + l * cosf(a), sy + l * sinf(a), 0.011f * h, 0xF6B93B, 255);
    }
    d_dot(s, sx, sy, 0.07f * h, 0xFFC107, 255);
    d_rect(s, x - 0.22f * h, g - 0.05f * h, x + 0.24f * h, g + 0.06f * h, 0.05f * h, 0x2E6B2E, 255);          /* the hill */
    d_rect(s, x - 0.17f * h, g - 0.16f * h, x + 0.04f * h, g - 0.01f * h, 0.075f * h, 0x7A7A7A, 255);        /* the rock */
    d_rect(s, x - 0.15f * h, g - 0.15f * h, x - 0.02f * h, g - 0.08f * h, 0.05f * h, 0x8C8C8C, 255);
    d_rect(s, x - 0.1f * h, g - 0.105f * h, x - 0.035f * h, g - 0.01f * h, 0.032f * h, 0x141414, 255);       /* the open door */
    d_dot(s, x + 0.08f * h, g - 0.045f * h, 0.045f * h, 0x9E9E9E, 255);                                     /* the stone, rolled away */
    d_dot(s, x + 0.07f * h, g - 0.056f * h, 0.022f * h, 0xB0B0B0, 255);
}
static void quill(struct scene *s, float x0, float y0, float x1, float y1, float wd, uint32_t c)   /* a feather: rounded at its tip */
{
    d_seg(s, x0, y0, x1, y1, wd, c, 255);
    d_dot(s, x1, y1, wd / 2, c, 255);
}
static void dove(struct scene *s, float x, float y)         /* the Holy Spirit descending like a dove */
{
    float h = s->h, t = (float)(s->now % 600000), u = 0.11f * h;   /* u: its size */
    x += 0.02f * s->w * sinf(t / 2200); y += 0.015f * h * sinf(t / 900);
    d_dot(s, x, y - 0.1f * u, 0.95f * u, 0xFFF3C4, 40);       /* a soft glow round it */
    d_dot(s, x, y - 0.1f * u, 0.65f * u, 0xFFF3C4, 45);
    for (int i = 0; i < 5; i++) {                           /* light falling from it */
        float k = 0.5f + 0.5f * sinf(t / 350 + i * 1.7f), d = fmodf(t / 1800 + i * 0.2f, 1);
        sparkle(s, x + (-0.5f + 0.25f * i) * u, y + 0.5f * u + d * 2.2f * u, (0.05f + 0.1f * k) * u * (1 - d), 0xFFF3C4);
    }
    float up = 0.5f + 0.5f * sinf(t / 260);                 /* a slow beat of the wings */
    float sx = x + 0.05f * u, sy = y - 0.12f * u;           /* the shoulder (it faces left) */
    for (int i = 0; i < 4; i++) {                           /* the far wing, behind: a little lower, greyer */
        float a = 0.55f + 0.7f * up + 0.55f - i * 0.2f, l = (0.78f - 0.09f * i) * u;
        quill(s, sx + 0.06f * u * i, sy, sx + 0.06f * u * i + l * cosf(a) * 0.8f, sy - l * sinf(a) * 0.8f, 0.17f * u, 0xC9D2DF);
    }
    for (int i = 0; i < 3; i++)                             /* the tail: three feathers fanned out behind */
        quill(s, x + 0.3f * u, y, x + 0.95f * u, y + (-0.12f + 0.16f * i) * u, 0.2f * u, i == 1 ? 0xFFFFFF : 0xE6EBF2);
    d_rect(s, x - 0.45f * u, y - 0.22f * u, x + 0.42f * u, y + 0.2f * u, 0.21f * u, 0xFFFFFF, 255);   /* the body */
    d_dot(s, x - 0.5f * u, y - 0.3f * u, 0.2f * u, 0xFFFFFF, 255);   /* the head */
    d_tri(s, x - 0.66f * u, y - 0.34f * u, x - 0.66f * u, y - 0.24f * u, x - 0.84f * u, y - 0.28f * u, 0xFFB74D, 255);   /* the beak */
    d_dot(s, x - 0.56f * u, y - 0.34f * u, 0.035f * u, 0x333333, 255);   /* the eye */
    for (int i = 0; i < 5; i++) {                           /* the near wing: feathers fanned from the shoulder, longest in front */
        float a = 0.55f + 0.7f * up + 0.62f - i * 0.2f, l = (1.0f - 0.11f * i) * u;
        float rx = sx + 0.07f * u * i;
        quill(s, rx, sy, rx + l * cosf(a), sy - l * sinf(a), 0.19f * u, i & 1 ? 0xF1F4F8 : 0xFFFFFF);
    }
    d_dot(s, sx + 0.1f * u, sy + 0.02f * u, 0.2f * u, 0xFFFFFF, 255);   /* the wing's root, smooth over the body */
}
static void flag(struct scene *s, float x0, float y0)       /* a waving flag on its pole */
{
    float h = s->h, t = (float)(s->now % 600000), fw = 0.17f * s->w, fh = 0.17f * h;
    d_rect(s, x0 - 0.006f * h, y0 - 0.02f * h, x0 + 0.004f * h, 0.97f * h, 0, 0xBDBDBD, 255);
    d_dot(s, x0 - 0.001f * h, y0 - 0.025f * h, 0.008f * h, 0xFFD54F, 255);
    for (int i = 0; i < 6; i++) {
        float xa = x0 + fw * i / 6, xb = x0 + fw * (i + 1) / 6;
        float wa = 0.016f * h * sinf(t / 260 - i * 0.8f) * i / 5.0f, wb = 0.016f * h * sinf(t / 260 - (i + 1) * 0.8f) * (i + 1) / 5.0f;
        for (int r = 0; r < 5; r++) {
            float ya = y0 + fh * r / 5, yb = y0 + fh * (r + 1) / 5;
            uint32_t col = i < 3 && r < 3 ? 0x1E63D6 : r % 2 ? 0xF5F5F5 : 0xE53935;
            d_quad(s, xa, ya + wa, xb, ya + wb, xb, yb + wb, xa, yb + wa, col, 255);
        }
    }
    for (int i = 0; i < 6; i++) {
        float sx = x0 + fw * (0.08f + 0.16f * (i % 3)), sy = y0 + fh * (0.14f + 0.28f * (i / 3));
        d_dot(s, sx, sy + 0.016f * h * sinf(t / 260 - (sx - x0) / fw * 4.8f) * (sx - x0) / fw * 1.2f, 0.006f * h, 0xFFFFFF, 255);
    }
}
static void fireworks(struct scene *s, const float (*at)[2], int n)
{
    static const uint32_t col[] = { 0xE53935, 0xF5F5F5, 0x42A5F5, 0xFFD23F, 0xFF5C8A };
    for (int i = 0; i < n; i++) {
        long long per = 2600 + 450 * i, ph = s->now + 900LL * i;
        float p = (float)(ph % per) / per, x = at[i][0] * s->w, y = at[i][1] * s->h;
        int c = (int)((ph / per + i) % 5);
        if (p < 0.15f) {
            float yy = y + 0.25f * s->h * (1 - p / 0.15f);
            d_seg(s, x, yy, x, yy + 0.04f * s->h, 0.006f * s->h, 0xFFE0B2, 255);
        } else if (p < 0.8f) {
            float q = (p - 0.15f) / 0.65f;
            burst(s, x, y, 0.13f * s->h * sqrtf(q), gfx_scale(col[c], 1 - q * q), 255);
        }
    }
}
static void pumpkin(struct scene *s, float x, float g, float r)   /* a friendly jack-o'-lantern, its light flickering */
{
    float k = 0.8f + 0.2f * sinf(s->now / 70.0f + x) * sinf(s->now / 130.0f);
    uint32_t glow = gfx_scale(0xFFD54F, k);
    float y = g - 0.85f * r;
    d_rect(s, x - 1.2f * r, y - 0.85f * r, x + 1.2f * r, y + 0.85f * r, 0.8f * r, 0xF57C00, 255);
    d_rect(s, x - 0.5f * r, y - 0.85f * r, x + 0.5f * r, y + 0.85f * r, 0.5f * r, 0xFB8C00, 255);
    d_rect(s, x - 0.1f * r, y - 1.15f * r, x + 0.12f * r, y - 0.75f * r, 0.05f * r, 0x558B2F, 255);
    d_tri(s, x - 0.7f * r, y - 0.05f * r, x - 0.25f * r, y - 0.05f * r, x - 0.47f * r, y - 0.42f * r, glow, 255);
    d_tri(s, x + 0.25f * r, y - 0.05f * r, x + 0.7f * r, y - 0.05f * r, x + 0.47f * r, y - 0.42f * r, glow, 255);
    d_arc(s, x, y, 0.55f * r, 0.16f * r, 0.45f, 2.7f, glow, 255);
}
static void turkey(struct scene *s, float x, float g)
{
    float h = s->h, t = (float)(s->now % 600000), sway = 0.06f * sinf(t / 700), y = g - 0.08f * h;
    static const uint32_t col[7] = { 0xC62828, 0xEF6C00, 0xF9A825, 0x6D4C41, 0xF9A825, 0xEF6C00, 0xC62828 };
    for (int i = 0; i < 7; i++) {                           /* the tail, fanned behind */
        float a = 3.1416f * (1.08f + 0.14f * i) + sway, c = cosf(a), sn = sinf(a);
        d_quad(s, x, y, x + 0.09f * h * cosf(a - 0.16f), y + 0.09f * h * sinf(a - 0.16f), x + 0.15f * h * c, y + 0.15f * h * sn,
               x + 0.09f * h * cosf(a + 0.16f), y + 0.09f * h * sinf(a + 0.16f), col[i], 255);
    }
    d_seg(s, x - 0.015f * h, y + 0.05f * h, x - 0.02f * h, g, 0.008f * h, 0xF57C00, 255);
    d_seg(s, x + 0.015f * h, y + 0.05f * h, x + 0.02f * h, g, 0.008f * h, 0xF57C00, 255);
    d_dot(s, x, y + 0.01f * h, 0.06f * h, 0x6D4C41, 255);
    float bob = 0.012f * h * fabsf(sinf(t / 240)), hx = x - 0.04f * h, hy = y - 0.05f * h - bob;
    d_dot(s, hx, hy, 0.028f * h, 0x8D6E63, 255);
    d_dot(s, hx - 0.008f * h, hy - 0.006f * h, 0.005f * h, 0x111111, 255);
    d_tri(s, hx - 0.026f * h, hy - 0.004f * h, hx - 0.026f * h, hy + 0.01f * h, hx - 0.045f * h, hy + 0.003f * h, 0xFFB300, 255);
    d_rect(s, hx - 0.03f * h, hy + 0.008f * h, hx - 0.018f * h, hy + 0.04f * h, 0.006f * h, 0xE53935, 255);
}

/* the falling, drifting things, behind the eyes */
static const float spots[6][3] = { { 0.05f, 0.18f, 0.9f }, { 0.12f, 0.62f, 0.7f }, { 0.07f, 0.92f, 0.8f },
                                   { 0.95f, 0.30f, 0.8f }, { 0.88f, 0.72f, 0.9f }, { 0.93f, 0.02f, 0.7f } };
enum { K_NOTHING, K_SNOW, K_CONFETTI, K_HEARTS, K_SHAMROCKS, K_LEAVES, K_STARS, K_EGGS };
static int falling(int th)
{
    switch (th) {
    case T_ADVENT: case T_CHRISTMAS: case T_EPIPHANY: return K_SNOW;
    case T_NEWYEAR: return K_CONFETTI;
    case T_VALENTINE: return K_HEARTS;
    case T_PATRICK: return K_SHAMROCKS;
    case T_HALLOWEEN: case T_THANKS: return K_LEAVES;
    default: return K_NOTHING;
    }
}
static const uint32_t autumn[] = { 0xE65100, 0xC62828, 0xF9A825, 0xA1887F };
void falling_one(struct scene *s, int kind, int i, float x, float y, float r)
{
    float t = (float)(s->now % 600000);
    switch (kind) {
    case K_SNOW: snowflake(s, x, y, 0.75f * r); break;
    case K_CONFETTI: {
        float wd = 0.3f * r * fabsf(cosf(t / 300 + i)) + 1;
        d_rect(s, x - wd, y - 0.35f * r, x + wd, y + 0.35f * r, 1, bright[i % 5], 255);
        break;
    }
    case K_HEARTS: heart(s, x, y, 0.8f * r, i % 2 ? 0xFF4F81 : 0xFF9EC4); break;
    case K_SHAMROCKS: shamrock(s, x, y, 0.7f * r); break;
    case K_LEAVES: leaf(s, x, y, 0.85f * r, 0.6f * sinf(t / 800 + i), autumn[i % 4]); break;
    case K_EGGS: egg(s, x, y, 0.9f * r, bright[i % 5], 0xFFFFFF); break;
    default: sparkle(s, x, y, r, i % 2 ? 0xFFE082 : 0xFFF3C4); break;
    }
}
void particles(struct scene *s, int th)
{
    int kind = falling(th);
    if (!kind || th == T_ADVENT || th == T_CHRISTMAS) return;  /* (Advent, Christmas: the one picture is enough; snow still falls in the game) */
    float w = s->w, h = s->h, t = (float)(s->now % 3600000);
    for (int i = 0; i < 6; i++) {                               /* along the sides, clear of the eyes */
        float d = fmodf(spots[i][1] + t * (0.00004f + 0.000006f * i), 1.15f) - 0.07f;
        float y = (kind == K_HEARTS ? 1 - d : d) * h, x = spots[i][0] * w + 0.012f * w * sinf(t / 1400 + i * 1.3f);
        falling_one(s, kind, i, x, y, 0.035f * h * spots[i][2]);
    }
}
/* the theme's own pictures, around the face: hats sit on it (cx, top: the eyes' middle and top edge), the rest stays
 * in the corners, clear of the eyes and the clock */
#define ADVENT_ZOOM 0.42f
void decor(struct scene *s, int th, int week, int left)
{
    float w = s->w, h = s->h, g = 0.93f * h, lx = 0.14f * w, t = (float)(s->now % 600000);
    /* the holiday's picture at the foot on the left, and only there (what flies, fireworks, anywhere): the right is the
     * pouch's, the moon's and the music bar's; the pet's things on the left slide it out of the way (face.c) */
    switch (th) {
    case T_ADVENT:
        zoom(0.02f * w, g, ADVENT_ZOOM);                        /* the day's picture with the wreath at its foot: one small group */
        switch (story(left)) {
        case S_ANGEL: zoom(0.02f * w, 0.62f * h, ADVENT_ZOOM); angel(s, 0.2f * w, 0.5f * h); break;
        case S_ROAD: road(s, 0.22f * w, g); break;
        case S_TOWN: town(s, 0.2f * w, g); break;
        case S_SHEPHERDS: shepherds(s, 0.22f * w, g); break;
        default: big_star(s, 0.2f * w, 0.17f * h, 0.07f * h, g - 0.28f * h); stable(s, 0.2f * w, g, 0); break;
        }
        zoom(0.02f * w, g, ADVENT_ZOOM);
        wreath(s, 0.36f * w, 0.99f * h, week);
        zoom_off();
        break;
    case T_CHRISTMAS:
        zoom(0.02f * w, g, ADVENT_ZOOM);
        big_star(s, 0.2f * w, 0.17f * h, 0.07f * h, g - 0.28f * h);
        stable(s, 0.2f * w, g, 1);
        zoom_off();
        break;
    case T_EPIPHANY: {
        big_star(s, 0.14f * w, 0.42f * h, 0.07f * h, 0);       /* the star over the three crowns */
        for (int i = 0; i < 3; i++) crown(s, (0.05f + 0.06f * i) * w, g - 0.01f * h * fabsf(sinf(t / 400 + i * 0.9f)), (uint32_t[]){ 0xE53935, 0x1E88E5, 0x43A047 }[i]);
        break;
    }
    case T_NEWYEAR: {
        static const float at[2][2] = { { 0.1f, 0.25f }, { 0.89f, 0.6f } };
        fireworks(s, at, 2);
        break;
    }
    case T_VALENTINE: {
        float bx = 0.13f * w + 0.012f * w * sinf(t / 800), by = 0.42f * h + 0.015f * h * sinf(t / 1100);
        d_seg(s, bx, by + 0.07f * h, 0.14f * w, 0.95f * h, 0.004f * h, 0xBDBDBD, 255);
        heart(s, bx, by, 0.08f * h, 0xFF3D6E);
        d_dot(s, bx - 0.035f * h, by - 0.035f * h, 0.012f * h, 0xFFB3C8, 255);
        break;
    }
    case T_PATRICK:
        rainbow(s, 0.12f * w, 0.95f * h);
        for (int i = 0; i < 3; i++) {
            float sx = (0.06f + 0.04f * i) * w, sw = 0.012f * w * sinf(t / 900 + i);
            d_seg(s, sx, g, sx + sw, g - (0.1f + 0.03f * (i % 2)) * h, 0.007f * h, 0x1F8F3A, 255);
            shamrock(s, sx + sw, g - (0.13f + 0.03f * (i % 2)) * h, 0.035f * h);
        }
        break;
    case T_PALM: {
        float sw = 0.1f * sinf(t / 900);
        palm(s, 0.03f * w, 0.98f * h, -1.15f + sw, 0.42f * h);
        break;
    }
    case T_EASTER:
        tomb(s, 0.135f * w, g);
        for (int i = 0; i < 7; i++) {                       /* a tuft of grass under the lilies */
            float gx = (0.015f + 0.016f * i) * w;
            d_tri(s, gx - 0.012f * w, g + 0.02f * h, gx + 0.012f * w, g + 0.02f * h, gx + 0.004f * w * (i % 3 - 1), g - (0.035f + 0.015f * (i % 2)) * h, i % 2 ? 0x388E3C : 0x2E7D32, 255);
        }
        lily(s, 0.035f * w, g, 0.15f * h, 0); lily(s, 0.075f * w, g, 0.19f * h, 1.7f);   /* (in front of the tomb: clear of the music bar) */
        break;
    case T_PENTECOST: dove(s, 0.14f * w, 0.62f * h); break;
    case T_JULY4: {
        static const float at[2][2] = { { 0.78f, 0.24f }, { 0.84f, 0.55f } };   /* (clear of the evening's moon) */
        fireworks(s, at, 2);
        flag(s, 0.04f * w, 0.55f * h);
        break;
    }
    case T_HALLOWEEN:
        pumpkin(s, 0.12f * w, g, 0.065f * h);
        break;
    case T_THANKS: turkey(s, lx, g); break;
    default: break;
    }
}
/* hats and cheeks: on the face, going where the eyes go */
void wear(struct scene *s, int th, float cx, float cy, float sep, float top)
{
    float w = s->w, h = s->h;
    if (th == T_THANKS) {                                   /* a pilgrim's hat */
        float by = top - 0.02f * h;
        d_quad(s, cx - 0.06f * w, by, cx + 0.06f * w, by, cx + 0.048f * w, by - 0.13f * h, cx - 0.048f * w, by - 0.13f * h, 0x2B2B2B, 255);
        d_rect(s, cx - 0.058f * w, by - 0.05f * h, cx + 0.058f * w, by - 0.022f * h, 0, 0x6D4C41, 255);
        d_rect(s, cx - 0.016f * w, by - 0.056f * h, cx + 0.016f * w, by - 0.016f * h, 0.004f * h, 0xFFC107, 255);
        d_rect(s, cx - 0.009f * w, by - 0.046f * h, cx + 0.009f * w, by - 0.026f * h, 0, 0x2B2B2B, 255);
        d_rect(s, cx - 0.11f * w, by - 0.012f * h, cx + 0.11f * w, by + 0.02f * h, 0.016f * h, 0x2B2B2B, 255);
    } else if (th == T_NEWYEAR) {                           /* a party hat, tipped on the right eye */
        float x = cx + sep + 0.01f * w, y = top - 0.005f * h, c = cosf(-0.3f), sn = sinf(-0.3f), bw = 0.05f * w, ht = 0.17f * h;
        d_tri(s, RX(-bw, 0), RY(-bw, 0), RX(bw, 0), RY(bw, 0), RX(0, -ht), RY(0, -ht), 0x3EC1D3, 255);
        for (int i = 1; i < 4; i++) {
            float f = i / 4.0f, hw = bw * (1 - f), yy = -ht * f;
            d_seg(s, RX(-hw, yy + 0.015f * h), RY(-hw, yy + 0.015f * h), RX(hw, yy - 0.005f * h), RY(hw, yy - 0.005f * h), 0.016f * h, 0xFFD23F, 255);
        }
        d_dot(s, RX(0, -ht), RY(0, -ht), 0.02f * w, 0xFF5C8A, 255);
    }
    (void)cy;
}

/* the treats to feed it: a new one after each is eaten, from what the day has */
enum { TK_CHIP, TK_SPRINKLE, TK_DONUT, TK_CUPCAKE, TK_APPLE, TK_CONE, TK_LOLLIPOP, TK_CANDYCANE, TK_GINGER, TK_STAR,
       TK_COCOA, TK_PIE, TK_APPLEPIE, TK_CANDY, TK_CARAMEL, TK_CANDYCORN, TK_HEART, TK_CHOCEGG, TK_CARROT, TK_POPSICLE,
       TK_MELON, TK_SHAMROCK, TK_STRAWBERRY, TK_BANANA, TK_CHERRY, TK_GRAPES, TK_PIZZA, TK_MACARON, TK_CHEESE,
       TK_PANCAKES };   /* (at most NTREAT) */
int treat_set(int th, const unsigned char **l)
{
    static const unsigned char plain[] = { TK_CHIP, TK_SPRINKLE, TK_DONUT, TK_CUPCAKE, TK_APPLE, TK_CONE, TK_LOLLIPOP, TK_STRAWBERRY,
                                          TK_BANANA, TK_CHERRY, TK_GRAPES, TK_PIZZA, TK_MACARON, TK_CHEESE, TK_PANCAKES };
    static const unsigned char xmas[] = { TK_CANDYCANE, TK_GINGER, TK_STAR, TK_COCOA, TK_SPRINKLE };
    static const unsigned char party[] = { TK_CUPCAKE, TK_SPRINKLE, TK_DONUT, TK_COCOA, TK_PIZZA, TK_MACARON };
    static const unsigned char thanks[] = { TK_PIE, TK_APPLEPIE, TK_APPLE };
    static const unsigned char fall[] = { TK_CANDY, TK_CARAMEL, TK_CANDYCORN };
    static const unsigned char love[] = { TK_HEART, TK_CUPCAKE, TK_LOLLIPOP, TK_STRAWBERRY, TK_MACARON, TK_CHERRY };
    static const unsigned char spring[] = { TK_CHOCEGG, TK_CARROT, TK_CUPCAKE, TK_PANCAKES };
    static const unsigned char summer[] = { TK_POPSICLE, TK_MELON, TK_CONE, TK_STRAWBERRY, TK_CHERRY, TK_GRAPES };
    static const unsigned char green[] = { TK_SHAMROCK, TK_APPLE, TK_CUPCAKE };
#define SET(a) (*l = a, (int)sizeof a)
    switch (th) {
    case T_ADVENT: case T_CHRISTMAS: case T_EPIPHANY: return SET(xmas);
    case T_NEWYEAR: return SET(party);
    case T_THANKS: return SET(thanks);
    case T_HALLOWEEN: return SET(fall);
    case T_VALENTINE: return SET(love);
    case T_EASTER: return SET(spring);
    case T_JULY4: return SET(summer);
    case T_PATRICK: return SET(green);
    default: return SET(plain);
    }
#undef SET
}
/* a filled slice of an ellipse, as triangles from its centre (each a little wider, so no seams show) */
void fan(struct scene *s, float x, float y, float rx, float ry, float a0, float a1, int n, uint32_t rgb)
{
    for (int i = 0; i < n; i++) {
        float a = a0 + (a1 - a0) * i / n, b = a0 + (a1 - a0) * (i + 1) / n + (i + 1 < n ? 0.04f : 0);
        d_tri(s, x, y, x + rx * cosf(a), y + ry * sinf(a), x + rx * cosf(b), y + ry * sinf(b), rgb, 255);
    }
}
static void sprinkles(struct scene *s, float x, float y, float r)
{
    static const float at[7][3] = { { -0.4f, -0.3f, 0.5f }, { 0.1f, -0.5f, 2.0f }, { 0.45f, -0.1f, 1.0f }, { -0.15f, 0.1f, 2.6f },
                                    { 0.3f, 0.4f, 0.2f }, { -0.45f, 0.35f, 1.6f }, { 0.05f, 0.5f, 2.9f } };
    for (int i = 0; i < 7; i++) {
        float px = x + at[i][0] * r, py = y + at[i][1] * r, a = at[i][2];
        d_seg(s, px - 0.12f * r * cosf(a), py - 0.12f * r * sinf(a), px + 0.12f * r * cosf(a), py + 0.12f * r * sinf(a), 0.09f * r, bright[i % 5], 255);
    }
}
void treat(struct scene *s, int k, float x, float y)
{
    float r = 0.05f * s->h;
    switch (k) {
    case TK_CHIP: {
        static const float ch[6][2] = { { -0.45f, -0.2f }, { 0.1f, -0.5f }, { 0.5f, 0.0f }, { -0.1f, 0.15f }, { 0.25f, 0.5f }, { -0.45f, 0.45f } };
        d_dot(s, x, y, r, 0xD9A066, 255);
        d_dot(s, x - 0.2f * r, y - 0.25f * r, 0.5f * r, 0xE2B077, 255);
        for (int i = 0; i < 6; i++) d_dot(s, x + ch[i][0] * r, y + ch[i][1] * r, 0.13f * r, 0x4E342E, 255);
        break;
    }
    case TK_SPRINKLE:
        d_dot(s, x, y, r, 0xE8C48A, 255);
        d_dot(s, x, y, 0.82f * r, 0xFF9EC4, 255);
        sprinkles(s, x, y, 0.8f * r);
        break;
    case TK_DONUT:
        d_dot(s, x, y, r, 0xD9A066, 255);
        d_dot(s, x, y, 0.84f * r, 0xFF8FB1, 255);
        sprinkles(s, x, y, 0.75f * r);
        d_dot(s, x, y, 0.3f * r, BG, 255);
        break;
    case TK_CUPCAKE:
        d_quad(s, x - 0.7f * r, y, x + 0.7f * r, y, x + 0.5f * r, y + 0.95f * r, x - 0.5f * r, y + 0.95f * r, 0x4FC3F7, 255);
        for (int i = -1; i <= 1; i++) d_seg(s, x + i * 0.3f * r, y + 0.05f * r, x + i * 0.22f * r, y + 0.9f * r, 0.07f * r, 0x0288D1, 255);
        d_dot(s, x - 0.38f * r, y - 0.12f * r, 0.4f * r, 0xFFF1F5, 255);
        d_dot(s, x + 0.38f * r, y - 0.12f * r, 0.4f * r, 0xFFF1F5, 255);
        d_dot(s, x, y - 0.25f * r, 0.42f * r, 0xFFF1F5, 255);
        d_dot(s, x, y - 0.58f * r, 0.32f * r, 0xFFF1F5, 255);
        d_dot(s, x, y - 0.95f * r, 0.17f * r, 0xE53935, 255);
        break;
    case TK_APPLE:
        d_seg(s, x, y - 0.5f * r, x + 0.12f * r, y - 1.0f * r, 0.12f * r, 0x6D4C41, 255);
        d_quad(s, x + 0.08f * r, y - 0.75f * r, x + 0.4f * r, y - 1.05f * r, x + 0.7f * r, y - 0.95f * r, x + 0.35f * r, y - 0.68f * r, 0x43A047, 255);
        d_dot(s, x - 0.3f * r, y - 0.05f * r, 0.6f * r, 0xE53935, 255);
        d_dot(s, x + 0.3f * r, y - 0.05f * r, 0.6f * r, 0xE53935, 255);
        d_dot(s, x, y + 0.2f * r, 0.62f * r, 0xE53935, 255);
        d_dot(s, x - 0.38f * r, y - 0.25f * r, 0.15f * r, 0xFF8A80, 255);
        break;
    case TK_CONE:
        d_tri(s, x - 0.5f * r, y - 0.1f * r, x + 0.5f * r, y - 0.1f * r, x, y + 1.3f * r, 0xE0A85E, 255);
        d_seg(s, x - 0.3f * r, y + 0.05f * r, x + 0.15f * r, y + 0.85f * r, 0.06f * r, 0xB8803F, 255);
        d_seg(s, x + 0.3f * r, y + 0.05f * r, x - 0.15f * r, y + 0.85f * r, 0.06f * r, 0xB8803F, 255);
        d_dot(s, x, y - 0.4f * r, 0.6f * r, 0xFFB3C8, 255);
        d_dot(s, x - 0.18f * r, y - 0.6f * r, 0.16f * r, 0xFFE0EA, 255);
        d_dot(s, x + 0.05f * r, y - 1.05f * r, 0.15f * r, 0xE53935, 255);
        break;
    case TK_LOLLIPOP:
        d_seg(s, x, y + 0.3f * r, x, y + 1.5f * r, 0.12f * r, 0xF5F5F5, 255);
        d_dot(s, x, y, 0.75f * r, 0xFF5C8A, 255);
        d_arc(s, x, y, 0.48f * r, 0.13f * r, 0.3f, 5.2f, 0xFFFFFF, 255);
        d_arc(s, x, y, 0.22f * r, 0.12f * r, 2.0f, 6.0f, 0xFFFFFF, 255);
        break;
    case TK_CANDYCANE:
        d_seg(s, x + 0.2f * r, y - 0.6f * r, x + 0.2f * r, y + 1.1f * r, 0.42f * r, 0xFAFAFA, 255);
        for (int i = 0; i < 3; i++) d_seg(s, x, y - 0.1f * r + 0.45f * i * r, x + 0.4f * r, y - 0.35f * r + 0.45f * i * r, 0.15f * r, 0xE53935, 255);
        d_arc(s, x - 0.25f * r, y - 0.6f * r, 0.45f * r, 0.42f * r, 3.1416f, 6.2832f, 0xE53935, 255);
        break;
    case TK_GINGER:
        d_seg(s, x - 0.3f * r, y - 0.15f * r, x - 0.85f * r, y + 0.1f * r, 0.32f * r, 0xB5651D, 255);
        d_seg(s, x + 0.3f * r, y - 0.15f * r, x + 0.85f * r, y + 0.1f * r, 0.32f * r, 0xB5651D, 255);
        d_seg(s, x - 0.18f * r, y + 0.35f * r, x - 0.42f * r, y + 1.05f * r, 0.34f * r, 0xB5651D, 255);
        d_seg(s, x + 0.18f * r, y + 0.35f * r, x + 0.42f * r, y + 1.05f * r, 0.34f * r, 0xB5651D, 255);
        d_rect(s, x - 0.38f * r, y - 0.32f * r, x + 0.38f * r, y + 0.55f * r, 0.3f * r, 0xB5651D, 255);
        d_dot(s, x, y - 0.62f * r, 0.4f * r, 0xB5651D, 255);
        d_dot(s, x - 0.14f * r, y - 0.68f * r, 0.06f * r, 0xFFFFFF, 255);
        d_dot(s, x + 0.14f * r, y - 0.68f * r, 0.06f * r, 0xFFFFFF, 255);
        d_arc(s, x, y - 0.6f * r, 0.18f * r, 0.06f * r, 0.5f, 2.6f, 0xFFFFFF, 255);
        d_dot(s, x, y - 0.05f * r, 0.08f * r, 0xE53935, 255);
        d_dot(s, x, y + 0.25f * r, 0.08f * r, 0x43A047, 255);
        break;
    case TK_STAR:
        d_quad(s, x, y - 1.1f * r, x + 0.42f * r, y, x, y + 1.1f * r, x - 0.42f * r, y, 0xE8B04B, 255);
        d_quad(s, x - 1.1f * r, y, x, y - 0.42f * r, x + 1.1f * r, y, x, y + 0.42f * r, 0xE8B04B, 255);
        d_quad(s, x, y - 0.75f * r, x + 0.28f * r, y, x, y + 0.75f * r, x - 0.28f * r, y, 0xFFF3C4, 255);
        d_quad(s, x - 0.75f * r, y, x, y - 0.28f * r, x + 0.75f * r, y, x, y + 0.28f * r, 0xFFF3C4, 255);
        d_dot(s, x, y, 0.12f * r, 0xE53935, 255);
        break;
    case TK_COCOA: {
        float st = (float)(s->now % 600000);
        for (int i = 0; i < 2; i++) {                   /* steam */
            float f = fmodf(st / 1500 + i * 0.5f, 1), sx = x - 0.2f * r + 0.35f * i * r + 0.1f * r * sinf(st / 300 + i);
            d_dot(s, sx, y - 0.65f * r - 0.6f * r * f, 0.1f * r * (1 - f) + 0.02f * r, 0xBDBDBD, 255);
        }
        d_arc(s, x + 0.55f * r, y + 0.1f * r, 0.26f * r, 0.13f * r, -1.6f, 1.6f, 0xE53935, 255);
        d_rect(s, x - 0.6f * r, y - 0.5f * r, x + 0.55f * r, y + 0.75f * r, 0.15f * r, 0xE53935, 255);
        d_rect(s, x - 0.52f * r, y - 0.5f * r, x + 0.47f * r, y - 0.3f * r, 0.08f * r, 0x6D4C41, 255);
        d_rect(s, x - 0.35f * r, y - 0.62f * r, x - 0.1f * r, y - 0.38f * r, 0.05f * r, 0xFFFFFF, 255);
        d_rect(s, x + 0.0f * r, y - 0.58f * r, x + 0.25f * r, y - 0.36f * r, 0.05f * r, 0xFFFFFF, 255);
        d_rect(s, x - 0.6f * r, y + 0.1f * r, x + 0.55f * r, y + 0.25f * r, 0, 0xFFFFFF, 255);
        break;
    }
    case TK_PIE:
        d_tri(s, x - 1.1f * r, y + 0.6f * r, x + 1.1f * r, y + 0.6f * r, x + 0.7f * r, y - 0.8f * r, 0xE07B39, 255);
        d_seg(s, x + 1.1f * r, y + 0.6f * r, x + 0.7f * r, y - 0.8f * r, 0.3f * r, 0xD7A86E, 255);
        d_dot(s, x + 0.35f * r, y, 0.28f * r, 0xFFFDE7, 255);
        break;
    case TK_APPLEPIE:
        d_tri(s, x - 1.1f * r, y + 0.6f * r, x + 1.1f * r, y + 0.6f * r, x + 0.7f * r, y - 0.8f * r, 0xE0B062, 255);
        d_seg(s, x - 0.6f * r, y + 0.55f * r, x + 0.75f * r, y - 0.4f * r, 0.12f * r, 0xB97A2E, 255);
        d_seg(s, x - 0.05f * r, y + 0.55f * r, x + 0.9f * r, y - 0.05f * r, 0.12f * r, 0xB97A2E, 255);
        d_seg(s, x + 1.1f * r, y + 0.6f * r, x + 0.7f * r, y - 0.8f * r, 0.3f * r, 0xC48B3F, 255);
        break;
    case TK_CANDY:
        d_tri(s, x - 0.6f * r, y, x - 1.2f * r, y - 0.5f * r, x - 1.2f * r, y + 0.5f * r, 0xFF8F00, 255);
        d_tri(s, x + 0.6f * r, y, x + 1.2f * r, y - 0.5f * r, x + 1.2f * r, y + 0.5f * r, 0xFF8F00, 255);
        d_dot(s, x, y, 0.65f * r, 0x7B1FA2, 255);
        d_dot(s, x - 0.2f * r, y - 0.2f * r, 0.14f * r, 0xCE93D8, 255);
        break;
    case TK_CARAMEL:
        d_seg(s, x, y - 0.4f * r, x + 0.06f * r, y - 1.4f * r, 0.14f * r, 0xD7B98E, 255);
        d_dot(s, x, y + 0.1f * r, 0.72f * r, 0xE53935, 255);
        d_rect(s, x - 0.72f * r, y - 0.62f * r, x + 0.72f * r, y + 0.05f * r, 0.35f * r, 0xC68642, 255);
        d_dot(s, x - 0.35f * r, y + 0.1f * r, 0.13f * r, 0xC68642, 255);
        d_dot(s, x + 0.25f * r, y + 0.16f * r, 0.12f * r, 0xC68642, 255);
        break;
    case TK_CANDYCORN:
        d_tri(s, x - 0.6f * r, y + 0.7f * r, x + 0.6f * r, y + 0.7f * r, x, y - 0.9f * r, 0xFF9800, 255);
        d_quad(s, x - 0.6f * r, y + 0.7f * r, x + 0.6f * r, y + 0.7f * r, x + 0.43f * r, y + 0.25f * r, x - 0.43f * r, y + 0.25f * r, 0xFFD54F, 255);
        d_tri(s, x - 0.2f * r, y - 0.37f * r, x + 0.2f * r, y - 0.37f * r, x, y - 0.9f * r, 0xFFFFFF, 255);
        break;
    case TK_HEART: heart(s, x, y, 1.05f * r, 0xE8C48A); heart(s, x, y - 0.03f * r, 0.8f * r, 0xFF6F91); break;
    case TK_CHOCEGG:
        egg(s, x, y, 0.95f * r, 0x6D4C41, 0xFFD54F);
        d_dot(s, x - 0.25f * r, y - 0.45f * r, 0.12f * r, 0x8D6E63, 255);
        break;
    case TK_CARROT:
        for (int i = -1; i <= 1; i++) d_seg(s, x + 0.03f * r, y - 0.55f * r, x + 0.35f * i * r, y - 1.15f * r, 0.12f * r, 0x43A047, 255);
        d_tri(s, x - 0.38f * r, y - 0.6f * r, x + 0.38f * r, y - 0.6f * r, x + 0.05f * r, y + 1.2f * r, 0xFB8C00, 255);
        d_seg(s, x - 0.2f * r, y - 0.2f * r, x + 0.05f * r, y - 0.25f * r, 0.06f * r, 0xE65100, 255);
        d_seg(s, x - 0.05f * r, y + 0.3f * r, x + 0.15f * r, y + 0.25f * r, 0.06f * r, 0xE65100, 255);
        break;
    case TK_POPSICLE:
        d_rect(s, x - 0.12f * r, y + 0.5f * r, x + 0.12f * r, y + 1.3f * r, 0.08f * r, 0xD7B98E, 255);
        d_rect(s, x - 0.5f * r, y - 1.0f * r, x + 0.5f * r, y - 0.35f * r, 0.4f * r, 0xE53935, 255);
        d_rect(s, x - 0.5f * r, y - 0.4f * r, x + 0.5f * r, y + 0.1f * r, 0, 0xF5F5F5, 255);
        d_rect(s, x - 0.5f * r, y + 0.05f * r, x + 0.5f * r, y + 0.6f * r, 0.1f * r, 0x1E63D6, 255);
        break;
    case TK_MELON:
        fan(s, x, y - 0.35f * r, 1.1f * r, 1.1f * r, 0, 3.1416f, 6, 0x43A047);
        fan(s, x, y - 0.35f * r, 0.95f * r, 0.95f * r, 0, 3.1416f, 6, 0xF1F8E9);
        fan(s, x, y - 0.35f * r, 0.85f * r, 0.85f * r, 0, 3.1416f, 6, 0xEF5350);
        for (int i = 0; i < 5; i++) d_dot(s, x + (-0.5f + 0.25f * i) * r, y + (i % 2 ? 0.05f : 0.22f) * r, 0.07f * r, 0x212121, 255);
        break;
    case TK_SHAMROCK:
        d_dot(s, x, y, r, 0xE8C48A, 255);
        shamrock(s, x, y - 0.12f * r, 0.42f * r);
        break;
    case TK_STRAWBERRY:
        d_tri(s, x - 0.8f * r, y - 0.35f * r, x + 0.8f * r, y - 0.35f * r, x, y + 1.0f * r, 0xE53935, 255);
        d_dot(s, x - 0.42f * r, y - 0.3f * r, 0.4f * r, 0xE53935, 255);
        d_dot(s, x + 0.42f * r, y - 0.3f * r, 0.4f * r, 0xE53935, 255);
        for (int i = 0; i < 6; i++) d_dot(s, x + (-0.4f + 0.4f * (i % 3) + (i / 3 ? 0.2f : 0)) * r, y + (-0.15f + 0.4f * (i / 3)) * r, 0.06f * r, 0xFFF59D, 255);
        for (int i = -1; i <= 1; i++) d_tri(s, x, y - 0.6f * r, x + 0.55f * i * r - 0.15f * r, y - 0.9f * r + (i ? 0.15f : 0) * r, x + 0.55f * i * r + 0.15f * r, y - 0.9f * r + (i ? 0.15f : 0) * r, 0x43A047, 255);
        break;
    case TK_BANANA:
        d_arc(s, x, y - 0.9f * r, 1.2f * r, 0.42f * r, 0.5f, 2.65f, 0xFDD835, 255);
        d_arc(s, x, y - 0.9f * r, 1.03f * r, 0.08f * r, 0.7f, 2.45f, 0xFFF59D, 255);
        d_dot(s, x + 1.06f * r, y - 0.35f * r, 0.12f * r, 0x6D4C41, 255);
        d_dot(s, x - 1.06f * r, y - 0.35f * r, 0.1f * r, 0x6D4C41, 255);
        break;
    case TK_CHERRY:
        d_seg(s, x - 0.45f * r, y + 0.1f * r, x + 0.1f * r, y - 1.0f * r, 0.08f * r, 0x558B2F, 255);
        d_seg(s, x + 0.5f * r, y + 0.2f * r, x + 0.1f * r, y - 1.0f * r, 0.08f * r, 0x558B2F, 255);
        d_quad(s, x + 0.1f * r, y - 1.0f * r, x + 0.5f * r, y - 1.25f * r, x + 0.8f * r, y - 1.05f * r, x + 0.4f * r, y - 0.9f * r, 0x43A047, 255);
        d_dot(s, x - 0.45f * r, y + 0.45f * r, 0.45f * r, 0xC62828, 255);
        d_dot(s, x + 0.5f * r, y + 0.55f * r, 0.45f * r, 0xC62828, 255);
        d_dot(s, x - 0.6f * r, y + 0.3f * r, 0.12f * r, 0xFF8A80, 255);
        d_dot(s, x + 0.35f * r, y + 0.4f * r, 0.12f * r, 0xFF8A80, 255);
        break;
    case TK_GRAPES: {
        static const float g[7][2] = { { -0.5f, -0.4f }, { 0.0f, -0.45f }, { 0.5f, -0.4f }, { -0.25f, 0.05f }, { 0.25f, 0.05f }, { 0.0f, 0.5f }, { -0.5f, 0.45f } };
        d_seg(s, x, y - 0.75f * r, x + 0.15f * r, y - 1.2f * r, 0.1f * r, 0x6D4C41, 255);
        d_quad(s, x + 0.05f * r, y - 0.9f * r, x + 0.5f * r, y - 1.2f * r, x + 0.85f * r, y - 0.95f * r, x + 0.4f * r, y - 0.75f * r, 0x43A047, 255);
        for (int i = 0; i < 6; i++) d_dot(s, x + g[i][0] * r, y + g[i][1] * r, 0.32f * r, 0x7E57C2, 255);
        for (int i = 0; i < 3; i++) d_dot(s, x + g[i][0] * r - 0.1f * r, y + g[i][1] * r - 0.1f * r, 0.08f * r, 0xD1C4E9, 255);
        break;
    }
    case TK_PIZZA:
        d_tri(s, x - 0.85f * r, y - 0.75f * r, x + 0.85f * r, y - 0.75f * r, x, y + 1.0f * r, 0xFFCA28, 255);
        d_rect(s, x - 0.95f * r, y - 0.98f * r, x + 0.95f * r, y - 0.62f * r, 0.18f * r, 0xD7A35E, 255);
        d_dot(s, x - 0.3f * r, y - 0.3f * r, 0.17f * r, 0xD84315, 255);
        d_dot(s, x + 0.3f * r, y - 0.25f * r, 0.17f * r, 0xD84315, 255);
        d_dot(s, x, y + 0.3f * r, 0.15f * r, 0xD84315, 255);
        break;
    case TK_MACARON:
        d_rect(s, x - 0.85f * r, y - 0.7f * r, x + 0.85f * r, y - 0.1f * r, 0.3f * r, 0xF8BBD0, 255);
        d_rect(s, x - 0.8f * r, y - 0.15f * r, x + 0.8f * r, y + 0.15f * r, 0.12f * r, 0xFFF8E1, 255);
        d_rect(s, x - 0.85f * r, y + 0.1f * r, x + 0.85f * r, y + 0.7f * r, 0.3f * r, 0xF8BBD0, 255);
        d_rect(s, x - 0.5f * r, y - 0.6f * r, x - 0.1f * r, y - 0.48f * r, 0.06f * r, 0xFFFFFF, 200);
        break;
    case TK_CHEESE:
        d_tri(s, x - 0.95f * r, y + 0.6f * r, x + 0.95f * r, y + 0.6f * r, x + 0.95f * r, y - 0.75f * r, 0xFFD54F, 255);
        d_rect(s, x - 0.95f * r, y + 0.45f * r, x + 0.95f * r, y + 0.7f * r, 0.05f * r, 0xFBC02D, 255);
        d_dot(s, x + 0.5f * r, y + 0.05f * r, 0.18f * r, 0xF9A825, 255);
        d_dot(s, x + 0.0f * r, y + 0.3f * r, 0.12f * r, 0xF9A825, 255);
        d_dot(s, x + 0.72f * r, y - 0.35f * r, 0.1f * r, 0xF9A825, 255);
        break;
    case TK_PANCAKES:
        for (int i = 0; i < 3; i++) d_rect(s, x - 0.95f * r, y + (0.45f - 0.38f * i) * r, x + 0.95f * r, y + (0.8f - 0.38f * i) * r, 0.17f * r, i % 2 ? 0xE0A85E : 0xD9964A, 255);
        d_rect(s, x - 0.3f * r, y - 0.55f * r, x + 0.3f * r, y - 0.3f * r, 0.06f * r, 0xFFF59D, 255);
        d_rect(s, x - 0.75f * r, y - 0.42f * r, x + 0.6f * r, y - 0.28f * r, 0.07f * r, 0xA0522D, 255);
        d_rect(s, x + 0.45f * r, y - 0.3f * r, x + 0.6f * r, y + 0.25f * r, 0.07f * r, 0xA0522D, 255);
        break;
    default: break;
    }
}
int game_kind(int th)
{
    int k = falling(th);
    return th == T_EASTER ? K_EGGS : k == K_CONFETTI || k == K_NOTHING ? K_STARS : k;
}

/* an open, laughing mouth: dark inside, the eyes' colour round it, a tongue if wanted; y its top edge */
