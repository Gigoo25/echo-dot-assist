/* See ui.h: the face.  Two eyes say what the satellite does (the core's patterns, as the light ring shows them), a
 * mouth moves with the reply, the clock below; a ringing timer, a call or setup put words and buttons there instead,
 * and what Music Assistant plays sits there with its own play/pause while nothing else does. */
#include "ui.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define POKE_MS 900

/* the core's patterns (ring.h, main.c led()), as ring_band.c has them: how long each shows, -1 until unset */
enum { P_RESET, P_LISTEN, P_THINK, P_TALK, P_END, P_CALL_OUT, P_CALL_IN, P_CALL, P_CALL_END, P_ERROR, P_MUTE, P_UNMUTE,
       P_DND, P_IDENTIFY, P_LOGIN, P_PAIRING, P_TIMER, P_TIMER_SHORT, P_SETUP, P_PLUGIN, P_COUNT };
static const struct { const char *name; int ms; } pats[P_COUNT] = {
    [P_RESET] = { "factory-reset", -1 }, [P_LISTEN] = { "active-start", -1 }, [P_THINK] = { "active-thinking", -1 },
    [P_TALK] = { "active-talking", -1 }, [P_END] = { "active-end", 600 }, [P_CALL_OUT] = { "call_outbound_ringing", -1 },
    [P_CALL_IN] = { "call_incoming", -1 }, [P_CALL] = { "call_connected", -1 }, [P_CALL_END] = { "call_connected_end", 1480 },
    [P_ERROR] = { "anim_start_error_short", 3300 }, [P_MUTE] = { "mics-off_on", -1 }, [P_UNMUTE] = { "mics-off_end", 1100 },
    [P_DND] = { "do_not_disturb", 1760 }, [P_IDENTIFY] = { "zzz_rainbow", -1 }, [P_LOGIN] = { "authenticated_setup_mode", -1 },
    [P_PAIRING] = { "scone-setup", -1 }, [P_TIMER] = { "ready-timer", -1 }, [P_TIMER_SHORT] = { "ready-timer-short", 2233 },
    [P_SETUP] = { "setup-mode", -1 }, [P_PLUGIN] = { "wait", -1 },
};

/* what the face shows, first wins */
enum { M_IDLE, M_RESET, M_CALL_IN, M_CALL_OUT, M_CALL, M_LISTEN, M_THINK, M_TALK, M_TIMER, M_ERROR, M_MUTE, M_DND,
       M_IDENTIFY, M_LOGIN, M_PLUGIN, M_PAIRING, M_SETUP };

int pat_find(const char *name)
{
    for (int i = 0; i < P_COUNT; i++) if (eq(pats[i].name, name)) return i;
    return -1;
}

static int pat_on(struct scene *s, int p)
{
    if (!s->pat[p].on) return 0;
    if (pats[p].ms >= 0 && s->now >= s->pat[p].at + pats[p].ms) { s->pat[p].on = 0; return 0; }
    return 1;
}

/* a pattern on (ago ms ago: a new UI told what is on) or off; what asks for the satellite's attention now brings the
 * face back from the music, and closes the drawer that was pulled over our own screen */
void face_pattern(struct scene *s, int p, int on, long long ago)
{
    if (on) { s->pat[p].at = s->now - ago; s->pat[p].on = 1; if (p == P_LISTEN) s->level = 0; if (ago < 1000) scene_active(s, "the pattern %s", pats[p].name); }
    else s->pat[p].on = 0;
    if (on && ago < 1000 && (p == P_LISTEN || p == P_CALL_IN || p == P_TIMER)) {
        if (s->view == V_MUSIC) s->view = V_FACE;
        if (drawer_open(s) && !s->dr.from_app) {
            int go = s->dr.go; drawer_close(s, 0); s->dr.go = go;   /* (a Home tapped: still) */
            if (s->edge == 1) s->edge = 0;                      /* a finger pulling it: no pull again with that finger */
        }
    }
}

int face_mode(struct scene *s)
{
    if (pat_on(s, P_RESET)) return M_RESET;
    if (pat_on(s, P_CALL_IN)) return M_CALL_IN;
    if (pat_on(s, P_CALL_OUT)) return M_CALL_OUT;
    if (pat_on(s, P_CALL)) return M_CALL;
    if (pat_on(s, P_LISTEN)) return M_LISTEN;
    if (pat_on(s, P_THINK)) return M_THINK;
    if (pat_on(s, P_TALK)) return M_TALK;
    if (pat_on(s, P_TIMER) || pat_on(s, P_TIMER_SHORT) || s->timers[0]) return M_TIMER;
    if (pat_on(s, P_ERROR)) return M_ERROR;
    if (s->mute || pat_on(s, P_MUTE)) return M_MUTE;
    if (s->dnd) return M_DND;
    if (pat_on(s, P_IDENTIFY)) return M_IDENTIFY;
    if (pat_on(s, P_LOGIN)) return M_LOGIN;
    if (pat_on(s, P_PLUGIN)) return M_PLUGIN;
    if (pat_on(s, P_PAIRING)) return M_PAIRING;
    if (pat_on(s, P_SETUP) || s->oobe) return M_SETUP;
    return M_IDLE;
}

/* the modes where the face says the Echo waits; the rest have something to say or buttons (Stop, Answer) */
static int waits(int m) { return m == M_IDLE || m == M_MUTE || m == M_DND; }

/* the face has nothing to tell (no request, call, timer, error, setup): the music page may take its place */
int face_calm(struct scene *s) { return waits(face_mode(s)); }
int face_setup(struct scene *s) { return face_mode(s) == M_SETUP; }

/* The screen saver (ck): where the screen went dark once nothing happened for its timeout, the clock.  The timeout as
 * ring_band.c's was: "Screen sleeps after" (0 never), mic off and Do not disturb at most stock's minute.  Only the
 * modes where the face waits */
static long long saver_ms(struct scene *s, int m)
{
    long long t = s->saver_min * 60000LL;
    return (m == M_MUTE || m == M_DND) && t > 60000 ? 60000 : t;
}
/* Wi-Fi motion counts as activity ("mo"); not in Do not disturb, also with the mic off as well (face_mode says M_MUTE
   then: s->dnd, as scene.c's "mo" and ring_band.c go by) */
static int motion_holds(struct scene *s)
{
    return s->moving && s->mo_keep && !s->mo_skip && !s->dnd;
}
static int clock_mode(struct scene *s, int m)
{
    return s->clock_big && s->saver_min > 0 && waits(m) && !motion_holds(s) && s->now - s->active_at >= saver_ms(s, m);
}
int face_saver(struct scene *s) { return s->view == V_FACE && clock_mode(s, face_mode(s)); }

static long long yawn_due(void);
static long long ambient_due(struct scene *s);
static void soon(long long *due, long long t, long long now) { if (t > now && (!*due || t < *due)) *due = t; }

/* the soonest something changes by itself: a timed pattern's end, a blink, a glance */
long long face_due(struct scene *s)
{
    long long due = 0;
    for (int i = 0; i < P_COUNT; i++) if (s->pat[i].on && pats[i].ms >= 0) soon(&due, s->pat[i].at + pats[i].ms, s->now);
    if (s->view == V_FACE && s->clock_big && s->saver_min > 0 && waits(face_mode(s)) && !motion_holds(s) && !clock_mode(s, face_mode(s)))
        soon(&due, s->active_at + saver_ms(s, face_mode(s)), s->now);   /* the screen saver's turn */
    if (s->view == V_FACE && !clock_mode(s, face_mode(s))) {    /* (the clock has no eyes: no frames for blinks) */
        int m = face_mode(s);
        if (m != M_MUTE && m != M_DND) soon(&due, s->face.blink_at, s->now);
        if (m == M_IDLE) soon(&due, yawn_due(), s->now);
        if (m == M_IDLE) soon(&due, ambient_due(s), s->now);    /* the decorations, moving */
        if (m == M_IDLE || m == M_SETUP) soon(&due, s->face.sacc_at, s->now);
    }
    return due;
}

static uint32_t hue(float h)
{
    h = (h - floorf(h)) * 6; float f = h - floorf(h); int q = (int)(f * 255);
    switch ((int)h) {
    case 0: return 0xFF0000u | (uint32_t)q << 8;
    case 1: return (uint32_t)(255 - q) << 16 | 0xFF00u;
    case 2: return 0x00FF00u | (uint32_t)q;
    case 3: return (uint32_t)(255 - q) << 8 | 0xFFu;
    case 4: return (uint32_t)q << 16 | 0xFFu;
    default: return 0xFF0000u | (uint32_t)(255 - q);
    }
}

/* the wall clock; tools/uishot.c pins it to show the themes on given days */
time_t face_time_override;
static void face_tm(struct tm *tm)
{
    time_t t = face_time_override ? face_time_override : time(NULL);
    localtime_r(&t, tm);
}

/* Themes picked on the Echo itself, from the date and the hour: sleepy at night, the church year's feasts (Advent with
 * the Christmas story told through December) and the family's holidays; and play, what a child's fingers do to the face
 * while it waits.  Days as numbers since 1970-01-01 (Howard Hinnant's days_from_civil), so no time zone gets in the way */
enum { T_NONE, T_NEWYEAR, T_EPIPHANY, T_VALENTINE, T_PATRICK, T_PALM, T_EASTER, T_PENTECOST, T_JULY4, T_HALLOWEEN,
       T_THANKS, T_ADVENT, T_CHRISTMAS };
