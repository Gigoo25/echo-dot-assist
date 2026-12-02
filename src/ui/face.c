/* See ui.h: the face.  Two eyes say what the satellite does (the core's patterns, as the light ring shows them), a
 * mouth moves with the reply, the clock below; a ringing timer, a call or setup put words and buttons there instead,
 * and what Music Assistant plays sits there with its own play/pause while nothing else does. */
#include "face_int.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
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
/* when the clock would take over, nothing happening (active_at): 0 where it would not (off, a mode that does not wait,
 * motion holding it).  For the music page as home (scene.c home_music_tick), which hands over to the face for it */
long long face_saver_at(struct scene *s)
{
    int m = face_mode(s);
    return s->clock_big && s->saver_min > 0 && waits(m) && !motion_holds(s) ? s->active_at + saver_ms(s, m) : 0;
}

static long long ambient_due(struct scene *s);
void soon(long long *due, long long t, long long now) { if (t > now && (!*due || t < *due)) *due = t; }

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
        if (m == M_IDLE) soon(&due, ambient_due(s), s->now);    /* the decorations, moving */
        if (m == M_IDLE) soon(&due, persona_due(s), s->now);    /* a yawn, a burp, licking its lips */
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
int story(int left) { return left >= 19 ? S_ANGEL : left >= 12 ? S_ROAD : left >= 7 ? S_TOWN : left >= 3 ? S_SHEPHERDS : S_STAR; }
static int sleepy_hour(const struct tm *tm)    /* 8:00 PM to 6:30 AM */
{
    int mins = tm->tm_hour * 60 + tm->tm_min;
    return mins >= 20 * 60 || mins < 6 * 60 + 30;
}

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

