/* See face_int.h: the shapes the face draws everything with.  Each takes the next id of the range ids() set, so a
 * picture draws as much as it likes; zoom() shrinks what comes next about a point. */
#include "face_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- drawing: each shape takes the next id of the range ids() set, so a theme draws as much as it likes ---- */
static int idc, idend;
void ids(int from, int to) { idc = from; idend = to; }
static int nid(void) { return idc < idend ? ID_FACE + idc++ : 0; }
/* a zoom about a point for whatever is drawn next (zoom(): set; zoom_off(): back to 1), so a picture drawn in screen
 * fractions can be drawn smaller without touching its numbers */
static float zk = 1, zx, zy;
void zoom(float x, float y, float k) { zx = x; zy = y; zk = k; }
void zoom_off(void) { zk = 1; }
#define ZX(v) (zx + ((v) - zx) * zk)
#define ZY(v) (zy + ((v) - zy) * zk)
/* stepping aside, after the zoom: while the pet's things are out on a side, that side's picture slides off that edge, and back in when they are gone.  A dry run first measures each side's picture (aside_measure),
 * so it goes all the way out whatever its size */
static int as_on, as_meas; static float as_mid, as_t[2], as_k[2], as_dx[2], as_dy[2];
static float bb[2][4];                                          /* each side's bounds: x0 y0 x1 y1 */
void aside_measure(float w)
{
    as_meas = 1; as_mid = w / 2;
    for (int i = 0; i < 2; i++) { bb[i][0] = bb[i][1] = 1e9f; bb[i][2] = bb[i][3] = -1e9f; }
}
static void as_grow(float x0, float y0, float x1, float y1)
{
    int sd = (x0 + x1) / 2 >= as_mid;
    bb[sd][0] = fminf(bb[sd][0], x0); bb[sd][1] = fminf(bb[sd][1], y0); bb[sd][2] = fmaxf(bb[sd][2], x1); bb[sd][3] = fmaxf(bb[sd][3], y1);
}
void aside(float w, float h, float left, float right)
{
    as_meas = 0; as_mid = w / 2; as_t[0] = left; as_t[1] = right; (void)h;
    for (int sd = 0; sd < 2; sd++) {                            /* off its own edge, whole: back in as it was once there is room */
        if (as_t[sd] == 1) continue;   /* fully hidden: skip its shapes, keeping their ids */
        float bw = bb[sd][2] - bb[sd][0];
        if (bw <= 0) { as_t[sd] = 0; continue; }
        as_k[sd] = 1; as_dy[sd] = 0;
        as_dx[sd] = sd ? w - bb[sd][0] + 0.02f * w : -(bb[sd][2] + 0.02f * w);
    }
    as_on = as_t[0] > 0.001f || as_t[1] > 0.001f;
}
void aside_off(void) { as_on = 0; as_meas = 0; }
static int as_side(float x) { return x >= as_mid; }
#define AX(v, sd) ((v) + ((as_dx[sd] + (v) * as_k[sd]) - (v)) * as_t[sd])
#define AY(v, sd) ((v) + ((as_dy[sd] + (v) * as_k[sd]) - (v)) * as_t[sd])
#define AK(sd) (1 + (as_k[sd] - 1) * as_t[sd])
void d_rect(struct scene *s, float x0, float y0, float x1, float y1, float r, uint32_t rgb, int a)
{
    if (x0 > x1) { float t = x0; x0 = x1; x1 = t; }         /* (drawn mirrored: a turned princess's back) */
    if (y0 > y1) { float t = y0; y0 = y1; y1 = t; }
    if (zk != 1) { x0 = ZX(x0); y0 = ZY(y0); x1 = ZX(x1); y1 = ZY(y1); r *= zk; }
    if (as_meas) { as_grow(x0, y0, x1, y1); return; }
    if (as_on) {
        int sd = as_side((x0 + x1) / 2);
        if (as_t[sd] == 1) { nid(); return; }
        x0 = AX(x0, sd); x1 = AX(x1, sd); y0 = AY(y0, sd); y1 = AY(y1, sd); r *= AK(sd);
    }
    int id = nid();
    if (id) rrect(s, id, x0, y0, x1, y1, fminf(r, fminf(x1 - x0, y1 - y0) / 2), rgb, a);
}
void d_dot(struct scene *s, float x, float y, float r, uint32_t rgb, int a) { d_rect(s, x - r, y - r, x + r, y + r, r, rgb, a); }
static void d_poly(struct scene *s, const float *xy, int n, uint32_t rgb, int a)
{
    float z[8];
    if (zk != 1 && n <= 4) { for (int i = 0; i < n; i++) { z[2 * i] = ZX(xy[2 * i]); z[2 * i + 1] = ZY(xy[2 * i + 1]); } xy = z; }
    if (as_meas && n <= 4) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (int i = 0; i < n; i++) { x0 = fminf(x0, xy[2 * i]); x1 = fmaxf(x1, xy[2 * i]); y0 = fminf(y0, xy[2 * i + 1]); y1 = fmaxf(y1, xy[2 * i + 1]); }
        as_grow(x0, y0, x1, y1);
        return;
    }
    if (as_on && n <= 4) {
        float mx = 0; for (int i = 0; i < n; i++) mx += xy[2 * i];
        int sd = as_side(mx / n);
        if (as_t[sd] == 1) { nid(); return; }
        if (xy != z) { for (int i = 0; i < 2 * n; i++) z[i] = xy[i]; xy = z; }
        for (int i = 0; i < n; i++) { z[2 * i] = AX(z[2 * i], sd); z[2 * i + 1] = AY(z[2 * i + 1], sd); }
    }
    int id = nid();
    if (id) poly(s, id, xy, n, rgb, a);
}
void d_tri(struct scene *s, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t rgb, int a)
{
    float xy[6] = { x0, y0, x1, y1, x2, y2 };
    d_poly(s, xy, 3, rgb, a);
}
void d_quad(struct scene *s, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t rgb, int a)
{
    float xy[8] = { x0, y0, x1, y1, x2, y2, x3, y3 };
    d_poly(s, xy, 4, rgb, a);
}
void d_seg(struct scene *s, float x0, float y0, float x1, float y1, float wd, uint32_t rgb, int a)
{
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f) { if (!as_meas) nid(); return; }
    float nx = -dy / len * wd / 2, ny = dx / len * wd / 2;
    d_quad(s, x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, rgb, a);
}
void d_arc(struct scene *s, float x, float y, float r, float t, float a0, float a1, uint32_t rgb, int a)
{
    if (zk != 1) { x = ZX(x); y = ZY(y); r *= zk; t *= zk; }
    if (as_meas) { as_grow(x - r, y - r, x + r, y + r); return; }
    if (as_on) {
        int sd = as_side(x);
        if (as_t[sd] == 1) { nid(); return; }
        x = AX(x, sd); y = AY(y, sd); r *= AK(sd); t *= AK(sd);
    }
    int id = nid();
    if (id) arc(s, id, x, y, r, t, a0, a1, rgb, a);
}