static const char *const greeting[] = {
    [T_NONE] = "Hi there!", [T_NEWYEAR] = "Happy New Year!", [T_EPIPHANY] = "Follow the star!",
    [T_VALENTINE] = "Happy Valentine's Day!", [T_PATRICK] = "Happy St. Patrick's Day!", [T_PALM] = "Hosanna!",
    [T_EASTER] = "He is risen!", [T_PENTECOST] = "Happy Pentecost!", [T_JULY4] = "Happy Fourth of July!",
    [T_HALLOWEEN] = "Happy Halloween!", [T_THANKS] = "Happy Thanksgiving!", [T_ADVENT] = "Jesus is coming!",
    [T_CHRISTMAS] = "Merry Christmas!",
};
static long civil(int y, int m, int d)
{
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400), doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2) / 5 + (unsigned)d - 1;
    return era * 146097 + (long)(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}
static int weekday(long day) { return (int)((day % 7 + 11) % 7); }  /* 0 Sunday: 1970-01-01 was a Thursday */
static long easter(int y)       /* Western Easter: the anonymous Gregorian algorithm */
{
    int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451, n = h + l - 7 * m + 114;
    return civil(y, n / 31, n % 31 + 1);
}
static long advent1(int y)      /* the fourth Sunday before Christmas Day */
{
    long x = civil(y, 12, 25); int wd = weekday(x);
    return x - (wd ? wd : 7) - 21;
}
static long thanksgiving(int y) /* the fourth Thursday of November */
{
    long first = civil(y, 11, 1);
    return first + (4 - weekday(first) + 7) % 7 + 21;
}
/* the theme for the day; in Advent its week (the candles lit) and the days left to Christmas */
static int theme(const struct tm *tm, int *week, int *left)
{
    int y = tm->tm_year + 1900, mo = tm->tm_mon + 1, d = tm->tm_mday;
    long today = civil(y, mo, d), e = easter(y), a = advent1(y), tg = thanksgiving(y), xmas = civil(y, 12, 25);
    *week = 0; *left = 0;
    if ((mo == 12 && d == 31) || (mo == 1 && d == 1)) return T_NEWYEAR;
    if (mo == 1 && d == 6) return T_EPIPHANY;
    if (today >= xmas || today <= civil(y, 1, 5)) return T_CHRISTMAS;
    if (today >= a) { *week = (int)((today - a) / 7) + 1; if (*week > 4) *week = 4; *left = (int)(xmas - today); return T_ADVENT; }
    if (mo == 2 && (d == 13 || d == 14)) return T_VALENTINE;
    if (mo == 3 && d == 17) return T_PATRICK;
    if (today == e - 7) return T_PALM;
    if (today >= e && today < e + 8) return T_EASTER;
    if (today == e + 49) return T_PENTECOST;
    if (mo == 7 && (d == 3 || d == 4)) return T_JULY4;
    if (mo == 10 && d >= 25) return T_HALLOWEEN;
    if (today >= tg - 3 && today <= tg + 2) return T_THANKS;
    return T_NONE;
}
/* the Christmas story through Advent, by the days left: the angel visits Mary, the road to Bethlehem, the town, the
 * shepherds, the star over the stable; Christmas Day the baby in the manger */
enum { S_ANGEL, S_ROAD, S_TOWN, S_SHEPHERDS, S_STAR, S_NATIVITY };
static int story(int left) { return left >= 19 ? S_ANGEL : left >= 12 ? S_ROAD : left >= 7 ? S_TOWN : left >= 3 ? S_SHEPHERDS : S_STAR; }
static int sleepy_hour(const struct tm *tm)    /* 8:00 PM to 6:30 AM */
{
    int mins = tm->tm_hour * 60 + tm->tm_min;
    return mins >= 20 * 60 || mins < 6 * 60 + 30;
}

/* ---- play ---- */
enum { F_NONE, F_WINK_L, F_WINK_R, F_SMILE, F_GIGGLE, F_DIZZY, F_HEARTS, F_SURPRISE, F_WAKE, F_TICKLE, F_CROSS, F_SNEEZE,
       F_MUNCH, F_CHEER };
#define GAME_MS 20000
#define NGAME 8
static struct {
    int mood; long long mood_at, until;
    long long taps[10]; int ntap;
    int follow; float fx, fy;
    long long yawn_at, greet_until;
    float lastx; int dir; long long revs[8];             /* tickle: the finger turning back and forth */
    int boops; long long nose_until;
    long long game_at, end_until; int score;            /* the catch game */
    struct { float x, y, v, ph; long long pop_at; int alive; } item[NGAME];
    int treat_held; float tx, ty; long long treat_back;  /* the treat, held, or eaten until treat_back */
    int held_long;                                      /* an eye held (heart eyes): its letting go is no tap */
    int treat_kind, treat_th, need_pick, eaten;         /* the treat out now, for which theme; the one just eaten */
    float sep;                                          /* the eyes' distance, crossed by a boop */
    int ambient;                                        /* decorations moving: frames now and then */
} fun = { .sep = 1, .treat_th = -1 };
static long long yawn_due(void) { return fun.yawn_at; }
static long long ambient_due(struct scene *s) { return fun.ambient ? s->now + 66 : 0; }   /* about 15 a second */
static void mood(struct scene *s, int m, long long ms)
{
    fun.mood = m; fun.mood_at = s->now; fun.until = s->now + ms;
}
/* a tap on the face: a smile, a giggle after four quick ones, dizzy after nine */
static void tapped(struct scene *s)
{
    memmove(fun.taps + 1, fun.taps, sizeof fun.taps - sizeof fun.taps[0]);
    fun.taps[0] = s->now; if (fun.ntap < 10) fun.ntap++;
    int quick = 0, recent = 0;
    for (int i = 0; i < fun.ntap; i++) { if (s->now - fun.taps[i] < 4000) quick++; if (s->now - fun.taps[i] < 2500) recent++; }
    if (quick >= 9) { mood(s, F_DIZZY, 2600); fun.ntap = 0; }
    else if (recent >= 4) mood(s, F_GIGGLE, 1600);
    else mood(s, F_SMILE, 900);
}
/* a finger moving over the face: the eyes follow it, and back and forth tickles */
static void rub(struct scene *s, float px, float py)
{
    if (!fun.follow) { fun.follow = 1; fun.lastx = px; fun.dir = 0; }
    fun.fx = px; fun.fy = py;
    if (fabsf(px - fun.lastx) > 0.025f * s->w) {
        int d = px > fun.lastx ? 1 : -1;
        if (fun.dir && d != fun.dir) { memmove(fun.revs + 1, fun.revs, sizeof fun.revs - sizeof fun.revs[0]); fun.revs[0] = s->now; }
        fun.dir = d; fun.lastx = px;
    }
    int n = 0;
    for (int i = 0; i < 8; i++) if (s->now - fun.revs[i] < 1400) n++;
    if (n >= 3) { if (fun.mood == F_TICKLE && s->now < fun.until) fun.until = s->now + 1200; else mood(s, F_TICKLE, 1200); }
}
/* the states the theme's hats and pictures stay in: all but setting up */
static int dresses(int m)
{
    return m == M_IDLE || m == M_LISTEN || m == M_THINK || m == M_TALK || m == M_TIMER || m == M_MUTE || m == M_DND ||
           m == M_CALL_IN || m == M_CALL_OUT || m == M_CALL || m == M_ERROR;
}
static int game_on(struct scene *s) { return fun.game_at && s->now < fun.game_at + GAME_MS; }
static void game_spawn(struct scene *s, int i, int first)
{
    fun.item[i].x = 0.06f + 0.88f * frand(s);
    fun.item[i].y = first ? -0.1f - 0.9f * frand(s) : -0.1f;
    fun.item[i].v = 0.11f + 0.09f * frand(s);           /* screens a second */
    fun.item[i].ph = 6.2832f * frand(s);
    fun.item[i].alive = 1; fun.item[i].pop_at = 0;
}
static void game_start(struct scene *s)
{
    fun.game_at = s->now; fun.score = 0; fun.end_until = 0;
    for (int i = 0; i < NGAME; i++) game_spawn(s, i, 1);
}
static float item_x(struct scene *s, int i) { return (fun.item[i].x + 0.02f * sinf(s->now / 500.0f + fun.item[i].ph)) * s->w; }
static int catch_at(struct scene *s, float px, float py)   /* a falling one under the finger: caught */
{
    float r = 0.11f * s->h;
    for (int i = 0; i < NGAME; i++) {
        if (!fun.item[i].alive) continue;
        float dx = px - item_x(s, i), dy = py - fun.item[i].y * s->h;
        if (dx * dx + dy * dy < r * r) { fun.item[i].alive = 0; fun.item[i].pop_at = s->now; fun.score++; mood(s, F_SMILE, 600); return 1; }
    }
    return 0;
}