/* ---- play ---- */
struct face_fun fun = { .sep = 1, .treat_th = -1 };
int tst_kind = -1, tst_two = -2, tst_gait = -1;          /* the test page's pick for the next visit (none: chance) */
static long long ambient_due(struct scene *s) { return fun.ambient ? s->now + 66 : 0; }   /* about 15 a second */
void mood(struct scene *s, int m, long long ms)
{
    fun.mood = m; fun.mood_at = s->now; fun.until = s->now + ms;
}
/* a tap on the face: a smile, a giggle after four quick ones, dizzy after nine, and dizzy for as long as the taps go on */
static int dizzy_more(struct scene *s)                         /* dizzy now: another tap keeps it spinning */
{
    if (fun.mood != F_DIZZY || s->now >= fun.until) return 0;
    fun.until = s->now + 2600;
    return 1;
}
static void tapped(struct scene *s)
{
    if (dizzy_more(s)) return;
    memmove(fun.taps + 1, fun.taps, sizeof fun.taps - sizeof fun.taps[0]);
    fun.taps[0] = s->now; if (fun.ntap < 10) fun.ntap++;
    int quick = 0, recent = 0;
    for (int i = 0; i < fun.ntap; i++) { if (s->now - fun.taps[i] < 4000) quick++; if (s->now - fun.taps[i] < 2500) recent++; }
    int jab = fun.ntap >= 3 && s->now - fun.taps[2] < 650;      /* three in a blink: jabbed, not played with */
    int gentle = fun.ntap == 1 || s->now - fun.taps[1] > 1800;  /* one on its own, slowly */
    if (quick >= 9) { mood(s, F_DIZZY, 2600); fun.ntap = 0; }
    else if (jab && fun.mood != F_GRUMPY) mood(s, F_GRUMPY, 1900);   /* startled, then a cross little squint */
    else if (fun.mood == F_GRUMPY && s->now < fun.until) fun.until = s->now + 1200;
    else if (recent >= 4) mood(s, F_GIGGLE, 1600);
    else if (gentle) mood(s, F_CONTENT, 1500);                  /* a gentle tap: content, eyes shut happy */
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

#define BREATH_MS 4200.0f                                       /* asleep: one breath, in then a snore out */
static float sleep_breath(struct scene *s) { return sinf((float)s->now / BREATH_MS * 6.2832f); }
static void z_letter(struct scene *s, float x, float y, float sz, uint32_t rgb, int a)   /* a "z" of strokes: any size, no text to render */
{
    float t = 0.16f * sz;
    d_seg(s, x - sz / 2, y - sz / 2, x + sz / 2, y - sz / 2, t, rgb, a);
    d_seg(s, x + sz / 2, y - sz / 2, x - sz / 2, y + sz / 2, t, rgb, a);
    d_seg(s, x - sz / 2, y + sz / 2, x + sz / 2, y + sz / 2, t, rgb, a);
}
/* the face's own play on top: a mouth, words, the game, the treat */
static void play(struct scene *s, int th, int fm, int sleepy, int bedtime, float cx, float cy, uint32_t c)
{
    float w = s->w, h = s->h, my = 0.70f * h, tt = (float)(s->now - fun.mood_at);
    ids(450, 520);
    switch (fm) {
    case F_SMILE: case F_WINK_L: case F_WINK_R: case F_HEARTS: case F_WAKE: case F_CONTENT:
        d_arc(s, cx, my - 0.06f * h, 0.05f * w, 0.012f * w, 0.55f, 2.6f, c, 255);
        break;
    case F_WAVE:                                                /* a big smile and rosy cheeks for her */
        open_mouth(s, cx, my - 0.02f * h, 0.045f * w, 1, c);
        d_dot(s, cx - 0.12f * w, my - 0.06f * h, 0.026f * h, 0xFF7C96, 150);
        d_dot(s, cx + 0.12f * w, my - 0.06f * h, 0.026f * h, 0xFF7C96, 150);
        break;
    case F_GRUMPY:                                              /* startled "o", then a pout */
        if (tt < 380) o_mouth(s, cx, my, 0.02f * w, c);
        else d_arc(s, cx, my + 0.03f * h, 0.035f * w, 0.010f * w, 3.85f, 5.57f, c, 255);
        break;
    case F_CHEER: open_mouth(s, cx, my - 0.02f * h, 0.045f * w, 1, c); break;
    case F_GIGGLE: open_mouth(s, cx, my - 0.02f * h - 0.006f * h * fabsf(sinf(tt / 90)), 0.042f * w, 1, c); break;
    case F_TICKLE:
        open_mouth(s, cx, my - 0.03f * h - 0.012f * h * fabsf(sinf(tt / 110)), 0.055f * w, 1, c);
        break;
    case F_DIZZY:
        for (int i = 0; i < 4; i++)
            d_seg(s, cx - 0.06f * w + i * 0.03f * w, my + (i % 2 ? 0.02f : -0.01f) * h, cx - 0.03f * w + i * 0.03f * w, my + (i % 2 ? -0.01f : 0.02f) * h, 0.009f * w, c, 255);
        break;
    case F_SURPRISE: case F_CROSS:
        o_mouth(s, cx, my, 0.022f * w, c);
        break;
    case F_SNEEZE:
        if (tt < 700) { o_mouth(s, cx, my, 0.012f * w + 0.006f * w * tt / 700, c); }
        else if (tt < 1150) {
            open_mouth(s, cx, my - 0.03f * h, 0.05f * w, 0, c);
            for (int i = 0; i < 8; i++) {                   /* the sneeze, sparkling out */
                float a = 0.4f + i * 0.33f, d = (tt - 700) / 450 * 0.25f * h;
                d_dot(s, cx + d * cosf(a + 1.6f) * 1.6f, cy + 0.14f * h + d * sinf(a), 0.008f * h, 0xCFE3F5, 255);
            }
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
        break;
    }
    case F_NOD: case F_STRETCH: case F_YAWN: {
        float q = fm == F_NOD ? 0 : fm == F_YAWN ? sinf(clampf(tt / 2400, 0, 1) * 3.1416f) : tt < 1400 ? sinf(tt / 1400 * 3.1416f) : 0;
        if (q > 0.12f) o_mouth(s, cx, my - 0.01f * h, 0.010f * w + 0.03f * w * q, c);    /* a yawn: wide open and closing */
        else if (fm != F_YAWN) d_arc(s, cx, my - 0.06f * h, 0.05f * w, 0.012f * w, 0.55f, 2.6f, c, 255);
        break;
    }
    case F_FULL:                                                /* full: lips pressed, cheeks puffed */
        d_rect(s, cx - 0.022f * w, my - 0.005f * h, cx + 0.022f * w, my + 0.005f * h, 0.005f * h, c, 255);
        d_dot(s, cx - 0.085f * w, my - 0.035f * h, 0.024f * h, 0xFF7C96, 150);
        d_dot(s, cx + 0.085f * w, my - 0.035f * h, 0.024f * h, 0xFF7C96, 150);
        break;
    case F_BURP: {                                              /* a pop, and a bubble floating off */
        float q = clampf(tt / 250, 0, 1), b = clampf(tt / 1100, 0, 1);
        o_mouth(s, cx, my - 0.01f * h, (0.01f + 0.014f * q * (1 - b)) * w, c);
        d_arc(s, cx + 0.05f * w + 0.03f * w * b, my - 0.05f * h - 0.22f * h * b, 0.02f * h * (0.6f + b), 0.004f * h, 0, 6.2832f, 0xBFE6FF, (int)(255 * (1 - b)));
        break;
    }
    case F_WHISTLE:                                             /* a little "o", notes floating up from it */
        o_mouth(s, cx + 0.008f * w, my, 0.010f * w, c);
        for (int i = 0; i < 3; i++) {
            float q = fmodf(tt / 1500 + i / 3.0f, 1), x = cx + 0.04f * w + q * 0.17f * w, y = my - 0.03f * h - q * 0.28f * h + 0.02f * h * sinf(q * 9);
            int a = (int)(255 * (q < 0.15f ? q / 0.15f : 1 - (q - 0.15f) / 0.85f));
            d_dot(s, x, y, 0.014f * h, 0xF6D58E, a);
            d_seg(s, x + 0.012f * h, y, x + 0.012f * h, y - 0.055f * h, 0.006f * h, 0xF6D58E, a);
            d_seg(s, x + 0.012f * h, y - 0.055f * h, x + 0.032f * h, y - 0.035f * h, 0.006f * h, 0xF6D58E, a);
        }
        break;
    case F_DOZE: if (tt >= 2400) o_mouth(s, cx, my, 0.018f * w, c); break;
    default: break;
    }
    if (hungry(bedtime) && fm == F_NONE && !fun.pw_on && !sleepy && !fun.game_at && s->now % 7000 < 900) {   /* hungry: licking its lips */
        float q = (float)(s->now % 7000) / 900;
        d_rect(s, cx - 0.03f * w, my - 0.005f * h, cx + 0.03f * w, my + 0.005f * h, 0.005f * h, c, 255);
        d_dot(s, cx + 0.02f * w * sinf(q * 6.2832f), my + 0.012f * h, 0.014f * h, 0xFF7C96, 255);
    }
    if (fun.pw_on && fm == F_NONE && !sleepy)                  /* a princess passing: a round "ooooh" mouth */
        o_mouth(s, cx, my, 0.026f * w, c);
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
    }
    if (fun.game_at || s->now < fun.end_until) {               /* what was caught: a star each, along the top right (no words) */
        ids(560, 600);
        int n = fun.score < 20 ? fun.score : 20;
        float pop = fun.game_at ? 1 : 1 + 0.25f * fabsf(sinf((s->now - fun.end_until) / 150.0f));   /* the game over: they twinkle */
        for (int i = 0; i < n; i++)
            sparkle(s, w - U(30) - (i % 10) * 0.045f * h, (0.06f + 0.07f * (i / 10)) * h, 0.022f * h * pop, 0xFFD23F);
    }
    if (fun.treat_th != th || (fun.need_pick && s->now >= fun.treat_back)) {   /* a treat for the day, a new one once eaten */
        const unsigned char *l; int n = treat_set(th, &l), k = l[(int)(frand(s) * n) % n];
        if (n > 1 && k == fun.treat_kind) k = l[(k == l[0]) ? 1 : 0];
        fun.treat_kind = k; fun.treat_th = th; fun.need_pick = 0;
        if (fav_treat(k) && s->now >= fun.until && !bedtime) mood(s, F_CHEER, 1200);   /* its favourite: a happy wiggle */
    }
    ids(520, 560);
    if (!bedtime && !fun.game_at) {                             /* the tummy: four hearts down the top left, the top one first to go */
        int n = (int)ceilf(fun.full * 4 - 0.01f);
        float pulse = s->now < fun.meter_until ? 1 + 0.15f * fabsf(sinf((s->now - fun.meter_until) / 160.0f)) : 1;   /* just fed: they beat */
        for (int i = 0; i < 4; i++) {
            int lit = 3 - i < n;
            heart(s, 0.035f * w, (0.09f + 0.075f * i) * h, 0.022f * h * (lit ? pulse : 1), lit ? 0xFF6F91 : 0x3A3F48);
        }
    }
    if (!fun.treat_held && treat_out(s, bedtime) && fav_treat(fun.treat_kind)) {   /* the favourite: twinkling */
        float tw = 0.6f + 0.4f * fabsf(sinf(s->now / 500.0f));
        sparkle(s, 0.64f * w + 0.06f * h, 0.82f * h, 0.014f * h * tw, 0xFFE082);
        sparkle(s, 0.64f * w - 0.055f * h, 0.9f * h, 0.011f * h * (1.6f - tw), 0xFFE082);
    }
    ids(660, 720);
    if (fun.treat_held) treat(s, fun.treat_kind, fun.tx, fun.ty);
    else if (treat_out(s, bedtime)) {                       /* popping up from below the screen's edge, then bobbing */
        float q = clampf((s->now - fun.shown_at) / 350.0f, 0, 1), ty = 0.87f * h + (1 - q) * (1 - q) * 0.2f * h;
        treat(s, fun.treat_kind, 0.64f * w, ty - 0.008f * h * fabsf(sinf(s->now / 400.0f)));
    }
    if (sleepy) {                                           /* asleep: a snore with every breath, z's drifting up from it */
        float p = fmodf((float)s->now, BREATH_MS) / BREATH_MS, out = p < 0.45f ? 0 : sinf((p - 0.45f) / 0.55f * 3.1416f);
        float r = 0.010f * w + 0.016f * w * out * (1 + 0.12f * sinf(s->now / 30.0f));   /* the rattle as it opens */
        float y = my + sleep_breath(s) * 0.008f * h;
        if (out > 0.05f) o_mouth(s, cx, y, r, gfx_scale(c, 0.9f));
        else d_rect(s, cx - 0.012f * w, y - 0.004f * h, cx + 0.012f * w, y + 0.004f * h, 0.004f * h, gfx_scale(c, 0.9f), 255);
        for (int i = 0; i < 3; i++) {                       /* three z's, each its own way up, growing and fading */
            float q = fmodf(p + i / 3.0f, 1), sz = (0.025f + 0.035f * q) * h;
            z_letter(s, cx + 0.07f * w + q * 0.36f * w, y - 0.03f * h - q * 0.40f * h, sz, gfx_scale(DIM, 0.9f), (int)(255 * (q < 0.15f ? q / 0.15f : 1 - (q - 0.15f) / 0.85f)));
        }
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
    moving |= princess_update(s, idle && !fun.game_at);         /* a princess visiting, out of the magic door */
    door_update(s, idle && !bedtime && !fun.game_at);
    if (fun.door_open_at || (fun.door_side && s->now - fun.door_at < 600)) moving = 1;
    persona(s, m, &now_tm, bedtime, sleepy);
    int fm = idle && s->now < fun.until ? fun.mood : F_NONE, hearts = fm == F_HEARTS;
    if (fm != F_NONE || fun.pw_on) sleepy = 0;                  /* woken by a finger, awake to watch her pass */
    switch (m) {
    case M_LISTEN: ew = 1.06f; lh = rh = 1.1f + 0.15f * lv; col = CYAN; break;
    case M_THINK:
        lh = 0.72f; gx = 0.035f + 0.03f * sinf(t * 6.2832f / 1600); gy = -0.07f; col = 0x8FDCFF; moving = 1;
        if (s->now - fun.m_at > 2500) { lh = 0.5f; rh = 0.85f; sepk = 0.93f; gy = -0.09f; }   /* a long one: "hmm", one eye narrowed */
        break;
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
    if (sleepy) { lh = rh = 0.07f; gy = 0.04f; col = 0xC7D3F0; k = 0.7f; blinks = 0; }   /* asleep: eyes shut, low (drawn as lids) */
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
    case F_WAVE: case F_CONTENT: gy = -0.02f - (fm == F_WAVE ? 0.015f * fabsf(sinf(tt / 220)) : 0); moving = 1; break;   /* (eyes: happy arcs) */
    case F_GRUMPY:
        if (tt < 380) { ew = 1.15f; lh = rh = 1.25f; }          /* startled */
        else { lh = rh = 0.42f; gy = 0.02f; }                   /* then cross: narrowed, the brows down (drawn below) */
        moving = 1;
        break;
    case F_FULL: lh = rh = 0.12f; gx = -0.09f + 0.015f * sinf(tt / 70); gy = 0.01f; moving = 1; break;   /* full: turns away from it */
    case F_BURP: lh = rh = 0.45f; gy = -0.025f * sinf(clampf(tt / 300, 0, 1) * 3.1416f); moving = 1; break;
    case F_STRETCH:
        if (tt < 1400) { float q = sinf(tt / 1400 * 3.1416f); lh = rh = 1 - 0.85f * q; ew = 1 + 0.2f * q; gy = -0.04f * q; }
        else if (tt < 2200) { lh = rh = 1.2f; ew = 1.08f; }
        else { lh = rh = 0.5f; gy = -0.02f; }
        moving = 1;
        break;
    case F_YAWN: { float q = sinf(clampf(tt / 2400, 0, 1) * 3.1416f); lh = rh = 1 - 0.8f * q; gy = -0.03f * q; moving = 1; break; }
    case F_NOD: lh = rh = 0.6f; gy = 0.05f * fabsf(sinf(tt * 3.1416f / 450)); moving = 1; break;
    case F_LOOK: gx = 0.1f * sinf(tt / 3000 * 6.2832f); gy = -0.03f; moving = 1; break;
    case F_WHISTLE: lh = rh = 0.7f; gy = -0.04f; gx = 0.03f * sinf(tt / 400); moving = 1; break;
    case F_DOZE:
        if (tt < 2400) { float q = tt / 2400; lh = rh = 1 - 0.93f * q * q; gy = 0.04f * q; }
        else { lh = rh = 1.25f; ew = 1.12f; }                   /* nodding off, then awake with a start */
        moving = 1;
        break;
    default: break;
    }
    int mins = now_tm.tm_hour * 60 + now_tm.tm_min;
    if (idle && !bedtime && fm == F_NONE && mins >= 19 * 60 + 15) {   /* evening: the lids heavier towards bedtime */
        float q = clampf((mins - (19 * 60 + 15)) / 45.0f, 0, 1);
        lh *= 1 - 0.35f * q; rh *= 1 - 0.35f * q; k *= 1 - 0.12f * q;
    }
    /* the time of day: bright-eyed in the morning, a lull after lunch (slower blinks, the lids a little low) */
    int morning = idle && !bedtime && mins >= 6 * 60 + 30 && mins < 10 * 60, lull = idle && !bedtime && mins >= 13 * 60 + 30 && mins < 15 * 60 + 30;
    if (fm == F_NONE && morning) { ew *= 1.04f; lh *= 1.06f; rh *= 1.06f; }
    if (fm == F_NONE && lull) { lh *= 0.82f; rh *= 0.82f; gy += 0.01f; }
    int held = fm == F_WAVE || fm == F_CONTENT || fm == F_GRUMPY || fm == F_TICKLE || fm == F_DIZZY || fm == F_CROSS || fm == F_SNEEZE || fm == F_FULL || fm == F_LOOK || fm == F_DOZE ||
               fm == F_YAWN || fm == F_STRETCH || fm == F_NOD;
    if (fun.follow && idle && !held) {                          /* a finger (or the treat in it): the eyes follow */
        gx = clampf((fun.fx - w / 2) / w * 0.3f, -0.11f, 0.11f); gy = clampf((fun.fy - 0.43f * h) / h * 0.3f, -0.07f, 0.07f);
    }
    int groove = idle && !sleepy && s->music && s->mstate == 1 && fm == F_NONE && !fun.follow && !fun.pw_on;
    if (groove) {                                               /* music playing: the eyes bop to it (no beat from hassmic: 120 a minute) */
        float b = t * 3.1416f / 500;
        gy = -0.045f * fabsf(sinf(b)); gx = 0.03f * sinf(b / 2);
        moving = 1;
    }
    if ((m == M_IDLE || m == M_SETUP) && !fun.follow && !held && !sleepy && !groove) {   /* glancing about now and then (not asleep) */
        if (s->now >= s->face.sacc_at) {
            int centre = frand(s) < 0.35f;
            s->face.sgx = centre ? 0 : (frand(s) - 0.5f) * 0.14f; s->face.sgy = centre ? 0 : (frand(s) - 0.5f) * 0.1f;
            if (idle && hungry(bedtime) && frand(s) < 0.55f) { s->face.sgx = 0.07f; s->face.sgy = 0.06f; }   /* hungry: eyeing the treat */
            s->face.sacc_at = s->now + (m == M_SETUP ? 900 : 1800) + (long long)(frand(s) * (m == M_SETUP ? 1200 : 4200));
        }
        gx += s->face.sgx; gy += s->face.sgy;
    }
    if (fun.pw_on && idle && !held && !fun.follow) {            /* a princess passing: wide eyes follow her, an "ooooh" */
        gx = clampf((fun.pw_x - 0.5f) * 0.3f, -0.11f, 0.11f); gy = 0.06f;
        if (fm == F_NONE) { ew = 1.15f; lh = rh = 0.5f; }
        moving = 1;
    }
    if (!idle && s->face.poke_at && s->now - s->face.poke_at < POKE_MS) { /* touched: a squinting smile towards the finger */
        lh = rh = 0.5f; gy -= 0.02f; gx = s->face.pokex; moving = 1;
    }
    /* woken at night (a tap, a princess, a question): still drowsy, whatever the face does: the lids heavy, eyes low,
     * dimmer (Alexa's colours kept, so listening still shows), the night colour when only playing */
    int drowsy = bedtime && !sleepy && !hearts && m != M_MUTE && m != M_DND && m != M_ERROR;
    if (drowsy) {
        lh = fminf(lh, 0.26f); rh = fminf(rh, 0.26f); ew = fminf(ew, 1); gy = fmaxf(gy, 0) + 0.03f; k = fminf(k, 0.8f);
        if (idle) col = 0xC7D3F0;
    }
    float bl = 1;
    if (blinks && fm != F_WINK_L && fm != F_WINK_R && fm != F_SNEEZE && fm != F_TICKLE && fm != F_FULL && fm != F_YAWN && fm != F_DOZE && fm != F_STRETCH) {
        int shut = lull ? 130 : 70, open = lull ? 220 : 110;     /* (the lull: slow, heavy blinks; mornings: quick ones, more often) */
        if (s->now >= s->face.blink_at + shut + open)
            s->face.blink_at = s->now + (morning ? 1800 : lull ? 3500 : 2500) + (long long)(frand(s) * (morning ? 2500 : 4000));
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
    if (deco && !bedtime) {                                     /* behind the eyes (at night: none of it, even woken) */
        ids(100, 200); if (!fun.game_at) particles(s, th);
        ids(200, 420); decor(s, th, week, left);
    }
    float EW = 0.135f * w, EH = 0.38f * h, cy = 0.43f * h + f->gy.v * h, sep = 0.165f * w * fun.sep, cx = w / 2 + f->gx.v * w;
    for (int e = 0; e < 2; e++) {
        float ex = cx + (e ? sep : -sep), ww = EW * f->ew.v, hh = fmaxf(EH * (e ? f->rh.v : f->lh.v), 0.025f * h);
        if (sleepy) {                   /* asleep: shut lids, curved down, rising and falling with the breath */
            float r = 0.42f * EW, ly = cy - 0.55f * r + sleep_breath(s) * 0.008f * h;
            ids(640 + 4 * e, 644 + 4 * e);
            d_arc(s, ex, ly, r, 0.03f * h, 0.45f, 2.69f, c, 255);
            continue;
        }
        if ((fm == F_WAVE || fm == F_CONTENT) && idle) {   /* happy: shut in upturned arcs */
            float r = 0.40f * EW;
            ids(640 + 4 * e, 644 + 4 * e);
            d_arc(s, ex, cy + 0.35f * r, r, 0.032f * h, 3.75f, 5.67f, c, 255);
            continue;
        }
        if (hearts) {                   /* loved: heart eyes, beating */
            ids(640 + 4 * e, 644 + 4 * e);
            heart(s, ex, cy, 0.55f * EW * (1 + 0.08f * sinf((s->now - fun.mood_at) / 110.0f)), 0xFF4F81);
            continue;
        }
        rrect(s, ID_FACE + 1 + e, ex - ww / 2, cy - hh / 2, ex + ww / 2, cy + hh / 2, fminf(0.4f * EW, hh / 2), c, 255);
        if (fm == F_GRUMPY && idle && s->now - fun.mood_at >= 380) {   /* cross: the inner corners cut by a frown */
            float in = e ? -1 : 1, x0 = ex - in * (ww / 2 + 2), x1 = ex + in * (ww / 2 + 2), y0 = cy - hh / 2 - 2;
            ids(640 + 4 * e, 644 + 4 * e);
            d_tri(s, x0, y0, x1, y0, x1, cy - hh / 2 + 0.7f * hh, 0x000000, 255);
        }
    }
    if (f->ma.v > 0.01f) {
        float mw = 0.09f * w * f->mw.v, mh = fmaxf(0.012f * h, 0.11f * h * f->mh.v), my = 0.76f * h + f->gy.v * h;
        rrect(s, ID_FACE + 3, cx - mw / 2, my - mh / 2, cx + mw / 2, my + mh / 2, mh / 2, c, (int)(255 * clampf(f->ma.v, 0, 1)));
    }
    if (deco && !bedtime) { ids(420, 450); wear(s, th, cx, cy, sep, cy - EH / 2); }   /* asleep: no hat */
    if (idle) {
        play(s, th, fm, sleepy, bedtime, cx, cy, c);
        if (s->now < fun.end_until || fun.treat_held || s->now - fun.shown_at < 400) moving = 1;
        /* play: the whole screen follows a finger and is tickled; above the eyes hello and the game; the
         * eyes wink; the treat goes in the mouth */
        hit_drag(s, 0, U(40), w, h, A_FUN, 0);
        hit(s, cx - 0.25f * w, U(40), cx + 0.25f * w, cy - EH / 2, A_FUN, 1);
        hit_drag(s, cx - sep - EW / 2, cy - EH / 2, cx - sep + EW / 2, cy + EH / 2, A_POKE, 0);
        hit_drag(s, cx + sep - EW / 2, cy - EH / 2, cx + sep + EW / 2, cy + EH / 2, A_POKE, 1);
        if (!bedtime && !fun.game_at) hit(s, 0, U(40), 0.08f * w, 0.36f * h, A_FUN, 3);   /* the hearts: a snack, please */
        if (treat_out(s, bedtime)) {                            /* (bedtime: no treat out) */
            float tx = fun.treat_held ? fun.tx : 0.64f * w, ty = fun.treat_held ? fun.ty : 0.87f * h;
            hit_free(s, tx - 0.08f * h, ty - 0.09f * h, tx + 0.08f * h, ty + 0.09f * h, A_FUN, 2);
        }
    } else hit(s, cx - sep - EW, cy - EH, cx + sep + EW, cy + EH, A_POKE, 0);
    fun.ambient = (deco && th != T_NONE && !bedtime) || sleepy || fun.door_side;   /* (the door: twinkling) */   /* asleep: the breath, at the decorations' pace */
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
    if (m == M_IDLE) door_draw(s);                             /* the magic door, at the foot of the screen */
    princess_draw(s);                                          /* in front of the clock and the rest, walking past */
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
        int back = coming_back(s, ev);
        if (arg == 1) {                                     /* above the eyes: hello and the catch game */
            if (ev != EV_TAP && ev != EV_LONG) return 0;
            if (game_on(s) && catch_at(s, px, py)) {}
            else if (game_on(s)) tapped(s);
            else { mood(s, F_SURPRISE, 1000); game_start(s); }
        } else if (arg == 3) {                              /* the hearts: out comes a snack for a while (full: it shakes its head) */
            if (ev != EV_TAP && ev != EV_DROP) return 0;
            if (fun.full >= 0.9f) { mood(s, F_FULL, 1500); fun.meter_until = s->now + 2000; fun.offer_until = 0; }
            else { fun.offer_until = s->now + 15000; if (s->now < fun.treat_back) fun.treat_back = s->now; }
        } else if (arg == 2) {                              /* the treat: to the mouth, eaten; let go elsewhere, back */
            if (ev == EV_DRAG) {
                if (s->dragging) { fun.treat_held = 1; fun.tx = px; fun.ty = py; fun.follow = 1; fun.fx = px; fun.fy = py; }
            } else if (ev == EV_DROP) {
                if (fun.treat_held) {
                    if (fabsf(px - s->w / 2.0f) < 0.14f * s->w && fabsf(py - 0.7f * s->h) < 0.2f * s->h) {
                        if (fun.full >= 0.9f) { mood(s, F_FULL, 1700); fun.meter_until = s->now + 2500; }   /* full: no thanks, back it goes */
                        else { mood(s, F_MUNCH, 2400); fun.treat_back = s->now + 4000; fun.need_pick = 1; feed(s, fun.treat_kind); fun.offer_until = 0; }
                    }
                    fun.treat_held = 0; fun.follow = 0;
                } else mood(s, F_SURPRISE, 800);
            } else return 0;
        } else if (ev == EV_DRAG) {                         /* the screen: the eyes follow the finger; back and forth tickles */
            if (s->dragging) rub(s, px, py);
        } else if (ev == EV_DROP) {
            if (fun.follow) fun.follow = 0;
            else if (!(game_on(s) && catch_at(s, px, py))) {
                if (fun.door_side && fabsf(px - door_x(s)) < 0.06f * s->w && py > 0.76f * s->h) door_tap(s);   /* the magic door */
                else { tapped(s); if (night && fun.mood == F_SMILE) mood(s, F_WAKE, 2500); }
            }
        } else if (ev == EV_TAP) {                              /* a plain tap: the magic door, or the face */
            if (fun.door_side && fabsf(px - door_x(s)) < 0.06f * s->w && py > 0.76f * s->h) door_tap(s);
            else if (!(game_on(s) && catch_at(s, px, py))) tapped(s);
        } else return 0;
        if (back) welcome(s);                                   /* away a while: a hello */
        scene_active(s, "the face played with");
        return 1;
    }
    if (a == A_POKE && face_mode(s) == M_IDLE) {            /* an eye: tapped, a wink; held, heart eyes; rubbed, tickled */
        float px = (float)s->x, py = (float)s->y;
        int back = coming_back(s, ev);
        if (ev == EV_LONG) { fun.held_long = 1; mood(s, F_HEARTS, 2500); }
        else if (ev == EV_DRAG) { if (s->dragging) rub(s, px, py); }
        else if (ev == EV_DROP) {
            if (fun.held_long) fun.held_long = 0;
            else if (fun.follow) fun.follow = 0;
            else if (!(game_on(s) && catch_at(s, px, py))) { tapped(s); if (fun.mood == F_SMILE) mood(s, arg ? F_WINK_R : F_WINK_L, 450); }
        } else return 0;
        if (back) welcome(s);                                   /* away a while: a hello */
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