void heart(struct scene *s, float x, float y, float r, uint32_t rgb)   /* two round lobes on a point */
{
    y -= 0.1f * r;
    d_dot(s, x - 0.48f * r, y - 0.25f * r, 0.52f * r, rgb, 255);
    d_dot(s, x + 0.48f * r, y - 0.25f * r, 0.52f * r, rgb, 255);
    d_quad(s, x - 0.851f * r, y + 0.115f * r, x, y - 0.1f * r, x + 0.851f * r, y + 0.115f * r, x, y + 0.98f * r, rgb, 255);
}
void sparkle(struct scene *s, float x, float y, float r, uint32_t rgb)  /* a four-pointed star */
{
    d_quad(s, x, y - r, x + 0.24f * r, y, x, y + r, x - 0.24f * r, y, rgb, 255);
    d_quad(s, x - r, y, x, y - 0.24f * r, x + r, y, x, y + 0.24f * r, rgb, 255);
}
void snowflake(struct scene *s, float x, float y, float r)
{
    for (int i = 0; i < 3; i++) {
        float a = i * 1.0472f + 0.26f;
        d_seg(s, x - r * cosf(a), y - r * sinf(a), x + r * cosf(a), y + r * sinf(a), 0.2f * r, 0xCFE3F5, 255);
    }
}
void shamrock(struct scene *s, float x, float y, float r)
{
    d_seg(s, x, y + 0.2f * r, x + 0.3f * r, y + 1.25f * r, 0.16f * r, 0x1F8F3A, 255);
    d_dot(s, x, y - 0.5f * r, 0.48f * r, 0x2FBF4F, 255);
    d_dot(s, x - 0.48f * r, y + 0.1f * r, 0.48f * r, 0x2FBF4F, 255);
    d_dot(s, x + 0.48f * r, y + 0.1f * r, 0.48f * r, 0x2FBF4F, 255);
}
void leaf(struct scene *s, float x, float y, float r, float ang, uint32_t rgb)
{
    float c = cosf(ang), sn = sinf(ang);
    d_quad(s, RX(0, -r), RY(0, -r), RX(0.6f * r, 0), RY(0.6f * r, 0), RX(0, r), RY(0, r), RX(-0.6f * r, 0), RY(-0.6f * r, 0), rgb, 255);
    d_seg(s, RX(0, -0.7f * r), RY(0, -0.7f * r), RX(0, 1.35f * r), RY(0, 1.35f * r), 0.1f * r, gfx_scale(rgb, 0.6f), 255);
}
void flame(struct scene *s, float x, float y, float r)
{
    d_dot(s, x, y, r, 0xFF9F1C, 255);
    d_tri(s, x - 0.95f * r, y - 0.3f * r, x + 0.95f * r, y - 0.3f * r, x, y - 2.4f * r, 0xFF9F1C, 255);
    d_dot(s, x, y + 0.1f * r, 0.5f * r, 0xFFE082, 255);
}
void egg(struct scene *s, float x, float y, float r, uint32_t rgb, uint32_t band)
{
    d_rect(s, x - 0.75f * r, y - r, x + 0.75f * r, y + r, 0.75f * r, rgb, 255);
    d_rect(s, x - 0.74f * r, y - 0.1f * r, x + 0.74f * r, y + 0.16f * r, 0, band, 255);
}
void burst(struct scene *s, float x, float y, float r, uint32_t rgb, int a)
{
    for (int i = 0; i < 10; i++) {
        float t = i * 0.6283f;
        d_seg(s, x + 0.35f * r * cosf(t), y + 0.35f * r * sinf(t), x + r * cosf(t), y + r * sinf(t), 0.08f * r, rgb, a);
    }
}
void person(struct scene *s, float x, float g, float ht, uint32_t robe, uint32_t cloth, int beard)  /* robe, head, headcloth */
{
    float h = s->h;
    d_tri(s, x, g - ht, x - 0.055f * h, g, x + 0.055f * h, g, robe, 255);
    d_dot(s, x, g - ht - 0.012f * h, 0.03f * h, cloth, 255);
    d_dot(s, x, g - ht - 0.005f * h, 0.023f * h, 0xF0C29A, 255);
    if (beard) d_dot(s, x, g - ht + 0.012f * h, 0.015f * h, 0x6D4C41, 255);
}