/* ---- drawing: each shape takes the next id of the range ids() set, so a theme draws as much as it likes ---- */
static int idc, idend;
static void ids(int from, int to) { idc = from; idend = to; }
static int nid(void) { return idc < idend ? ID_FACE + idc++ : 0; }
static void d_rect(struct scene *s, float x0, float y0, float x1, float y1, float r, uint32_t rgb, int a)
{
    int id = nid();
    if (id) rrect(s, id, x0, y0, x1, y1, fminf(r, fminf(x1 - x0, y1 - y0) / 2), rgb, a);
}
static void d_dot(struct scene *s, float x, float y, float r, uint32_t rgb, int a) { d_rect(s, x - r, y - r, x + r, y + r, r, rgb, a); }
static void d_poly(struct scene *s, const float *xy, int n, uint32_t rgb, int a) { int id = nid(); if (id) poly(s, id, xy, n, rgb, a); }
static void d_tri(struct scene *s, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t rgb, int a)
{
    float xy[6] = { x0, y0, x1, y1, x2, y2 };
    d_poly(s, xy, 3, rgb, a);
}
static void d_quad(struct scene *s, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t rgb, int a)
{
    float xy[8] = { x0, y0, x1, y1, x2, y2, x3, y3 };
    d_poly(s, xy, 4, rgb, a);
}
static void d_seg(struct scene *s, float x0, float y0, float x1, float y1, float wd, uint32_t rgb, int a)
{
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f) { nid(); return; }
    float nx = -dy / len * wd / 2, ny = dx / len * wd / 2;
    d_quad(s, x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, rgb, a);
}
static void d_arc(struct scene *s, float x, float y, float r, float t, float a0, float a1, uint32_t rgb, int a)
{
    int id = nid();
    if (id) arc(s, id, x, y, r, t, a0, a1, rgb, a);
}
static void d_text(struct scene *s, const char *str, float px, float x, float y, int align, uint32_t rgb)
{
    int id = nid();
    if (id) text(s, id, str, px, 1, s->w, x, y, align, rgb, 255);
}
#define RX(px, py) (x + (px) * c - (py) * sn)   /* a point turned by the angle whose cos, sin are c, sn, about x, y */
#define RY(px, py) (y + (px) * sn + (py) * c)

static void heart(struct scene *s, float x, float y, float r, uint32_t rgb)   /* two round lobes on a point */
{
    y -= 0.1f * r;
    d_dot(s, x - 0.48f * r, y - 0.25f * r, 0.52f * r, rgb, 255);
    d_dot(s, x + 0.48f * r, y - 0.25f * r, 0.52f * r, rgb, 255);
    d_quad(s, x - 0.851f * r, y + 0.115f * r, x, y - 0.1f * r, x + 0.851f * r, y + 0.115f * r, x, y + 0.98f * r, rgb, 255);
}
static void sparkle(struct scene *s, float x, float y, float r, uint32_t rgb)  /* a four-pointed star */
{
    d_quad(s, x, y - r, x + 0.24f * r, y, x, y + r, x - 0.24f * r, y, rgb, 255);
    d_quad(s, x - r, y, x, y - 0.24f * r, x + r, y, x, y + 0.24f * r, rgb, 255);
}
static void snowflake(struct scene *s, float x, float y, float r)
{
    for (int i = 0; i < 3; i++) {
        float a = i * 1.0472f + 0.26f;
        d_seg(s, x - r * cosf(a), y - r * sinf(a), x + r * cosf(a), y + r * sinf(a), 0.2f * r, 0xCFE3F5, 255);
    }
}
static void shamrock(struct scene *s, float x, float y, float r)
{
    d_seg(s, x, y + 0.2f * r, x + 0.3f * r, y + 1.25f * r, 0.16f * r, 0x1F8F3A, 255);
    d_dot(s, x, y - 0.5f * r, 0.48f * r, 0x2FBF4F, 255);
    d_dot(s, x - 0.48f * r, y + 0.1f * r, 0.48f * r, 0x2FBF4F, 255);
    d_dot(s, x + 0.48f * r, y + 0.1f * r, 0.48f * r, 0x2FBF4F, 255);
}
static void leaf(struct scene *s, float x, float y, float r, float ang, uint32_t rgb)
{
    float c = cosf(ang), sn = sinf(ang);
    d_quad(s, RX(0, -r), RY(0, -r), RX(0.6f * r, 0), RY(0.6f * r, 0), RX(0, r), RY(0, r), RX(-0.6f * r, 0), RY(-0.6f * r, 0), rgb, 255);
    d_seg(s, RX(0, -0.7f * r), RY(0, -0.7f * r), RX(0, 1.35f * r), RY(0, 1.35f * r), 0.1f * r, gfx_scale(rgb, 0.6f), 255);
}
static void flame(struct scene *s, float x, float y, float r)
{
    d_dot(s, x, y, r, 0xFF9F1C, 255);
    d_tri(s, x - 0.95f * r, y - 0.3f * r, x + 0.95f * r, y - 0.3f * r, x, y - 2.4f * r, 0xFF9F1C, 255);
    d_dot(s, x, y + 0.1f * r, 0.5f * r, 0xFFE082, 255);
}
static void egg(struct scene *s, float x, float y, float r, uint32_t rgb, uint32_t band)
{
    d_rect(s, x - 0.75f * r, y - r, x + 0.75f * r, y + r, 0.75f * r, rgb, 255);
    d_rect(s, x - 0.74f * r, y - 0.1f * r, x + 0.74f * r, y + 0.16f * r, 0, band, 255);
}
static void burst(struct scene *s, float x, float y, float r, uint32_t rgb, int a)
{
    for (int i = 0; i < 10; i++) {
        float t = i * 0.6283f;
        d_seg(s, x + 0.35f * r * cosf(t), y + 0.35f * r * sinf(t), x + r * cosf(t), y + r * sinf(t), 0.08f * r, rgb, a);
    }
}
static void person(struct scene *s, float x, float g, float ht, uint32_t robe, uint32_t cloth, int beard)  /* robe, head, headcloth */
{
    float h = s->h;
    d_tri(s, x, g - ht, x - 0.055f * h, g, x + 0.055f * h, g, robe, 255);
    d_dot(s, x, g - ht - 0.012f * h, 0.03f * h, cloth, 255);
    d_dot(s, x, g - ht - 0.005f * h, 0.023f * h, 0xF0C29A, 255);
    if (beard) d_dot(s, x, g - ht + 0.012f * h, 0.015f * h, 0x6D4C41, 255);
}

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
    moon(s, 0.92f * s->w, 0.14f * h, 0.05f * h, 1);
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
static void dove(struct scene *s, float x, float y)         /* the Holy Spirit descending like a dove */
{
    float h = s->h, t = (float)(s->now % 600000);
    x += 0.02f * s->w * sinf(t / 2200); y += 0.015f * h * sinf(t / 900);
    for (int i = 0; i < 5; i++) {                           /* light coming down with it */
        float k = 0.5f + 0.5f * sinf(t / 350 + i * 1.7f), d = fmodf(t / 1800 + i * 0.2f, 1);
        sparkle(s, x + (-0.06f + 0.03f * i) * h, y + 0.06f * h + d * 0.3f * h, (0.006f + 0.012f * k) * h * (1 - d), 0xFFF3C4);
    }
    float up = 0.5f + 0.5f * sinf(t / 200), L = 0.1f * h * (0.3f + 0.7f * up);
    d_quad(s, x - 0.02f * h, y - 0.005f * h, x + 0.03f * h, y - 0.005f * h, x + 0.07f * h, y + 0.04f * h - L, x + 0.005f * h, y + 0.02f * h - L, 0xE0E0E0, 255);
    d_quad(s, x + 0.04f * h, y - 0.01f * h, x + 0.04f * h, y + 0.015f * h, x + 0.095f * h, y + 0.03f * h, x + 0.095f * h, y - 0.018f * h, 0xF5F5F5, 255);
    d_rect(s, x - 0.055f * h, y - 0.022f * h, x + 0.055f * h, y + 0.022f * h, 0.022f * h, 0xFFFFFF, 255);
    d_dot(s, x - 0.058f * h, y - 0.022f * h, 0.022f * h, 0xFFFFFF, 255);
    d_tri(s, x - 0.076f * h, y - 0.026f * h, x - 0.076f * h, y - 0.014f * h, x - 0.094f * h, y - 0.02f * h, 0xFFB74D, 255);
    d_dot(s, x - 0.064f * h, y - 0.026f * h, 0.004f * h, 0x333333, 255);
    d_quad(s, x - 0.02f * h, y - 0.008f * h, x + 0.03f * h, y - 0.008f * h, x + 0.06f * h, y - 0.008f * h - L, x - 0.005f * h, y - 0.008f * h - 0.85f * L, 0xFFFFFF, 255);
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
static const uint32_t bright[] = { 0xFF5C8A, 0xFFD23F, 0x3EC1D3, 0x7BE07B, 0xB388FF };
static const uint32_t autumn[] = { 0xE65100, 0xC62828, 0xF9A825, 0xA1887F };
static void falling_one(struct scene *s, int kind, int i, float x, float y, float r)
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
static void particles(struct scene *s, int th)
{
    int kind = falling(th);
    if (!kind) return;
    float w = s->w, h = s->h, t = (float)(s->now % 3600000);
    for (int i = 0; i < 6; i++) {                               /* along the sides, clear of the eyes */
        float d = fmodf(spots[i][1] + t * (0.00004f + 0.000006f * i), 1.15f) - 0.07f;
        float y = (kind == K_HEARTS ? 1 - d : d) * h, x = spots[i][0] * w + 0.012f * w * sinf(t / 1400 + i * 1.3f);
        falling_one(s, kind, i, x, y, 0.035f * h * spots[i][2]);
    }
}
/* the theme's own pictures, around the face: hats sit on it (cx, top: the eyes' middle and top edge), the rest stays
 * in the corners, clear of the eyes and the clock */
static void decor(struct scene *s, int th, int week, int left)
{
    float w = s->w, h = s->h, g = 0.93f * h, rx = 0.86f * w, t = (float)(s->now % 600000);
    switch (th) {
    case T_ADVENT:
        wreath(s, 0.12f * w, 0.88f * h, week);
        switch (story(left)) {
        case S_ANGEL: angel(s, rx, 0.5f * h); break;
        case S_ROAD: road(s, rx - 0.02f * w, g); break;
        case S_TOWN: town(s, rx, g); break;
        case S_SHEPHERDS: shepherds(s, rx - 0.02f * w, g); break;
        default: big_star(s, rx, 0.17f * h, 0.07f * h, g - 0.28f * h); stable(s, rx, g, 0); break;
        }
        break;
    case T_CHRISTMAS:
        big_star(s, rx, 0.17f * h, 0.07f * h, g - 0.28f * h);
        stable(s, rx, g, 1);
        break;
    case T_EPIPHANY: {
        big_star(s, rx, 0.2f * h, 0.08f * h, 0);
        for (int i = 0; i < 3; i++) crown(s, (0.07f + 0.07f * i) * w, g - 0.01f * h * fabsf(sinf(t / 400 + i * 0.9f)), (uint32_t[]){ 0xE53935, 0x1E88E5, 0x43A047 }[i]);
        break;
    }
    case T_NEWYEAR: {
        static const float at[2][2] = { { 0.1f, 0.25f }, { 0.89f, 0.6f } };
        fireworks(s, at, 2);
        break;
    }
    case T_VALENTINE: {
        float bx = 0.87f * w + 0.012f * w * sinf(t / 800), by = 0.42f * h + 0.015f * h * sinf(t / 1100);
        d_seg(s, bx, by + 0.07f * h, 0.86f * w, 0.95f * h, 0.004f * h, 0xBDBDBD, 255);
        heart(s, bx, by, 0.08f * h, 0xFF3D6E);
        d_dot(s, bx - 0.035f * h, by - 0.035f * h, 0.012f * h, 0xFFB3C8, 255);
        break;
    }
    case T_PATRICK:
        rainbow(s, 0.12f * w, 0.95f * h);
        for (int i = 0; i < 3; i++) {
            float sx = (0.82f + 0.05f * i) * w, sw = 0.012f * w * sinf(t / 900 + i);
            d_seg(s, sx, g, sx + sw, g - (0.1f + 0.03f * (i % 2)) * h, 0.007f * h, 0x1F8F3A, 255);
            shamrock(s, sx + sw, g - (0.13f + 0.03f * (i % 2)) * h, 0.035f * h);
        }
        break;
    case T_PALM: {
        float sw = 0.1f * sinf(t / 900);
        palm(s, 0.03f * w, 0.98f * h, -1.15f + sw, 0.42f * h);
        palm(s, 0.97f * w, 0.98f * h, -3.1416f + 1.15f - sw, 0.42f * h);
        break;
    }
    case T_EASTER:
        tomb(s, rx, g);
        for (int i = 0; i < 7; i++) {                       /* a tuft of grass under the lilies */
            float gx = (0.04f + 0.025f * i) * w;
            d_tri(s, gx - 0.012f * w, g + 0.02f * h, gx + 0.012f * w, g + 0.02f * h, gx + 0.004f * w * (i % 3 - 1), g - (0.035f + 0.015f * (i % 2)) * h, i % 2 ? 0x388E3C : 0x2E7D32, 255);
        }
        lily(s, 0.08f * w, g, 0.17f * h, 0); lily(s, 0.15f * w, g, 0.22f * h, 1.7f);
        break;
    case T_PENTECOST: dove(s, 0.84f * w, 0.24f * h); break;
    case T_JULY4: {
        static const float at[2][2] = { { 0.88f, 0.22f }, { 0.84f, 0.55f } };
        fireworks(s, at, 2);
        flag(s, 0.04f * w, 0.55f * h);
        break;
    }
    case T_HALLOWEEN:
        moon(s, 0.1f * w, 0.16f * h, 0.06f * h, 0);
        pumpkin(s, 0.88f * w, g, 0.065f * h);
        break;
    case T_THANKS: turkey(s, rx, g); break;
    default: break;
    }
}
/* hats and cheeks: on the face, going where the eyes go */
static void wear(struct scene *s, int th, float cx, float cy, float sep, float top)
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
/* the nightcap, asleep: on the right eye and leaning in like the New Year's party hat, its top drooping over with a
 * pompom on the end, rocking a little as it breathes; Santa's red in Christmastime.  x, y the eye's top middle.  The
 * droop is a tube of overlapping dots and bars, so it bends smoothly */
static void nightcap(struct scene *s, float x, float y, int santa)
{
    float w = s->w, h = s->h, ang = -0.3f + 0.025f * sinf((float)(s->now % 600000) / 1400);
    float c = cosf(ang), sn = sinf(ang), bw = 0.05f * w, ht = 0.17f * h;
    static const uint32_t blue[2] = { 0x5C6BC0, 0xA9B4E8 }, red[2] = { 0xD72631, 0xE53945 };
    const uint32_t *band = santa ? red : blue;
    y -= 0.005f * h;
    float nw = 0.45f * bw, ny = -0.55f * ht;                    /* the cone, up to where it starts to droop */
    d_quad(s, RX(-bw, 0), RY(-bw, 0), RX(bw, 0), RY(bw, 0), RX(nw, ny), RY(nw, ny), RX(-nw, ny), RY(-nw, ny), band[0], 255);
    if (!santa) for (int i = 1; i < 3; i++) {                    /* two stripes, like the party hat's */
        float f = i / 3.0f, hw = bw + (nw - bw) * f, yy = ny * f;
        d_seg(s, RX(-hw, yy), RY(-hw, yy), RX(hw, yy), RY(hw, yy), 0.016f * h, band[1], 255);
    }
    enum { N = 9 };                                             /* the droop: up, over and down towards the middle */
    float p0x = 0, p0y = ny + 0.02f * ht, p1x = 0.1f * bw, p1y = -1.05f * ht, p2x = -0.75f * bw, p2y = -1.12f * ht, p3x = -1.1f * bw, p3y = -0.55f * ht;
    float px[N + 1], py[N + 1], pr[N + 1];
    for (int i = 0; i <= N; i++) {
        float u = (float)i / N, v = 1 - u;
        px[i] = v * v * v * p0x + 3 * v * v * u * p1x + 3 * v * u * u * p2x + u * u * u * p3x;
        py[i] = v * v * v * p0y + 3 * v * v * u * p1y + 3 * v * u * u * p2y + u * u * u * p3y;
        pr[i] = nw * (1 - 0.7f * u);
    }
    for (int i = 0; i < N; i++)
        d_seg(s, RX(px[i], py[i]), RY(px[i], py[i]), RX(px[i + 1], py[i + 1]), RY(px[i + 1], py[i + 1]), 2 * pr[i + 1], band[0], 255);
    for (int i = 0; i <= N; i++) d_dot(s, RX(px[i], py[i]), RY(px[i], py[i]), pr[i], band[0], 255);
    float bl = 1.1f * bw, br = 0.018f * h;                       /* the fluffy brim */
    d_seg(s, RX(-bl, 0), RY(-bl, 0), RX(bl, 0), RY(bl, 0), 2 * br, 0xF2F2F8, 255);
    d_dot(s, RX(-bl, 0), RY(-bl, 0), br, 0xF2F2F8, 255);
    d_dot(s, RX(bl, 0), RY(bl, 0), br, 0xF2F2F8, 255);
    d_dot(s, RX(p3x, p3y + 0.01f * h), RY(p3x, p3y + 0.01f * h), 0.02f * w, 0xF2F2F8, 255);   /* the pompom */
}

/* the treats to feed it: a new one after each is eaten, from what the day has */
enum { TK_CHIP, TK_SPRINKLE, TK_DONUT, TK_CUPCAKE, TK_APPLE, TK_CONE, TK_LOLLIPOP, TK_CANDYCANE, TK_GINGER, TK_STAR,
       TK_COCOA, TK_PIE, TK_APPLEPIE, TK_CANDY, TK_CARAMEL, TK_CANDYCORN, TK_HEART, TK_CHOCEGG, TK_CARROT, TK_POPSICLE,
       TK_MELON, TK_SHAMROCK };
static const char *const treat_name[] = {
    "cookie", "sugar cookie", "donut", "cupcake", "apple", "ice cream", "lollipop", "candy cane", "gingerbread",
    "star cookie", "hot cocoa", "pumpkin pie", "apple pie", "candy", "caramel apple", "candy corn", "heart cookie",
    "chocolate egg", "carrot", "popsicle", "watermelon", "shamrock cookie",
};
static int treat_set(int th, const unsigned char **l)
{
    static const unsigned char plain[] = { TK_CHIP, TK_SPRINKLE, TK_DONUT, TK_CUPCAKE, TK_APPLE, TK_CONE, TK_LOLLIPOP };
    static const unsigned char xmas[] = { TK_CANDYCANE, TK_GINGER, TK_STAR, TK_COCOA, TK_SPRINKLE };
    static const unsigned char party[] = { TK_CUPCAKE, TK_SPRINKLE, TK_DONUT, TK_COCOA };
    static const unsigned char thanks[] = { TK_PIE, TK_APPLEPIE, TK_APPLE };
    static const unsigned char fall[] = { TK_CANDY, TK_CARAMEL, TK_CANDYCORN };
    static const unsigned char love[] = { TK_HEART, TK_CUPCAKE, TK_LOLLIPOP };
    static const unsigned char spring[] = { TK_CHOCEGG, TK_CARROT, TK_CUPCAKE };
    static const unsigned char summer[] = { TK_POPSICLE, TK_MELON, TK_CONE };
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
static void fan(struct scene *s, float x, float y, float rx, float ry, float a0, float a1, int n, uint32_t rgb)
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
static void treat(struct scene *s, int k, float x, float y)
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
    default: break;
    }
}
static int game_kind(int th)
{
    int k = falling(th);
    return th == T_EASTER ? K_EGGS : k == K_CONFETTI || k == K_NOTHING ? K_STARS : k;
}

/* an open, laughing mouth: dark inside, the eyes' colour round it, a tongue if wanted; y its top edge */
static void open_mouth(struct scene *s, float x, float y, float r, int tongue, uint32_t rim)
{
    fan(s, x, y, r, r, 0, 3.1416f, 8, 0x4A1520);
    if (tongue) {
        d_dot(s, x, y + 0.68f * r, 0.36f * r, 0xFF7C96, 255);
        d_seg(s, x, y + 0.5f * r, x, y + 0.75f * r, 0.05f * r, 0xE0607A, 255);
    }
    d_arc(s, x, y, r, 0.15f * r, 0, 3.1416f, rim, 255);
    d_rect(s, x - 1.08f * r, y - 0.075f * r, x + 1.08f * r, y + 0.075f * r, 0.075f * r, rim, 255);
}
static void o_mouth(struct scene *s, float x, float y, float r, uint32_t rim)
{
    d_dot(s, x, y, r, 0x4A1520, 255);
    d_arc(s, x, y, r, 0.3f * r, 0, 6.2832f, rim, 255);
}
static void nose(struct scene *s, float x, float y, float r)    /* a button nose, shining */
{
    d_rect(s, x - 1.25f * r, y - 0.85f * r, x + 1.25f * r, y + 0.85f * r, 0.85f * r, 0xFF8FA8, 255);
    d_rect(s, x - 0.95f * r, y + 0.1f * r, x + 0.95f * r, y + 0.85f * r, 0.6f * r, 0xF27693, 255);
    d_dot(s, x - 0.45f * r, y - 0.32f * r, 0.26f * r, 0xFFE3EA, 255);
}

/* the face's own play on top: a nose, a mouth, words, the game, the treat */
static void play(struct scene *s, int th, int fm, int yawning, int sleepy, int bedtime, int left, float cx, float cy, uint32_t c)
{
    float w = s->w, h = s->h, my = 0.70f * h, tt = (float)(s->now - fun.mood_at);
    char buf[48], said[48]; const char *msg = NULL;
    ids(450, 520);
    if (s->now < fun.nose_until) nose(s, cx, cy + 0.15f * h, 0.028f * h);
    switch (fm) {
    case F_SMILE: case F_WINK_L: case F_WINK_R: case F_HEARTS: case F_WAKE:
        d_arc(s, cx, my - 0.06f * h, 0.05f * w, 0.012f * w, 0.55f, 2.6f, c, 255);
        break;
    case F_CHEER: open_mouth(s, cx, my - 0.02f * h, 0.045f * w, 1, c); msg = NULL; break;
    case F_GIGGLE: open_mouth(s, cx, my - 0.02f * h - 0.006f * h * fabsf(sinf(tt / 90)), 0.042f * w, 1, c); msg = "hee hee!"; break;
    case F_TICKLE:
        open_mouth(s, cx, my - 0.03f * h - 0.012f * h * fabsf(sinf(tt / 110)), 0.055f * w, 1, c);
        msg = (int)(tt / 400) % 2 ? "ha ha ha ha!" : "hee hee hee!";
        break;
    case F_DIZZY:
        for (int i = 0; i < 4; i++)
            d_seg(s, cx - 0.06f * w + i * 0.03f * w, my + (i % 2 ? 0.02f : -0.01f) * h, cx - 0.03f * w + i * 0.03f * w, my + (i % 2 ? -0.01f : 0.02f) * h, 0.009f * w, c, 255);
        msg = "whoa!";
        break;
    case F_SURPRISE: case F_CROSS:
        o_mouth(s, cx, my, 0.022f * w, c);
        if (fm == F_CROSS) msg = "boop!";
        break;
    case F_SNEEZE:
        if (tt < 700) { o_mouth(s, cx, my, 0.012f * w + 0.006f * w * tt / 700, c); msg = "ah... ah..."; }
        else if (tt < 1150) {
            open_mouth(s, cx, my - 0.03f * h, 0.05f * w, 0, c);
            for (int i = 0; i < 8; i++) {                   /* the sneeze, sparkling out */
                float a = 0.4f + i * 0.33f, d = (tt - 700) / 450 * 0.25f * h;
                d_dot(s, cx + d * cosf(a + 1.6f) * 1.6f, cy + 0.14f * h + d * sinf(a), 0.008f * h, 0xCFE3F5, 255);
            }
            msg = "ah-CHOO!";
        } else d_arc(s, cx, my - 0.06f * h, 0.05f * w, 0.012f * w, 0.55f, 2.6f, c, 255);
        break;
    case F_MUNCH: {
        float open = fabsf(sinf(tt / 110));
        if (open > 0.3f) open_mouth(s, cx, my - 0.02f * h, 0.028f * w + 0.016f * w * open, 0, c);
        else d_rect(s, cx - 0.035f * w, my - 0.006f * h, cx + 0.035f * w, my + 0.006f * h, 0.006f * h, c, 255);
        for (int i = 0; i < 4; i++) {
            float f = fmodf(tt / 500 + i * 0.25f, 1);
            d_dot(s, cx + (-0.03f + 0.02f * i) * w, my + 0.05f * h + f * 0.12f * h, 0.006f * h, 0xD9A066, 255);
        }
        snprintf(said, sizeof said, "Yum, %s!", treat_name[fun.eaten]);
        msg = said;
        break;
    }
    default: break;
    }
    if (yawning) {
        float k = clampf(sinf(clampf((s->now - fun.yawn_at) / 1600.0f, 0, 1) * 3.1416f), 0, 1);
        if (k > 0.05f) o_mouth(s, cx, my, 0.03f * w * k, gfx_scale(c, 0.8f));
    }
    if (fun.game_at) {                                      /* the catch game: what falls, and what was caught */
        int kind = game_kind(th);
        for (int i = 0; i < NGAME; i++) {
            float x = item_x(s, i), y = fun.item[i].y * h;
            if (fun.item[i].alive) falling_one(s, kind, i, x, y, 0.085f * h);
            else if (fun.item[i].pop_at && s->now - fun.item[i].pop_at < 450) {
                float q = (s->now - fun.item[i].pop_at) / 450.0f;
                burst(s, x, y, 0.09f * h * (0.4f + q), gfx_scale(bright[i % 5], 1 - q), 255);
            }
        }
        snprintf(buf, sizeof buf, "%d caught", fun.score);
        ids(560, 600);
        d_text(s, buf, U(30), w - U(24), 0.04f * h, 2, 0xFFD23F);
    }
    if (fun.treat_th != th || (fun.need_pick && s->now >= fun.treat_back)) {   /* a treat for the day, a new one once eaten */
        const unsigned char *l; int n = treat_set(th, &l), k = l[(int)(frand(s) * n) % n];
        if (n > 1 && k == fun.treat_kind) k = l[(k == l[0]) ? 1 : 0];
        fun.treat_kind = k; fun.treat_th = th; fun.need_pick = 0;
    }
    ids(660, 720);
    if (fun.treat_held) treat(s, fun.treat_kind, fun.tx, fun.ty);
    else if (s->now >= fun.treat_back && !bedtime) treat(s, fun.treat_kind, 0.64f * w, 0.87f * h - 0.008f * h * fabsf(sinf(s->now / 400.0f)));
    ids(600, 640);
    if (!msg && s->now < fun.end_until) {
        if (fun.score) snprintf(buf, sizeof buf, "You caught %d!", fun.score); else snprintf(buf, sizeof buf, "Try again!");
        msg = buf;
    }
    if (!msg && s->now < fun.greet_until) msg = greeting[th];
    if (!msg && th == T_ADVENT && !fun.game_at) {
        if (left == 1) msg = "Christmas is tomorrow!";
        else { snprintf(buf, sizeof buf, "%d days until Christmas", left); msg = buf; }
    }
    if (msg) d_text(s, msg, U(34), w / 2, 0.035f * h, 1, fm == F_NONE ? 0xF6D58E : 0xFFD23F);
    if (sleepy) {                                           /* drifting off: z's beside the right eye */
        float zx = cx + 0.165f * w + 0.15f * w, zy = cy - 0.22f * h;   /* clear of the nightcap */
        d_text(s, "z", U(30), zx, zy, 1, gfx_scale(DIM, 0.85f));
        d_text(s, "z", U(40), zx + U(30), zy - U(44), 1, gfx_scale(DIM, 0.75f));
        d_text(s, "Z", U(52), zx + U(66), zy - U(98), 1, gfx_scale(DIM, 0.65f));
    }
}

static void clock_text(struct scene *s, char *out, size_t n)
{
    struct tm tm; face_tm(&tm);
    if (s->h12) snprintf(out, n, "%d:%02d", tm.tm_hour % 12 ? tm.tm_hour % 12 : 12, tm.tm_min);
    else snprintf(out, n, "%02d:%02d", tm.tm_hour, tm.tm_min);
}

/* the eyes and the mouth; returns whether anything still moves */
static int eyes(struct scene *s, int m, float dt)
{
    float w = s->w, h = s->h, t = (float)(s->now % 600000);
    float ew = 1, lh = 1, rh = 1, gx = 0, gy = 0, mouth = 0, k = 1, sepk = 1; uint32_t col = 0xDCEBFF;
    int blinks = 1, moving = 0;
    float lv = s->level / 100.0f;
    struct tm now_tm; face_tm(&now_tm);
    int week, left, th = theme(&now_tm, &week, &left), idle = m == M_IDLE, sleepy = idle && sleepy_hour(&now_tm), deco = dresses(m);
    int bedtime = sleepy_hour(&now_tm);                         /* no treats at night, even woken by a tap */
    if (bedtime) fun.treat_held = 0;
    if (!idle) { fun.follow = 0; fun.treat_held = 0; fun.game_at = 0; }
    int fm = idle && s->now < fun.until ? fun.mood : F_NONE, hearts = fm == F_HEARTS;
    if (fm != F_NONE) sleepy = 0;                               /* woken by a finger */
    int yawning = sleepy && s->now >= fun.yawn_at && s->now < fun.yawn_at + 1600;
    if (sleepy && s->now >= fun.yawn_at + 1600) fun.yawn_at = s->now + 15000 + (long long)(frand(s) * 20000);
    switch (m) {
    case M_LISTEN: ew = 1.06f; lh = rh = 1.1f + 0.15f * lv; col = CYAN; break;
    case M_THINK: lh = 0.72f; gx = 0.035f + 0.03f * sinf(t * 6.2832f / 1600); gy = -0.07f; col = 0x8FDCFF; moving = 1; break;
    case M_TALK: lh = rh = 0.92f; mouth = 1; col = 0xD8F4FF; break;
    case M_TIMER: ew = 1.08f; lh = rh = 1.15f; gy = -0.02f + 0.025f * fabsf(sinf(t * 3.1416f / 400)); col = 0xFFA51E; moving = 1; break;
    case M_ERROR: lh = rh = 0.5f; gy = 0.03f; col = 0xFF4D4D; break;
    case M_MUTE: lh = rh = 0.07f; col = RED; k = 0.8f; blinks = 0; break;
    case M_DND: lh = rh = 0.07f; gy = 0.04f; col = VIOLET; k = 0.55f; blinks = 0; break;
    case M_CALL_IN: col = GREEN; gy = -0.02f + 0.02f * fabsf(sinf(t * 3.1416f / 650)); moving = 1; break;
    case M_CALL_OUT: col = GREEN; gx = 0.05f * sinf(t * 6.2832f / 1800); moving = 1; break;
    case M_CALL: col = GREEN; break;
    case M_RESET: lh = rh = 0.5f; col = ORANGE; break;
    case M_IDENTIFY: col = hue(t / 2000); moving = 1; break;
    case M_LOGIN: lh = rh = 0.9f + 0.1f * sinf(t * 6.2832f / 1800); col = BLUE; moving = 1; break;
    case M_PLUGIN: col = CYAN; gx = 0.05f * sinf(t * 6.2832f / 1056); moving = 1; break;     /* looking about, as the ring's three LEDs go round */
    case M_PAIRING: col = BLUE; gx = 0.06f * sinf(t * 6.2832f / 2000); moving = 1; break;
    case M_SETUP: col = ORANGE; break;
    default: break;
    }
    if (sleepy) { lh = rh = 0.42f; gy = 0.035f; col = 0xC7D3F0; k = 0.75f; }   /* heavy lids, eyes low */
    if (yawning) lh = rh = 0.2f;
    if (idle && !sleepy) {                                      /* the holiday's colour in the eyes */
        if (th == T_HALLOWEEN) col = 0xFFB74D;
        else if (th == T_VALENTINE) col = 0xFFB3CF;
        else if (th == T_PATRICK) col = 0xA5F2B4;
        else if (th == T_THANKS) col = 0xFFE3B8;
    }
    float tt = (float)(s->now - fun.mood_at);
    switch (fm) {
    case F_WINK_L: lh = 0.07f; rh = 1; moving = 1; break;
    case F_WINK_R: rh = 0.07f; lh = 1; moving = 1; break;
    case F_SMILE: lh = rh = 0.5f; gy -= 0.02f; moving = 1; break;
    case F_CHEER: lh = rh = 0.5f; gy = -0.02f - 0.04f * fabsf(sinf(tt / 180)); moving = 1; break;
    case F_GIGGLE: lh = rh = 0.32f; gy = -0.035f * fabsf(sinf(tt * 3.1416f / 160)); moving = 1; break;
    case F_TICKLE: lh = rh = 0.22f; gx = 0.012f * sinf(t / 45); gy = -0.02f - 0.02f * fabsf(sinf(t / 110)); moving = 1; break;
    case F_DIZZY: ew = 0.9f + 0.15f * sinf(tt / 120); gx = 0.045f * cosf(tt / 140); gy = 0.045f * sinf(tt / 140); moving = 1; break;
    case F_SURPRISE: ew = 1.15f; lh = rh = 1.25f; moving = 1; break;
    case F_CROSS: sepk = 0.6f; ew = 0.85f; moving = 1; break;
    case F_SNEEZE:
        if (tt < 700) { lh = rh = 0.8f - 0.55f * tt / 700; gy = -0.025f * tt / 700; }
        else if (tt < 1150) { lh = rh = 0.07f; gy = 0.04f; }
        else { lh = rh = 1.2f; ew = 1.1f; }
        moving = 1;
        break;
    case F_MUNCH: lh = rh = 0.5f; gy = 0.012f * sinf(tt / 110); moving = 1; break;
    case F_WAKE: lh = rh = 1.1f; moving = 1; break;
    case F_HEARTS: moving = 1; break;
    default: break;
    }
    int held = fm == F_TICKLE || fm == F_DIZZY || fm == F_CROSS || fm == F_SNEEZE;
    if (fun.follow && idle && !held) {                          /* a finger (or the treat in it): the eyes follow */
        gx = clampf((fun.fx - w / 2) / w * 0.3f, -0.11f, 0.11f); gy = clampf((fun.fy - 0.43f * h) / h * 0.3f, -0.07f, 0.07f);
    }
    if ((m == M_IDLE || m == M_SETUP) && !fun.follow && !held) {   /* glancing about now and then */
        if (s->now >= s->face.sacc_at) {
            int centre = frand(s) < 0.35f;
            float range = sleepy ? 0.4f : 1;                    /* sleepy: hardly looking about */
            s->face.sgx = centre ? 0 : (frand(s) - 0.5f) * 0.14f * range; s->face.sgy = centre ? 0 : (frand(s) - 0.5f) * 0.1f * range;
            s->face.sacc_at = s->now + (m == M_SETUP ? 900 : 1800) + (long long)(frand(s) * (m == M_SETUP ? 1200 : 4200));
        }
        gx += s->face.sgx; gy += s->face.sgy;
    }
    if (!idle && s->face.poke_at && s->now - s->face.poke_at < POKE_MS) { /* touched: a squinting smile towards the finger */
        lh = rh = 0.5f; gy -= 0.02f; gx = s->face.pokex; moving = 1;
    }
    float bl = 1;
    if (blinks && fm != F_WINK_L && fm != F_WINK_R && fm != F_SNEEZE && fm != F_TICKLE && !yawning) {
        int shut = sleepy ? 450 : 70, open = sleepy ? 800 : 110;   /* sleepy: slow, heavy blinks */
        if (s->now >= s->face.blink_at + shut + open) s->face.blink_at = s->now + 2500 + (long long)(frand(s) * 4000);
        long long b = s->now - s->face.blink_at;
        if (b >= 0 && b < shut + open) { bl = b < shut ? 1 - (float)b / shut : (float)(b - shut) / open; bl = clampf(bl, 0.06f, 1); moving = 1; }
    }
    struct face *f = &s->face;
    f->ew.t = ew; f->lh.t = lh * bl; f->rh.t = rh * bl; f->gx.t = gx; f->gy.t = gy;
    f->cr.t = (col >> 16 & 255); f->cg.t = (col >> 8 & 255); f->cb.t = (col & 255); f->br.t = k;
    f->mw.t = mouth ? 0.7f + 0.6f * lv : 0.5f; f->mh.t = mouth ? 0.15f + lv : 0; f->ma.t = mouth;
    moving |= ease(&f->ew, dt, 90) | ease(&f->lh, dt, bl < 1 ? 20 : 70) | ease(&f->rh, dt, bl < 1 ? 20 : 70);
    moving |= ease(&f->gx, dt, 70) | ease(&f->gy, dt, 70) | ease(&f->br, dt, 200);
    moving |= ease(&f->cr, dt, 120) | ease(&f->cg, dt, 120) | ease(&f->cb, dt, 120);
    moving |= ease(&f->mw, dt, 60) | ease(&f->mh, dt, 45) | ease(&f->ma, dt, 90);
    fun.sep += (sepk - fun.sep) * clampf(dt / 80, 0, 1);
    if (fabsf(sepk - fun.sep) > 0.003f) moving = 1; else fun.sep = sepk;
    uint32_t c = gfx_scale((uint32_t)clampf(f->cr.v, 0, 255) << 16 | (uint32_t)clampf(f->cg.v, 0, 255) << 8 | (uint32_t)clampf(f->cb.v, 0, 255), f->br.v);

    if (fun.game_at) {                                          /* the catch game goes on, then its score */
        if (s->now >= fun.game_at + GAME_MS) { fun.game_at = 0; fun.end_until = s->now + 3500; mood(s, fun.score ? F_CHEER : F_SURPRISE, 3000); }
        else for (int i = 0; i < NGAME; i++) {
            if (fun.item[i].alive) { fun.item[i].y += fun.item[i].v * dt / 1000; if (fun.item[i].y > 1.1f) game_spawn(s, i, 0); }
            else if (s->now - fun.item[i].pop_at > 600) game_spawn(s, i, 0);
        }
        moving = 1;
    }
    if (deco && !sleepy) {                                      /* behind the eyes (asleep: none of it) */
        ids(100, 200); if (!fun.game_at) particles(s, th);
        ids(200, 420); decor(s, th, week, left);
    }
    float EW = 0.135f * w, EH = 0.38f * h, cy = 0.43f * h + f->gy.v * h, sep = 0.165f * w * fun.sep, cx = w / 2 + f->gx.v * w;
    for (int e = 0; e < 2; e++) {
        float ex = cx + (e ? sep : -sep), ww = EW * f->ew.v, hh = fmaxf(EH * (e ? f->rh.v : f->lh.v), 0.025f * h);
        if (hearts) {                   /* loved: heart eyes, beating */
            ids(640 + 4 * e, 644 + 4 * e);
            heart(s, ex, cy, 0.55f * EW * (1 + 0.08f * sinf((s->now - fun.mood_at) / 110.0f)), 0xFF4F81);
            continue;
        }
        rrect(s, ID_FACE + 1 + e, ex - ww / 2, cy - hh / 2, ex + ww / 2, cy + hh / 2, fminf(0.4f * EW, hh / 2), c, 255);
    }
    if (f->ma.v > 0.01f) {
        float mw = 0.09f * w * f->mw.v, mh = fmaxf(0.012f * h, 0.11f * h * f->mh.v), my = 0.76f * h + f->gy.v * h;
        rrect(s, ID_FACE + 3, cx - mw / 2, my - mh / 2, cx + mw / 2, my + mh / 2, mh / 2, c, (int)(255 * clampf(f->ma.v, 0, 1)));
    }
    if (sleepy) {
        int xmas = th == T_CHRISTMAS || (th == T_ADVENT && left <= 1);   /* Christmas Eve to Jan 5: Santa's cap */
        ids(420, 450); nightcap(s, cx + sep + 0.01f * w, cy - EH * 0.42f / 2, xmas);
    }
    else if (deco) { ids(420, 450); wear(s, th, cx, cy, sep, cy - EH / 2); }
    if (idle) {
        play(s, th, fm, yawning, sleepy, bedtime, left, cx, cy, c);
        if (s->now < fun.greet_until || s->now < fun.end_until || yawning || fun.treat_held) moving = 1;
        /* play: the whole screen follows a finger and is tickled; above the eyes hello and the game; the nose boops; the
         * eyes wink; the treat goes in the mouth */
        hit_drag(s, 0, U(40), w, h, A_FUN, 0);
        hit(s, cx - 0.25f * w, U(40), cx + 0.25f * w, cy - EH / 2, A_FUN, 1);
        hit(s, cx - 0.07f * w, cy + 0.06f * h, cx + 0.07f * w, cy + EH / 2 + 0.05f * h, A_FUN, 3);
        hit_drag(s, cx - sep - EW / 2, cy - EH / 2, cx - sep + EW / 2, cy + EH / 2, A_POKE, 0);
        hit_drag(s, cx + sep - EW / 2, cy - EH / 2, cx + sep + EW / 2, cy + EH / 2, A_POKE, 1);
        if (fun.treat_held || (s->now >= fun.treat_back && !bedtime)) {   /* (bedtime: no treat out) */
            float tx = fun.treat_held ? fun.tx : 0.64f * w, ty = fun.treat_held ? fun.ty : 0.87f * h;
            hit_free(s, tx - 0.08f * h, ty - 0.09f * h, tx + 0.08f * h, ty + 0.09f * h, A_FUN, 2);
        }
    } else hit(s, cx - sep - EW, cy - EH, cx + sep + EW, cy + EH, A_POKE, 0);
    fun.ambient = deco && th != T_NONE && !sleepy;
    return moving;
}

static void pill(struct scene *s, int id, float cx, float cy, float w, const char *label, uint32_t col, int act)
{
    float h = U(60);
    int on = pressed(s, act, 0);
    rrect(s, id, cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, h / 2, on ? gfx_scale(col, 0.7f) : col, 255);
    text(s, id + 1, label, U(28), 1, w - U(16), cx, cy - U(14), 1, 0x000000, 255);
    hit(s, cx - w / 2 - U(8), cy - h / 2 - U(8), cx + w / 2 + U(8), cy + h / 2 + U(8), act, 0);
}

static void caption(struct scene *s, int m, int *used)
{
    float w = s->w, h = s->h, y = 0.8f * h, px = U(30); char buf[300] = "";
    uint32_t c = FG;
    *used = 1;
    switch (m) {
    case M_TIMER:
        text(s, ID_FACE + 10, s->timers[0] ? s->timers : "Timer", px, 1, 0.5f * w, 0.3f * w, y - U(15), 1, c, 255);
        pill(s, ID_FACE + 60, 0.72f * w, y, 0.22f * w, "Stop", 0xFFA51E, A_TIMERSTOP);
        break;
    case M_CALL_IN:
        text(s, ID_FACE + 10, s->peer[0] ? s->peer : "Drop In", px, 1, 0.4f * w, 0.22f * w, y - U(15), 1, c, 255);
        pill(s, ID_FACE + 60, 0.55f * w, y, 0.2f * w, "Decline", RED, A_HANGUP);
        pill(s, ID_FACE + 63, 0.8f * w, y, 0.2f * w, "Answer", GREEN, A_ANSWER);
        break;
    case M_CALL_OUT: case M_CALL:
        snprintf(buf, sizeof buf, m == M_CALL_OUT ? "Calling %s" : "%s", s->peer[0] ? s->peer : "Drop In");
        text(s, ID_FACE + 10, buf, px, 1, 0.5f * w, 0.3f * w, y - U(15), 1, c, 255);
        pill(s, ID_FACE + 60, 0.75f * w, y, 0.2f * w, "End", RED, A_HANGUP);
        break;
    case M_MUTE: text(s, ID_FACE + 10, "Microphone off", px, 0, 0.8f * w, w / 2, y - U(15), 1, RED, 255); break;
    case M_DND: text(s, ID_FACE + 10, "Do not disturb", px, 0, 0.8f * w, w / 2, y - U(15), 1, gfx_scale(VIOLET, 0.8f), 255); break;
    case M_SETUP:
        snprintf(buf, sizeof buf, "Add %s in Home Assistant", s->name[0] ? s->name : "me");
        text(s, ID_FACE + 10, buf, px, 0, 0.9f * w, w / 2, y - U(15), 1, c, 255);
        break;
    case M_LOGIN:
        snprintf(buf, sizeof buf, "A browser wants in: press %s", s->act[0] ? s->act : "the action button");
        text(s, ID_FACE + 10, buf, px, 0, 0.92f * w, w / 2, y - U(15), 1, c, 255);
        break;
    case M_PLUGIN:                      /* not the login's words.  Two things show this pattern (web.c): a plugin's
                                         * install, which a press accepts, and the note of a copied plugin, which
                                         * the button held for a second takes off; the page that asked says which */
        snprintf(buf, sizeof buf, "Plugins: the settings page says how to use %s", s->act[0] ? s->act : "the action button");
        text(s, ID_FACE + 10, buf, px, 0, 0.92f * w, w / 2, y - U(15), 1, c, 255);
        break;
    case M_PAIRING: text(s, ID_FACE + 10, "Bluetooth pairing", px, 0, 0.8f * w, w / 2, y - U(15), 1, c, 255); break;
    case M_RESET: text(s, ID_FACE + 10, "Resetting", px, 0, 0.8f * w, w / 2, y - U(15), 1, c, 255); break;
    case M_IDENTIFY: text(s, ID_FACE + 10, s->name, px, 1, 0.8f * w, w / 2, y - U(15), 1, c, 255); break;
    default: *used = 0;
    }
}

/* the face's bottom line: the track playing, with its own play/pause; a tap anywhere else on it opens the music */
static void miniplayer(struct scene *s)
{
    float w = s->w, h = s->h, y0 = 0.79f * h, y1 = 0.95f * h, x0 = 0.22f * w, x1 = 0.78f * w, ph = y1 - y0;
    rrect(s, ID_FACE + 30, x0, y0, x1, y1, ph / 2, pressed(s, A_TOMUSIC, 0) ? 0x2A2E35 : DARK, 255);
    float a = ph - U(12);
    if (!image(s, ID_FACE + 31, &s->art, x0 + U(6), y0 + U(6), a, a, a / 2)) {
        rrect(s, ID_FACE + 31, x0 + U(6), y0 + U(6), x0 + U(6) + a, y0 + U(6) + a, a / 2, 0x30343B, 255);
        icon(s, ID_FACE + 32, IC_NOTE, x0 + U(6) + a / 2, y0 + ph / 2, a * 0.32f, DIM, 0x30343B);
    }
    float tx = x0 + U(18) + a, tw = x1 - tx - ph - U(8);
    text(s, ID_FACE + 35, s->title[0] ? s->title : "Music Assistant", U(23), 1, tw, tx, y0 + U(8), 0, FG, 255);
    text(s, ID_FACE + 36, s->artist, U(19), 0, tw, tx, y0 + U(34), 0, DIM, 255);
    hit(s, x0, y0, x1 - ph, y1, A_TOMUSIC, 0);
    if (can(s, s->mstate == 1 ? "pause" : "play")) {
        float bx = x1 - ph / 2, by = (y0 + y1) / 2;
        rrect(s, ID_FACE + 37, bx - a / 2, by - a / 2, bx + a / 2, by + a / 2, a / 2, pressed(s, A_PLAYPAUSE, 0) ? 0xB0B4BA : FG, 255);
        icon(s, ID_FACE + 38, s->mstate == 1 ? IC_PAUSE : IC_PLAY, bx + (s->mstate == 1 ? 0 : a * 0.03f), by, a * 0.27f, DARK, FG);
        hit(s, x1 - ph, y0, x1, y1, A_PLAYPAUSE, 0);
    }
}

/* the time as large as the screen takes it, the date under it, and at the bottom what plays or why it is quiet */
static void big_clock(struct scene *s, int m)
{
    float w = s->w, h = s->h; char clk[16], day[64];
    struct tm tm; face_tm(&tm);
    clock_text(s, clk, sizeof clk);
    ui_date(day, sizeof day, &tm, s->lang);
    /* 0.56 of the height fits the Shows' 960 x 454; a narrower screen takes it smaller.  Measured on "88:88" so the
     * digits keep one size all day (a tabular look without a tabular font).  With the music's bar at the bottom
     * (0.79 of the height down) the clock is a little smaller and higher, or the date touched it */
    int player = m == M_IDLE && s->music && (s->title[0] || s->mstate);
    float px = (player ? 0.48f : 0.56f) * h, fit = (float)text_measure(s, "88:88", px, 0);
    if (fit > 0.92f * w) px *= 0.92f * w / fit;
    const struct ui_text *mask = text_mask(s, clk, px, 0, w);
    float th = mask ? (float)mask->h : px, cy = (player ? 0.34f : 0.40f) * h;
    text(s, ID_FACE + 40, clk, px, 0, w, w / 2, cy - th / 2, 1, FG, 255);
    text(s, ID_FACE + 41, day, 0.085f * h, 0, 0.9f * w, w / 2, cy + th / 2 + 0.03f * h, 1, DIM, 255);
    if (m == M_MUTE) text(s, ID_FACE + 10, "Microphone off", U(30), 0, 0.8f * w, w / 2, 0.87f * h - U(15), 1, RED, 255);
    else if (m == M_DND) text(s, ID_FACE + 10, "Do not disturb", U(30), 0, 0.8f * w, w / 2, 0.87f * h - U(15), 1, gfx_scale(VIOLET, 0.8f), 255);
    else if (player) miniplayer(s);
    if (!s->saver_was) send(s, "log screen saver: the clock, nothing for %d min", (int)(saver_ms(s, m) / 60000));
    s->saver_on = 1;
    hit(s, 0, 0, w, h, A_WAKE, 0);                              /* a touch wakes the face, and does nothing else */
}

int face_view(struct scene *s, float dt)
{
    /* Full brightness whatever the room: the backlight dims as stock's does (screen_brightness_auto, main.sh
     * backlight), and dimming the face under it as well left it at half in lit rooms (issue #126) */
    int m = face_mode(s), used = 0, moving;
    char clk[16];
    fill(s, ID_FACE, (struct rect){ 0, 0, s->w, s->h }, BG);
    if (!waits(m)) scene_active(s, "the face's mode %d", m);   /* listening, a reply, a timer ringing, a call... */
    if (clock_mode(s, m)) { big_clock(s, m); return 0; }      /* nothing moves: redrawn at the minute (scene.c) */
    moving = eyes(s, m, dt);
    caption(s, m, &used);
    clock_text(s, clk, sizeof clk);
    if (!used && s->music && (s->title[0] || s->mstate)) miniplayer(s), used = 1;
    if (used) text(s, ID_FACE + 20, clk, U(33), 0, s->w, s->w - U(28), U(14), 2, DIM, 255);
    else text(s, ID_FACE + 20, clk, U(47), 0, s->w, s->w / 2.0f, 0.83f * s->h, 1, DIM, 255);
    if (s->face.poke_at && s->now - s->face.poke_at < POKE_MS + 400) moving = 1;
    return moving;
}

int face_act(struct scene *s, int a, int arg, int ev)
{
    (void)arg;
    if (a == A_WAKE) { if (ev == EV_TAP || ev == EV_LONG) scene_active(s, "the clock touched"); return 1; }
    if (a == A_FUN) {
        struct tm tm; face_tm(&tm); int night = sleepy_hour(&tm);
        float px = (float)s->x, py = (float)s->y;
        if (arg == 1 || arg == 3) {                         /* above the eyes: hello and the catch game; the nose: boop */
            if (ev != EV_TAP && ev != EV_LONG) return 0;
            if (game_on(s) && catch_at(s, px, py)) {}
            else if (arg == 1) {
                if (game_on(s)) tapped(s);
                else { mood(s, F_SURPRISE, 1000); fun.greet_until = s->now + 2500; game_start(s); }
            } else {
                fun.boops++; fun.nose_until = s->now + 2200;
                if (fun.boops % 3) mood(s, F_CROSS, 1300); else mood(s, F_SNEEZE, 1800);
            }
        } else if (arg == 2) {                              /* the treat: to the mouth, eaten; let go elsewhere, back */
            if (ev == EV_DRAG) {
                if (s->dragging) { fun.treat_held = 1; fun.tx = px; fun.ty = py; fun.follow = 1; fun.fx = px; fun.fy = py; }
            } else if (ev == EV_DROP) {
                if (fun.treat_held) {
                    if (fabsf(px - s->w / 2.0f) < 0.14f * s->w && fabsf(py - 0.7f * s->h) < 0.2f * s->h) { mood(s, F_MUNCH, 2400); fun.treat_back = s->now + 4000; fun.eaten = fun.treat_kind; fun.need_pick = 1; }
                    fun.treat_held = 0; fun.follow = 0;
                } else mood(s, F_SURPRISE, 800);
            } else return 0;
        } else if (ev == EV_DRAG) {                         /* the screen: the eyes follow the finger; back and forth tickles */
            if (s->dragging) rub(s, px, py);
        } else if (ev == EV_DROP) {
            if (fun.follow) fun.follow = 0;
            else if (!(game_on(s) && catch_at(s, px, py))) { tapped(s); if (night && fun.mood == F_SMILE) mood(s, F_WAKE, 2500); }
        } else return 0;
        scene_active(s, "the face played with");
        return 1;
    }
    if (a == A_POKE && face_mode(s) == M_IDLE) {            /* an eye: tapped, a wink; held, heart eyes; rubbed, tickled */
        float px = (float)s->x, py = (float)s->y;
        if (ev == EV_LONG) { fun.held_long = 1; mood(s, F_HEARTS, 2500); }
        else if (ev == EV_DRAG) { if (s->dragging) rub(s, px, py); }
        else if (ev == EV_DROP) {
            if (fun.held_long) fun.held_long = 0;
            else if (fun.follow) fun.follow = 0;
            else if (!(game_on(s) && catch_at(s, px, py))) { tapped(s); if (fun.mood == F_SMILE) mood(s, arg ? F_WINK_R : F_WINK_L, 450); }
        } else return 0;
        scene_active(s, "the face played with");
        return 1;
    }
    if (ev != EV_TAP) return 0;
    switch (a) {
    case A_POKE: s->face.poke_at = s->now; s->face.pokex = clampf((s->x - s->w / 2.0f) / s->w * 0.2f, -0.08f, 0.08f); break;
    case A_PLAYPAUSE: music_toggle(s); break;
    case A_TOMUSIC: music_show(s, 0); break;
    case A_ANSWER: send(s, "dropin %s", "answer"); break;
    case A_HANGUP: send(s, "dropin %s", "hangup"); break;
    case A_TIMERSTOP: send(s, "timer %s", "stop"); break;
    default: return 0;
    }
    return 1;
}

void face_init(struct scene *s, long long now)
{
    struct face *f = &s->face;
    f->blink_at = now + 2000; f->sacc_at = now + 1500;
    f->ew.v = f->lh.v = f->rh.v = f->br.v = 1; f->mw.v = 0.5f;
    f->cr.v = 0xDC; f->cg.v = 0xEB; f->cb.v = 0xFF;
}
