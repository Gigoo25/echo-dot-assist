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
/* the music's bar on the face: a toast, as a games console's notification: the cover pops up alone as a round badge,
 * the bar rolls out of it sideways with the title, stays, rolls back into the badge, and the badge drops away.  Up when a
 * track starts or changes or is paused or played, gone TOAST_MS later; a tap on the clock at the foot brings it back.
 * It stood there for good and hid the treat */
#define TOAST_MS 6000
#define T_RISE 320.0f                                           /* the badge popping up */
#define T_ROLL 420.0f                                           /* the bar rolling out (and back in) */
#define T_DROP 280.0f                                           /* the badge dropping away */
#define T_IN (T_RISE + T_ROLL)
static long long toast_at = -1;
static char toast_title[192]; static int toast_state = -1;
static int player_up(struct scene *s) { return s->music && (s->title[0] || s->mstate); }
static void toast_watch(struct scene *s)                       /* a new track, or play/pause: up it comes */
{
    if (!player_up(s)) { toast_state = -1; toast_title[0] = 0; return; }
    if (s->mstate != toast_state || strcmp(s->title, toast_title)) {
        long long was = toast_at >= 0 ? s->now - toast_at : -1;
        toast_state = s->mstate; snprintf(toast_title, sizeof toast_title, "%s", s->title);
        if (was < 0 || was >= TOAST_MS) toast_at = s->now;     /* gone: up it comes */
        else if (was > T_IN) toast_at = s->now - (long long)T_IN;   /* out already: it stays, its time again, no roll */
        /* (still coming up: left alone; a title and its play state come a moment apart) */
    }
}
static float ease_out(float q) { q = clampf(q, 0, 1); return 1 - (1 - q) * (1 - q) * (1 - q); }
static float ease_back(float q)                                /* overshoots a little and settles: the badge's pop */
{
    q = clampf(q, 0, 1); float c = 1.7f, p = q - 1;
    return 1 + (c + 1) * p * p * p + c * p * p;
}
static int toast_anim(struct scene *s, float *rise, float *roll)   /* 0: not shown; rise 0 below .. 1 up, roll 0 badge .. 1 bar */
{
    *rise = *roll = 0;
    if (!player_up(s) || toast_at < 0) return 0;
    float t = (float)(s->now - toast_at);
    if (t < 0 || t >= TOAST_MS) return 0;
    float out = TOAST_MS - T_DROP - T_ROLL;                     /* when it begins to roll back */
    *rise = t < T_RISE ? ease_back(t / T_RISE) : t > TOAST_MS - T_DROP ? 1 - ease_out((t - (TOAST_MS - T_DROP)) / T_DROP) : 1;
    *roll = t < T_RISE ? 0 : t < T_IN ? ease_out((t - T_RISE) / T_ROLL) : t > out ? 1 - ease_out((t - out) / T_ROLL) : 1;
    return 1;
}
static long long toast_due(struct scene *s)                    /* moving: every frame; out: until it rolls back */
{
    if (!player_up(s) || toast_at < 0) return 0;
    long long t = s->now - toast_at;
    if (t < 0 || t >= TOAST_MS) return 0;
    long long back = TOAST_MS - (long long)(T_DROP + T_ROLL);
    if (t < (long long)T_IN || t >= back) return s->now + 16;
    return toast_at + back;
}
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
        if (waits(m)) soon(&due, toast_due(s), s->now);         /* the music's toast, sliding */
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
void face_tm(struct tm *tm)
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
    if (m == F_MUNCH || m == F_PET || m == F_JOY || m == F_GIGGLE || m == F_HEARTS || m == F_CHEER)
        fun.warm_until = s->now + 45000;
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
    static long long cross_at = -100000;                        /* (cross at most once in 20 s: a child's quick taps are play) */
    int jab = fun.ntap >= 5 && s->now - fun.taps[4] < 900 && s->now - cross_at > 20000;   /* five in a blink: jabbed, not played with */
    int gentle = fun.ntap == 1 || s->now - fun.taps[1] > 1800;  /* one on its own, slowly */
    if (quick >= 9) { mood(s, F_DIZZY, 2600); fun.ntap = 0; }
    else if (jab && fun.mood != F_GRUMPY) { mood(s, F_GRUMPY, 1600); cross_at = s->now; }   /* startled, then a cross little squint */
    else if (fun.mood == F_GRUMPY && s->now < fun.until) return;   /* (more taps: it lets it pass, no longer cross for it) */
    else if (recent >= 4) mood(s, F_GIGGLE, 1600);
    else if (gentle) mood(s, F_CONTENT, 1500);                  /* a gentle tap: content, eyes shut happy */
    else mood(s, F_SMILE, 900);
}
/* tapped at night: stirred, not played with.  Asleep it wakes groggy; tapped again it yawns; again, it dozes back off.
 * Never cross at night */
static void stirred(struct scene *s)
{
    int was = s->now < fun.until ? fun.mood : F_NONE;
    if (was == F_YAWN || was == F_DOZE) mood(s, F_DOZE, 1800);
    else if (was == F_WAKE) mood(s, F_YAWN, 2400);
    else mood(s, F_WAKE, 2500);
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
/* a stroke above the eyes: slow, it is petted (leans into the finger, purrs hearts); quick back and forth, tickled */
static void pet_stroke(struct scene *s, float px, float py)
{
    if (!fun.petting) { fun.petting = 1; fun.pet_dist = 0; fun.pet_x = px; fun.pet_y = py; }
    rub(s, px, py);
    float d = hypotf(px - fun.pet_x, py - fun.pet_y);
    fun.pet_x = px; fun.pet_y = py;
    if (fun.mood == F_TICKLE && s->now < fun.until) return;
    fun.pet_dist += d;
    if (fun.pet_dist < 0.12f * s->w) return;
    if (fun.mood == F_PET && s->now < fun.until) fun.until = s->now + 1500;
    else {
        mood(s, F_PET, 1500);
        if (s->now - fun.pet_happy_at > 30000) { happy_add(s, 0.05f); fun.pet_happy_at = s->now; }
    }
    if (s->now - fun.pet_heart_at > 450) { care_puff(s, px, py - 0.03f * s->h, 1); fun.pet_heart_at = s->now; }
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
    fun.game_at = s->now; fun.score = fun.stars = 0; fun.end_until = 0;
    for (int i = 0; i < NGAME; i++) game_spawn(s, i, 1);
}
static float item_x(struct scene *s, int i) { return (fun.item[i].x + 0.02f * sinf(s->now / 500.0f + fun.item[i].ph)) * s->w; }
static int catch_at(struct scene *s, float px, float py)   /* a falling one under the finger: caught */
{
    float r = 0.11f * s->h;
    for (int i = 0; i < NGAME; i++) {
        if (!fun.item[i].alive) continue;
        float dx = px - item_x(s, i), dy = py - fun.item[i].y * s->h;
        if (dx * dx + dy * dy < r * r) {
            fun.item[i].alive = 0; fun.item[i].pop_at = s->now; fun.score++;
            if (i < STAR_GOAL && fun.stars < STAR_GOAL && ++fun.stars == STAR_GOAL) {
                happy_add(s, 0.1f);
                mood(s, F_HEARTS, 1500);
            } else mood(s, F_SMILE, 600);
            return 1;
        }
    }
    return 0;
}

/* a zigzag line as one stroke: segments with a round dot at every joint and end, so no gaps open at the corners */
static void zigzag(struct scene *s, float x0, float y, float step, float up, float dn, int n, float wd, uint32_t c)
{
    float px = x0, py = y + dn;
    for (int i = 0; i < n; i++) {
        float nx = px + step, ny = y + (i % 2 ? dn : up);
        d_seg(s, px, py, nx, ny, wd, c, 255);
        d_dot(s, px, py, wd / 2, c, 255);
        px = nx; py = ny;
    }
    d_dot(s, px, py, wd / 2, c, 255);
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
static float sleep_phase(struct scene *s) { return (s->now % (long long)BREATH_MS) / BREATH_MS; }
static float sleep_breath(struct scene *s) { return sinf(sleep_phase(s) * 6.2832f); }
static void z_letter(struct scene *s, float x, float y, float sz, uint32_t rgb, int a)   /* a "z" of strokes: any size, no text to render */
{
    float t = 0.16f * sz;
    d_seg(s, x - sz / 2, y - sz / 2, x + sz / 2, y - sz / 2, t, rgb, a);
    d_seg(s, x + sz / 2, y - sz / 2, x - sz / 2, y + sz / 2, t, rgb, a);
    d_seg(s, x - sz / 2, y + sz / 2, x + sz / 2, y + sz / 2, t, rgb, a);
}
/* musical notes floating up from x, y, fading: n at once, drifting right (dir 1) or left */
static void notes(struct scene *s, float x0, float y0, float tt, int n, int dir, uint32_t rgb)
{
    float w = s->w, h = s->h;
    for (int i = 0; i < n; i++) {
        float q = fmodf(tt / 1500 + (float)i / n, 1), x = x0 + dir * q * 0.17f * w, y = y0 - q * 0.28f * h + 0.02f * h * sinf(q * 9);
        int a = (int)(255 * (q < 0.15f ? q / 0.15f : 1 - (q - 0.15f) / 0.85f));
        d_dot(s, x, y, 0.014f * h, rgb, a);
        d_seg(s, x + 0.012f * h, y, x + 0.012f * h, y - 0.055f * h, 0.006f * h, rgb, a);
        d_seg(s, x + 0.012f * h, y - 0.055f * h, x + 0.032f * h, y - 0.035f * h, 0.006f * h, rgb, a);
    }
}
/* the treats' pouch: slides up at the bottom right when there is food for it (hungry, a snack asked for, a treat in
 * hand), a treat popping out of it once it is up; down again once fed */
#define POUCH_MS 400.0f
static int pouch_wanted(struct scene *s, int bedtime)
{
    return fun.treat_held || pouch_item(s, bedtime) != PI_NONE;
}
static void pouch_watch(struct scene *s, int want)
{
    if (want != fun.pouch) {
        float was = clampf((s->now - fun.pouch_at) / POUCH_MS, 0, 1);   /* turned mid-slide: from where it is */
        fun.pouch = want; fun.pouch_at = s->now - (long long)((1 - was) * POUCH_MS);
    }
}
static float pouch_up(struct scene *s)                         /* 0 below the screen .. 1 up */
{
    float q = clampf((s->now - fun.pouch_at) / POUCH_MS, 0, 1);
    q = fun.pouch ? q : 1 - q;
    return 1 - (1 - q) * (1 - q);
}
static float treat_rise(struct scene *s)                       /* 0 inside the pouch .. 1 peeking out */
{
    long long from = fun.shown_at > fun.pouch_at + (long long)POUCH_MS ? fun.shown_at : fun.pouch_at + (long long)POUCH_MS;
    float q = clampf((s->now - from) / 350.0f, 0, 1);
    return 1 - (1 - q) * (1 - q);
}
static float pouch_dy(struct scene *s) { return (1 - pouch_up(s)) * 0.3f * s->h; }
static void pouch(struct scene *s, int open, int part)         /* part 0: the back of its mouth; 1: the bag in front */
{
    float w = s->w, h = s->h, x = POUCH_X * w, y = POUCH_Y * h + pouch_dy(s), bw = 0.085f * h;
    if (part == 0) { if (open) d_rect(s, x - 0.85f * bw, y - 0.035f * h, x + 0.85f * bw, y + 0.01f * h, 0.02f * h, 0x3E2716, 255); return; }
    d_rect(s, x - bw, y - 0.01f * h, x + bw, y + 0.14f * h, 0.045f * h, 0xB5835A, 255);              /* the bag */
    d_rect(s, x - 0.75f * bw, y + 0.105f * h, x + 0.75f * bw, y + 0.135f * h, 0.015f * h, 0x9C6B45, 255);   /* its bottom's shade */
    heart(s, x, y + 0.065f * h, 0.022f * h, 0xFF6F91);                                              /* a heart stitched on */
    if (open) d_rect(s, x - 1.08f * bw, y - 0.02f * h, x + 1.08f * bw, y + 0.015f * h, 0.017f * h, 0xC99A6E, 255);   /* the lip, rolled out */
    else {                                                                                          /* tied shut: neck, ribbon, puff */
        d_rect(s, x - 0.45f * bw, y - 0.05f * h, x + 0.45f * bw, y + 0.005f * h, 0.012f * h, 0xA8774F, 255);
        d_quad(s, x - 0.45f * bw, y - 0.045f * h, x - 0.9f * bw, y - 0.09f * h, x + 0.9f * bw, y - 0.09f * h, x + 0.45f * bw, y - 0.045f * h, 0xC99A6E, 255);
        d_rect(s, x - 0.55f * bw, y - 0.03f * h, x + 0.55f * bw, y - 0.012f * h, 0.008f * h, 0xE05A7A, 255);
        d_dot(s, x + 0.55f * bw, y - 0.021f * h, 0.012f * h, 0xE05A7A, 255);
    }
}
/* a poop: three coils and a tip, popping up as it lands */
static void poo(struct scene *s, float x, float y, float r, long long at)
{
    float q = clampf((s->now - at) / 300.0f, 0, 1), k = q < 1 ? 0.3f + 0.7f * q + 0.25f * sinf(q * 3.1416f) : 1;
    zoom(x, y, k);
    d_rect(s, x - r, y - 0.35f * r, x + r, y + 0.35f * r, 0.35f * r, 0x7B4A2A, 255);
    d_rect(s, x - 0.72f * r, y - 0.85f * r, x + 0.72f * r, y - 0.2f * r, 0.32f * r, 0x8A552F, 255);
    d_rect(s, x - 0.42f * r, y - 1.25f * r, x + 0.42f * r, y - 0.7f * r, 0.27f * r, 0x9A6236, 255);
    d_tri(s, x - 0.15f * r, y - 1.15f * r, x + 0.22f * r, y - 1.15f * r, x + 0.12f * r, y - 1.6f * r, 0x9A6236, 255);
    zoom_off();
}
/* poop bags: a roll in a dispenser at the left, under the hearts, while there is a poop; one is dragged onto a poop */
#define BAGS_X 0.05f
#define BAGS_Y 0.47f
#define BAG_MS 400                                              /* bagged: wrapped and knotted */
/* the trash can: slides up at the bottom left while a bagged poop waits for it; the bags are dragged into it */
#define CAN_X 0.07f
#define CAN_Y 0.80f                                             /* its rim */
#define CAN_MS 400.0f
#define TRASH_MS 450                                            /* a bag dropping in */
static void can_watch(struct scene *s)
{
    int want = fun.carry || fun.lift || (s->now - fun.poo_gone_at < TRASH_MS + 300 && fun.poo_gone_at);
    for (int i = 0; i < NPOO; i++) want |= fun.poo[i].out == 2;
    if (fun.door_side < 0 && fun.door_open_at) want = 0;        /* an open door has its corner, until it goes */
    if (want != fun.can) {
        float was = clampf((s->now - fun.can_at) / CAN_MS, 0, 1);
        fun.can = want; fun.can_at = s->now - (long long)((1 - was) * CAN_MS);
    }
}
static float can_dy(struct scene *s)                           /* how far below its place: 0 up */
{
    float q = clampf((s->now - fun.can_at) / CAN_MS, 0, 1);
    q = fun.can ? q : 1 - q;
    return (1 - q) * (1 - q) * 0.3f * s->h + (1 - q) * 0.05f * s->h;
}
static int can_shown(struct scene *s) { return fun.can || s->now - fun.can_at < (long long)CAN_MS; }
static void trash_can(struct scene *s)                          /* grey, a lid that flips up while a bag comes or drops in */
{
    if (!can_shown(s)) return;
    float w = s->w, h = s->h, x = CAN_X * w, y = CAN_Y * h + can_dy(s), cw = 0.075f * h;
    float nudge = s->now - fun.can_hint_at < 900 ? 0.12f * sinf((s->now - fun.can_hint_at) / 50.0f) * (1 - (s->now - fun.can_hint_at) / 900.0f) : 0;
    int open = fun.carry || fun.lift || s->now - fun.poo_gone_at < TRASH_MS + 150;
    ids(11, 20);
    d_quad(s, x - cw, y, x + cw, y, x + 0.8f * cw, y + 0.19f * h, x - 0.8f * cw, y + 0.19f * h, 0x78909C, 255);   /* the can */
    for (int i = -1; i <= 1; i++) d_seg(s, x + 0.45f * i * cw, y + 0.03f * h, x + 0.38f * i * cw, y + 0.165f * h, 0.012f * h, 0x607D8B, 255);   /* ribs */
    float a = open ? -1.1f : nudge, c = cosf(a), sn = sinf(a), hx = x - 1.05f * cw, hy = y - 0.012f * h;   /* the lid, hinged at the left */
    {
        float lx = hx, ly = hy;
        #define LX(px, py) (lx + (px) * c - (py) * sn)
        #define LY(px, py) (ly + (px) * sn + (py) * c)
        d_quad(s, LX(0, -0.012f * h), LY(0, -0.012f * h), LX(2.1f * cw, -0.012f * h), LY(2.1f * cw, -0.012f * h),
               LX(2.1f * cw, 0.014f * h), LY(2.1f * cw, 0.014f * h), LX(0, 0.014f * h), LY(0, 0.014f * h), 0x90A4AE, 255);
        d_quad(s, LX(0.85f * cw, -0.03f * h), LY(0.85f * cw, -0.03f * h), LX(1.25f * cw, -0.03f * h), LY(1.25f * cw, -0.03f * h),
               LX(1.25f * cw, -0.01f * h), LY(1.25f * cw, -0.01f * h), LX(0.85f * cw, -0.01f * h), LY(0.85f * cw, -0.01f * h), 0x607D8B, 255);   /* its handle */
        #undef LX
        #undef LY
    }
}
static void bag(struct scene *s, float x, float y, float r, float tie)   /* a green bag, its handles knotted as tie goes 0..1 */
{
    float ear = 0.5f * r * (1 - 0.6f * tie);
    d_tri(s, x - 0.75f * r, y - 0.7f * r, x - 0.75f * r + ear, y - 0.7f * r - ear * (1 - tie), x - 0.15f * r * tie, y - 0.75f * r, 0x4CAF50, 255);
    d_tri(s, x + 0.75f * r, y - 0.7f * r, x + 0.75f * r - ear, y - 0.7f * r - ear * (1 - tie), x + 0.15f * r * tie, y - 0.75f * r, 0x4CAF50, 255);
    d_rect(s, x - 0.8f * r, y - 0.8f * r, x + 0.8f * r, y + 0.75f * r, 0.35f * r, 0x66BB6A, 255);
    if (tie > 0.5f) d_dot(s, x, y - 0.9f * r, 0.18f * r, 0x388E3C, 255);   /* the knot */
    d_dot(s, x, y + 0.05f * r, 0.16f * r, 0xC8E6C9, 200);      /* a paw print on it */
    for (int i = -1; i <= 1; i++) d_dot(s, x + 0.2f * i * r, y - 0.2f * r - (i ? 0 : 0.05f * r), 0.07f * r, 0xC8E6C9, 200);
}
static void bags(struct scene *s)                               /* the dispenser, and a bag carried */
{
    float w = s->w, h = s->h, x = BAGS_X * w, y = BAGS_Y * h, r = 0.04f * h;
    trash_can(s);
    ids(648, 660);
    if (poo_count() || fun.bag_held) {
        float nudge = s->now - fun.hint_at < 900 ? 0.15f * sinf((s->now - fun.hint_at) / 50.0f) * (1 - (s->now - fun.hint_at) / 900.0f) : 0;
        float c = cosf(nudge), sn = sinf(nudge);
        /* an upright holder as on a leash: a clip ring on top, a window on the green roll, a bag's tab out of the bottom */
        d_arc(s, RX(0, -1.55f * r), RY(0, -1.55f * r), 0.32f * r, 0.12f * r, 0, 6.2832f, 0x9E9E9E, 255);
        d_quad(s, RX(-0.7f * r, -1.25f * r), RY(-0.7f * r, -1.25f * r), RX(0.7f * r, -1.25f * r), RY(0.7f * r, -1.25f * r),
               RX(0.7f * r, 1.1f * r), RY(0.7f * r, 1.1f * r), RX(-0.7f * r, 1.1f * r), RY(-0.7f * r, 1.1f * r), 0x2E7D32, 255);
        d_dot(s, RX(0, -1.25f * r), RY(0, -1.25f * r), 0.7f * r, 0x2E7D32, 255);
        d_dot(s, RX(0, 1.1f * r), RY(0, 1.1f * r), 0.7f * r, 0x2E7D32, 255);
        d_quad(s, RX(-0.38f * r, -0.8f * r), RY(-0.38f * r, -0.8f * r), RX(0.38f * r, -0.8f * r), RY(0.38f * r, -0.8f * r),
               RX(0.38f * r, 0.6f * r), RY(0.38f * r, 0.6f * r), RX(-0.38f * r, 0.6f * r), RY(-0.38f * r, 0.6f * r), 0x81C784, 255);   /* the roll */
        for (int i = 0; i < 3; i++) d_seg(s, RX(-0.38f * r, (-0.45f + 0.4f * i) * r), RY(-0.38f * r, (-0.45f + 0.4f * i) * r),
                                          RX(0.38f * r, (-0.45f + 0.4f * i) * r), RY(0.38f * r, (-0.45f + 0.4f * i) * r), 0.05f * r, 0x4CAF50, 255);
        if (!fun.bag_held && !fun.armed) {                      /* the tab, flapping a little */
            float f = 0.12f * r * sinf(s->now / 300.0f);
            d_quad(s, RX(-0.35f * r, 1.6f * r), RY(-0.35f * r, 1.6f * r), RX(0.35f * r, 1.6f * r), RY(0.35f * r, 1.6f * r),
                   RX(0.45f * r + f, 2.5f * r), RY(0.45f * r + f, 2.5f * r), RX(-0.45f * r + f, 2.5f * r), RY(-0.45f * r + f, 2.5f * r), 0x81C784, 255);
        }
    }
    ids(21, 30);
    if (fun.armed && !fun.bag_held) bag(s, x, y + 2.6f * r - 0.15f * r * fabsf(sinf(s->now / 250.0f)), 1.1f * r, 0);   /* tapped out: waiting for a poop */
    if (fun.bag_held) bag(s, fun.bx, fun.by, 1.3f * r, 0);
    else if (fun.carry) bag(s, fun.bx, fun.by, 1.35f * 0.045f / 0.04f * r, 1);   /* a bagged poop, on its way to the can */
}
static void poos(struct scene *s)                              /* the poops, their smell, flies on old ones, the last one bagged */
{
    float h = s->h, r = 0.045f * h;
    ids(66, 100);
    for (int i = 0; i < NPOO; i++) {
        if (!fun.poo[i].out || fun.carry == i + 1) continue;
        float x, y; poo_at(s, i, &x, &y);
        if (fun.poo[i].out == 2) {                              /* bagged: wrapped and knotted, waiting for the can (tapped: lifted, bobbing) */
            float lift = fun.lift == i + 1 ? 0.5f * r + 0.25f * r * fabsf(sinf(s->now / 250.0f)) : 0;
            bag(s, x, y - 0.6f * r - lift, 1.35f * r, clampf((s->now - fun.poo[i].at) / (float)BAG_MS, 0, 1));
            continue;
        }
        poo(s, x, y, r, fun.poo[i].at);
        for (int j = 0; j < 2; j++) {                           /* two wavy green lines rising off it */
            float p = fmodf(s->now / 1600.0f + j * 0.5f + i * 0.3f, 1), bx = x + (j ? 0.5f : -0.5f) * r, by = y - 1.7f * r - p * 1.6f * r;
            int a = (int)(170 * (p < 0.2f ? p / 0.2f : 1 - (p - 0.2f) / 0.8f));
            for (int k = 0; k < 3; k++) {
                float y0 = by - k * 0.5f * r, y1 = y0 - 0.5f * r, x0 = bx + (k % 2 ? 0.18f : -0.18f) * r, x1 = bx + (k % 2 ? -0.18f : 0.18f) * r;
                d_seg(s, x0, y0, x1, y1, 0.09f * r, 0x9CCC65, a);
            }
        }
    }
    ids(42, 60);
    for (int i = 0; i < NPOO; i++) {                            /* left a minute: a fly buzzing round it */
        if (fun.poo[i].out != 1 || s->now - fun.poo[i].at < 60000) continue;
        float x, y; poo_at(s, i, &x, &y);
        float a = s->now / 260.0f + i * 2.1f, fx = x + 1.3f * r * cosf(a), fy = y - 1.3f * r + 0.6f * r * sinf(a * 1.7f);
        d_dot(s, fx, fy, 0.16f * r, 0x222222, 255);
        d_dot(s, fx + 0.1f * r, fy - 0.2f * r, 0.13f * r, 0xCFE3F5, 200);
    }
    if (fun.poo_gone_at && s->now - fun.poo_gone_at < TRASH_MS) {   /* into the can: dropping in under its rim (the can drawn after) */
        float q = (s->now - fun.poo_gone_at) / (float)TRASH_MS, x = CAN_X * s->w, y = CAN_Y * h + can_dy(s) - 0.08f * h + q * q * 0.2f * h;
        bag(s, x, y, 1.2f * r * (1 - 0.3f * q), 1);
        sparkle(s, x + 0.08f * h, CAN_Y * h - 0.06f * h - q * 0.06f * h, 0.02f * h * (1 - q), 0xFFE082);
    }
}
/* The butterfly and the gaze use the same path. */
static void flutter(float ms, float *x, float *y)
{
    float q = clampf(ms / 4400, 0, 1);
    *x = 0.12f + 0.76f * q;
    *y = 0.14f + 0.06f * sinf(q * 12.57f);
}

static float eagerness(struct scene *s)
{
    float d = hypotf(fun.tx / s->w - 0.5f, fun.ty / s->h - 0.70f);
    return clampf(1 - 2 * d, 0, 1);
}

/* the face's own play on top: a mouth, words, the game, the treat */
static void play(struct scene *s, int th, int fm, int sleepy, int bedtime, float cx, float cy, uint32_t c, float dt)
{
    float w = s->w, h = s->h, my = 0.70f * h, tt = (float)(s->now - fun.mood_at);
    ids(450, 520);
    switch (fm) {
    case F_SMILE: case F_WINK_L: case F_WINK_R: case F_HEARTS: case F_WAKE: case F_CONTENT:
        if (fm == F_WAKE && bedtime) { o_mouth(s, cx, my - 0.01f * h, 0.012f * w, c); break; }   /* woken at night: a groggy "o", no smile */
        d_arc(s, cx, my - 0.06f * h, 0.05f * w, 0.012f * w, 0.55f, 2.6f, c, 255);
        break;
    case F_WAVE:                                                /* a big smile, rosy cheeks and a waving paw */
        if (!fun.pw_on) {
            float q = clampf(fminf(tt, 3000 - tt) / 450, 0, 1), r = h * 0.056f;
            float x = cx + 0.31f * w + r * 0.48f * sinf(tt / 140), y = (1.15f - 0.48f * q) * h;
            d_dot(s, x, y, r, c, 255);
            for (int i = -1; i <= 1; i++)
                d_dot(s, x + i * 0.72f * r, y - (i ? 0.86f : 1.2f) * r, 0.36f * r, c, 255);
            d_dot(s, x, y, 0.58f * r, 0xFF91B1, 255);
        }
        open_mouth(s, cx, my - 0.02f * h, 0.045f * w, 1, c);
        d_dot(s, cx - 0.12f * w, my - 0.06f * h, 0.026f * h, 0xFF7C96, 150);
        d_dot(s, cx + 0.12f * w, my - 0.06f * h, 0.026f * h, 0xFF7C96, 150);
        break;
    case F_YUCK:                                                /* a wobbly "bleh", tongue out */
        d_dot(s, cx + 0.012f * w, my + 0.03f * h, 0.018f * h, 0xFF7C96, 255);   /* (the tongue under the line) */
        zigzag(s, cx - 0.04f * w, my, 0.02f * w, -0.004f * h, 0.012f * h, 4, 0.008f * w, c);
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
        notes(s, cx + 0.04f * w, my - 0.03f * h, tt, 3, 1, 0xF6D58E);
        break;
    case F_SING:                                                /* singing along: the mouth with the beat, notes both ways */
        open_mouth(s, cx, my - 0.02f * h, (0.022f + 0.018f * fabsf(sinf(tt / 250))) * w, 0, c);
        notes(s, cx + 0.06f * w, my - 0.05f * h, tt, 2, 1, 0xF6D58E);
        notes(s, cx - 0.06f * w, my - 0.05f * h, tt + 700, 2, -1, 0x9FD8FF);
        break;
    case F_FLUTTER: {
        float x, y; flutter(tt, &x, &y);
        float r = 0.044f * h * clampf(fminf(tt, 4400 - tt) / 400, 0, 1);
        float flap = 0.65f + 0.35f * cosf(tt / 62);
        x *= w; y *= h;
        for (int i = -1; i <= 1; i += 2) {
            d_dot(s, x + i * r * flap, y - 0.4f * r, 0.9f * r * flap, 0xB38AFF, 255);
            d_dot(s, x + i * 0.7f * r * flap, y + 0.5f * r, 0.6f * r * flap, 0xFF85AD, 255);
            d_seg(s, x, y, x + i * 0.42f * r, y - r, 0.09f * r, 0xFFDC92, 255);
        }
        d_seg(s, x, y - 0.6f * r, x, y + 0.7f * r, 0.3f * r, 0xFFDC92, 255);
        o_mouth(s, cx, my, 0.012f * w, c);
        break;
    }
    case F_EAGER:
        open_mouth(s, cx, my - 0.03f * h, (0.016f + 0.034f * eagerness(s)) * w, 0, c);
        break;
    case F_TASTE: {
        float q = clampf(tt / 850, 0, 1);
        d_arc(s, cx, my - 0.05f * h, 0.04f * w, 0.009f * w, 0.65f, 2.49f, c, 255);
        d_dot(s, cx + 0.026f * w * sinf(q * 6.2832f), my + 0.02f * h, 0.027f * h * sinf(q * 3.14159f), 0xFF7C96, 255);
        break;
    }
    case F_BLISS:
        d_arc(s, cx, my - 0.05f * h, 0.04f * w, 0.01f * w, 0.58f, 2.56f, c, 255);
        for (int i = -1; i <= 1; i += 2)
            d_dot(s, cx + i * 0.15f * w, my - 0.09f * h, 0.037f * h, 0xFF8CAB, 145);
        break;
    case F_PUPPY:
        o_mouth(s, cx, my, 0.009f * w, c);
        break;
    case F_TRICK: {
        float q = clampf((tt - 800) / 250, 0, 1) * clampf((2200 - tt) / 300, 0, 1);
        d_arc(s, cx, my - 0.045f * h, 0.04f * w, 0.01f * w, 0.4f, 2 + q * 0.55f, c, 255);
        if (q > 0) d_dot(s, cx + 0.015f * w, my + q * 0.04f * h, 0.031f * h * q, 0xFF709D, 255);
        break;
    }
    case F_JOY:
        if (tt < 350) o_mouth(s, cx, my, 0.015f * w, c);
        else open_mouth(s, cx, my - 0.02f * h, 0.041f * w, 0, c);
        for (int i = -1; i <= 1; i += 2)
            d_dot(s, cx + i * 0.16f * w, my - 0.07f * h, 0.04f * h, 0xFF80AA, 185);
        break;
    case F_CURIOUS: o_mouth(s, cx + 0.015f * w, my, 0.012f * w, c); break;
    case F_SHY:                                                 /* a small smile, pink cheeks */
        d_arc(s, cx, my - 0.04f * h, 0.03f * w, 0.009f * w, 0.7f, 2.45f, c, 255);
        d_dot(s, cx - 0.12f * w, my - 0.07f * h, 0.03f * h, 0xFF7C96, 170);
        d_dot(s, cx + 0.12f * w, my - 0.07f * h, 0.03f * h, 0xFF7C96, 170);
        break;
    case F_HICCUP: {                                            /* "hic": a little "o" and a bubble up with each */
        float ph = fmodf(tt, 700) / 700;
        if (ph < 0.25f) o_mouth(s, cx, my, 0.012f * w, c);
        else d_rect(s, cx - 0.02f * w, my - 0.004f * h, cx + 0.02f * w, my + 0.004f * h, 0.004f * h, c, 255);
        d_arc(s, cx + 0.05f * w, my - 0.04f * h - 0.15f * h * ph, 0.012f * h * (1 + ph), 0.003f * h, 0, 6.2832f, 0xBFE6FF, (int)(255 * (1 - ph)));
        break;
    }
    case F_DOZE: if (tt >= 2400) o_mouth(s, cx, my, 0.018f * w, c); break;
    case F_PET: {                                               /* petted: a content little smile, pink cheeks, purring */
        d_arc(s, cx - 0.018f * w, my - 0.035f * h, 0.018f * w, 0.008f * w, 0.4f, 2.74f, c, 255);
        d_arc(s, cx + 0.018f * w, my - 0.035f * h, 0.018f * w, 0.008f * w, 0.4f, 2.74f, c, 255);
        d_dot(s, cx - 0.12f * w, my - 0.07f * h, 0.03f * h, 0xFF7C96, 160);
        d_dot(s, cx + 0.12f * w, my - 0.07f * h, 0.03f * h, 0xFF7C96, 160);
        for (int e = -1; e <= 1; e += 2)                        /* the purr: short wavy lines at its cheeks, trembling */
            for (int i = 0; i < 3; i++) {
                float x0 = cx + e * (0.2f + 0.02f * i) * w, y0 = my - 0.08f * h + i * 0.025f * h + 0.003f * h * sinf(s->now / 25.0f + i);
                d_seg(s, x0, y0, x0 + e * 0.018f * w, y0 - 0.008f * h, 0.004f * w, gfx_scale(c, 0.6f), 255);
            }
        break;
    }
    case F_BATH: open_mouth(s, cx, my - 0.02f * h - 0.006f * h * fabsf(sinf(tt / 90)), 0.035f * w, 1, c); break;   /* scrubbed: giggling */
    case F_SIGH: {                                              /* a sigh: a little "o", a puff drifting off */
        float q = clampf(tt / 1800, 0, 1);
        o_mouth(s, cx, my, 0.012f * w, c);
        d_dot(s, cx + 0.05f * w + 0.08f * w * q, my - 0.02f * h - 0.05f * h * q, 0.02f * h * (0.5f + q), 0xB0BEC5, (int)(180 * (1 - q)));
        break;
    }
    default: break;
    }
    /* with no mood of its own, ONE resting mouth, the first that holds: poorly, a princess passing, the music, hungry.
     * Each was drawn by itself before and two could stack (a lick over the music's smile) */
    if (fm == F_NONE && !sleepy) {
        if (fun.sick) {                                         /* poorly: a wobbly mouth */
            zigzag(s, cx - 0.04f * w, my, 0.02f * w, -0.002f * h, 0.008f * h, 4, 0.006f * w, c);
        } else if (fun.pw_on && !fun.pw_dance) {                /* a princess passing: a round "ooooh" */
            o_mouth(s, cx, my, 0.026f * w, c);
        } else if (fun.groove) {                                /* grooving: a smile, notes drifting up beside it */
            if (fun.groove == G_BANG) open_mouth(s, cx, my - 0.02f * h, 0.03f * w, 0, c);
            else d_arc(s, cx, my - 0.06f * h, 0.05f * w, 0.012f * w, 0.55f, 2.6f, c, 255);
            notes(s, cx + (fun.groove % 2 ? 0.22f : -0.22f) * w, cy - 0.05f * h, (float)(s->now % 600000), 2, fun.groove % 2 ? 1 : -1, 0xF6D58E);
        } else if (hungry(bedtime) && !fun.game_at && s->now % 7000 < 900) {   /* hungry: licking its lips */
            float q = (float)(s->now % 7000) / 900;
            d_rect(s, cx - 0.03f * w, my - 0.005f * h, cx + 0.03f * w, my + 0.005f * h, 0.005f * h, c, 255);
            d_dot(s, cx + 0.02f * w * sinf(q * 6.2832f), my + 0.012f * h, 0.014f * h, 0xFF7C96, 255);
        } else if (fun.happy < 0.3f && s->now >= fun.warm_until) {
            d_arc(s, cx, my + 0.04f * h, 0.037f * w, 0.008f * w, 3.95f, 5.47f, c, 255);
        } else if (fun.happy >= 0.8f || s->now < fun.warm_until) {
            d_arc(s, cx, my - 0.055f * h, 0.04f * w, 0.009f * w, 0.65f, 2.49f, c, 255);
        }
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
    }
    if (fun.game_at || s->now < fun.end_until) {
        /* The first three lanes win ties in catch_at: draw their stars on top, too. */
        ids(PET0 + 820, PET0 + 860);
        if (fun.stars < STAR_GOAL) {
            for (int i = 0; i < STAR_GOAL; i++) {
                float x = w / 2 + (i - 1) * 0.07f * h;
                sparkle(s, x, 0.08f * h, 0.028f * h, i < fun.stars ? 0xFFD23F : 0x596479);
                if (!fun.game_at || !fun.item[i].alive) continue;
                x = item_x(s, i);
                float y = fun.item[i].y * h, r = h * (0.054f + 0.006f * sinf(s->now / 160.0f + i));
                d_dot(s, x, y, 1.25f * r, 0xFFD23F, 100);
                sparkle(s, x, y, r, 0xFFD23F);
                sparkle(s, x, y, r * 0.5f, 0xFFFFFF);
            }
        } else {
            float x = w / 2, y = h * (0.13f + 0.008f * sinf(s->now / 200.0f)), r = 0.055f * h;
            for (int i = -1; i <= 1; i++)
                d_tri(s, x + (i - 0.65f) * r, y, x + (i + 0.65f) * r, y,
                      x + i * 1.7f * r, y - (i ? 1.2f : 1.7f) * r, 0xFFD23F, 255);
            d_rect(s, x - 1.65f * r, y - 0.3f * r, x + 1.65f * r, y + 0.2f * r, 0.15f * r, 0xFFAA23, 255);
            heart(s, x, y - 0.4f * r, 0.4f * r, 0xFF4278);
        }
        /* A point for every catch, stars included. */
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
    /* the tummy (four hearts down the top left, the top one first to go) and how happy it is (four little faces):
     * only while they want attention, sliding in from the left edge and back out.  Hearts: hungry, a snack asked for,
     * just fed or refused; faces: sad, or one just lit or gone.  A tap at the top left still asks for a snack */
    {
        int want_h = !bedtime && !fun.game_at && (fun.wants || s->now < fun.offer_until || s->now < fun.meter_until + 2500);
        int want_f = !bedtime && !fun.game_at && care_attention(s);
        float k = fminf(1, (float)dt / 220.0f);
        fun.hearts_q += ((want_h ? 1 : 0) - fun.hearts_q) * k; fun.happy_q += ((want_f ? 1 : 0) - fun.happy_q) * k;
        if (fun.hearts_q < 0.01f) fun.hearts_q = 0;
        if (fun.happy_q < 0.01f) fun.happy_q = 0;
        float hx = 0.035f * w - (1 - fun.hearts_q) * 0.09f * w;
        float fx = (want_h || fun.hearts_q > 0 ? 0.035f * w + 0.06f * h : 0.035f * w) - (1 - fun.happy_q) * 0.12f * w;
        if (fun.hearts_q > 0) {
            int n = tummy_hearts();
            float pulse = s->now < fun.meter_until ? 1 + 0.15f * fabsf(sinf((s->now - fun.meter_until) / 160.0f)) : 1;   /* just fed: they beat */
            for (int i = 0; i < 4; i++) {
                int lit = 3 - i < n;
                heart(s, hx, (0.09f + 0.075f * i) * h, 0.022f * h * (lit ? pulse : 1), lit ? 0xFF6F91 : 0x3A3F48);
            }
        }
        if (fun.happy_q > 0) care_meter(s, fx);
    }
    if (!fun.treat_held && !fun.sick && treat_out(s, bedtime) && fav_treat(fun.treat_kind)) {   /* the favourite: twinkling */
        float tw = 0.6f + 0.4f * fabsf(sinf(s->now / 500.0f));
        float rise = treat_rise(s);
        sparkle(s, POUCH_X * w - 0.075f * h, (POUCH_Y - 0.10f) * h, 0.014f * h * tw * rise, 0xFFE082);
        sparkle(s, POUCH_X * w + 0.07f * h, (POUCH_Y - 0.13f) * h, 0.011f * h * (1.6f - tw) * rise, 0xFFE082);
    }
    ids(660, 720);
    pouch_watch(s, pouch_wanted(s, bedtime) && !(fun.door_side > 0 && fun.door_open_at));   /* (an open door: its corner, until it goes) */
    if (fun.pouch || s->now - fun.pouch_at < (long long)POUCH_MS) {   /* the pouch: a treat popping up out of it, then bobbing */
        int item = pouch_item(s, bedtime), out = fun.treat_held || fun.sponge_held || fun.sponge_armed || s->now < fun.auto_until;
        int peek = fun.pouch && !out && (item == PI_SPONGE || treat_out(s, bedtime));
        pouch(s, peek || out, 0);
        float py = (POUCH_Y + 0.05f - 0.11f * treat_rise(s)) * h + pouch_dy(s) - 0.008f * h * fabsf(sinf(s->now / 400.0f));
        if (peek && item == PI_MED) medicine(s, POUCH_X * w, py, 0.045f * h);   /* one thing at a time, in turn */
        else if (peek && item == PI_SPONGE) sponge_draw(s, POUCH_X * w, py, 0.04f * h);
        else if (peek) treat(s, fun.treat_kind, POUCH_X * w, py);
        pouch(s, peek || out, 1);
    }
    if (fun.treat_held && fun.sick) medicine(s, fun.tx, fun.ty, 0.045f * h);
    else if (fun.treat_held) treat(s, fun.treat_kind, fun.tx, fun.ty);
    if (fun.armed && (s->now - fun.armed_at > 15000 || !poo_count())) fun.armed = 0;   /* a tap's bag or lift: let go after a while */
    if (fun.lift && (s->now - fun.armed_at > 15000 || fun.poo[fun.lift - 1].out != 2)) fun.lift = 0;
    can_watch(s);
    poos(s);
    bags(s);
    if (sleepy) {                                           /* asleep: a snore with every breath, z's drifting up from it */
        int smiling = s->now < fun.night_smile_until || (!s->down && !fun.pw_on && !fun.game_at && dream_draw(s));
        ids(PET0 + 940, PET0 + 960);
        float p = sleep_phase(s), out = p < 0.45f ? 0 : sinf((p - 0.45f) / 0.55f * 3.1416f);
        float r = 0.010f * w + 0.016f * w * out * (1 + 0.12f * sinf(s->now / 30.0f));   /* the rattle as it opens */
        float y = my + sleep_breath(s) * 0.008f * h;
        if (smiling) d_arc(s, cx, y - 0.05f * h, 0.035f * w, 0.009f * w, 0.6f, 2.54f, gfx_scale(c, 0.9f), 255);   /* kissed goodnight or sweet dreams */
        else if (out > 0.05f) o_mouth(s, cx, y, r, gfx_scale(c, 0.9f));
        else d_rect(s, cx - 0.012f * w, y - 0.004f * h, cx + 0.012f * w, y + 0.004f * h, 0.004f * h, gfx_scale(c, 0.9f), 255);
        for (int i = 0; !smiling && i < 3; i++) {           /* three z's, each its own way up, growing and fading */
            float q = fmodf(p + i / 3.0f, 1), sz = (0.025f + 0.035f * q) * h;
            z_letter(s, cx + 0.07f * w + q * 0.36f * w, y - 0.03f * h - q * 0.40f * h, sz, gfx_scale(DIM, 0.9f), (int)(255 * (q < 0.15f ? q / 0.15f : 1 - (q - 0.15f) / 0.85f)));
        }
    }
    care_draw(s, bedtime, sleepy, cx, cy, c);
}

static void clock_text(struct scene *s, char *out, size_t n)
{
    struct tm tm; face_tm(&tm);
    if (s->h12) snprintf(out, n, "%d:%02d", tm.tm_hour % 12 ? tm.tm_hour % 12 : 12, tm.tm_min);
    else snprintf(out, n, "%02d:%02d", tm.tm_hour, tm.tm_min);
}

void face_cancel_drag(void)
{
    fun.follow = fun.petting = fun.held_long = 0;
    fun.treat_held = fun.sponge_held = fun.bag_held = fun.carry = 0;
}

/* the eyes and the mouth; returns whether anything still moves */
static int eyes(struct scene *s, int m, float dt)
{
    float w = s->w, h = s->h, t = (float)(s->now % 600000);
    float ew = 1, lh = 1, rh = 1, gx = 0, gy = 0, mouth = 0, k = 1, sepk = 1; uint32_t col = 0xDCEBFF;
    int blinks = 1, moving = 0;
    float lv = s->level / 100.0f;
    struct tm now_tm; face_tm(&now_tm);
    care_morning(s, sleepy_hour(&now_tm), now_tm.tm_hour * 60 + now_tm.tm_min);   /* (the blanket off in the morning) */
    int night = sleepy_hour(&now_tm) || fun.tucked;             /* tucked in early: night for it already */
    int week, left, th = theme(&now_tm, &week, &left), idle = m == M_IDLE, sleepy = idle && night, deco = dresses(m);
    int bedtime = night;                                        /* no treats at night, even woken by a tap */
    if (bedtime) fun.treat_held = 0;
    if (!idle) { face_cancel_drag(); fun.game_at = 0; fun.armed = fun.lift = 0; }
    moving |= princess_update(s, idle && !fun.game_at);         /* a princess visiting, out of the magic door */
    door_update(s, idle && !bedtime && !fun.game_at);
    if (fun.door_open_at || (fun.door_side && !fun.door_hidden && s->now - fun.door_at < 1000)) moving = 1;
    persona(s, m, &now_tm, bedtime, sleepy);
    int fm = idle && s->now < fun.until ? fun.mood : F_NONE;
    if (idle && !bedtime && fun.treat_held && !fun.sick && !poo_left() && fun.full < PET_FULL) fm = F_EAGER;
    int hearts = fm == F_HEARTS;
    if (fm != F_NONE || (fun.pw_on && !fun.pw_night)) sleepy = 0;   /* woken by a finger, awake to watch her pass (not her goodnight) */
    if (!sleepy || fun.pw_on || fun.game_at || s->down) fun.dream_at = 0;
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
    if (idle && !sleepy && fun.sick) {                          /* poorly: pale, the lids low */
        col = 0xCFE8C8; k *= 0.9f;
        if (fm == F_NONE) { lh = rh = 0.62f; gy += 0.035f; }
    } else if (idle && !sleepy && fm == F_NONE && fun.happy < 0.3f && s->now >= fun.warm_until) { lh *= 0.88f; rh *= 0.88f; gy += 0.015f; }   /* sad: a little low */
    float tt = (float)(s->now - fun.mood_at);
    switch (fm) {
    case F_PET:                                                 /* petted: eyes shut happy, leaning into the finger, purring */
        gx = clampf((fun.fx - w / 2) / w * 0.15f, -0.06f, 0.06f) * (fun.petting ? 1 : clampf((fun.until - s->now) / 550.0f, 0, 1)); gy = -0.015f + 0.003f * sinf(t / 18); moving = 1;
        break;
    case F_BATH: gy = -0.01f + 0.01f * sinf(tt / 120); moving = 1; break;   /* (eyes: squeezed shut, drawn below) */
    case F_SIGH: { float q = sinf(clampf(tt / 1800, 0, 1) * 3.1416f); lh = rh = 1 - 0.5f * q; gy = 0.03f * q; moving = 1; break; }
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
    case F_YUCK: {                                              /* squinting down at the mess, a shudder */
        lh = rh = 0.38f; gy = 0.05f; moving = 1;
        for (int i = 0; i < NPOO; i++) if (fun.poo[i].out) { float px, py; poo_at(s, i, &px, &py); gx = clampf((px - w / 2) / w * 0.3f, -0.11f, 0.11f); break; }
        gx += 0.008f * sinf(tt / 45);
        break;
    }
    case F_FLUTTER: {
        float x, y; flutter(tt, &x, &y);
        float q = clampf((4400 - tt) / 650, 0, 1);
        gx = (x - 0.5f) * 0.32f * q; gy = (y - 0.43f) * 0.23f * q;
        lh = rh = 1 + 0.12f * q; moving = 1;
        break;
    }
    case F_EAGER:
        gx = clampf((fun.tx / w - 0.5f) * 0.24f, -0.1f, 0.1f);
        gy = clampf((fun.ty / h - 0.43f) * 0.16f, -0.06f, 0.03f);
        lh = rh = 1 + 0.18f * eagerness(s); ew = 1.05f; moving = 1; break;
    case F_TASTE: lh = rh = 0.35f; gy = 0.01f; moving = 1; break;
    case F_BLISS: gy = 0.018f * sinf(tt / 550); moving = 1; break;
    case F_PUPPY:
        lh = rh = 1.15f; ew = 1.12f; sepk = 0.89f;
        gy = -0.035f + 0.012f * sinf(tt / 350); moving = 1; break;
    case F_TRICK:
        lh = tt < 800 ? 0.55f : 1; rh = tt < 800 ? 0.78f : tt < 2000 ? 0.06f : 1;
        gx = tt < 800 ? -0.05f : 0.015f; gy = -0.012f; moving = 1; break;
    case F_JOY:
        lh = rh = tt < 350 ? 1.22f : 1.06f; ew = 1.1f;
        gy = -0.055f * fabsf(sinf(tt / 240)); moving = 1; break;
    case F_CURIOUS: {                                           /* a tilt of the head: one eye wide, one narrowed, looking aside */
        float q = clampf(tt / 250, 0, 1), side = (fun.mood_at / 7) % 2 ? 1 : -1;
        q *= clampf((1350 - tt) / 320, -1, 1);                 /* tilt the other way, still puzzled */
        lh = 1 + 0.2f * q * side; rh = 1 - 0.2f * q * side; gx = 0.05f * q * side; gy = -0.03f * q; moving = 1;
        break;
    }
    case F_SHY: lh = rh = tt < 1500 ? 0.6f : 0.9f; gy = tt < 1500 ? 0.06f : 0.01f;
        gx = tt < 1500 ? -0.05f : 0; moving = 1; break;   /* eyes down, aside: blushing */
    case F_HICCUP: {                                            /* a jump every 0.7 s */
        float ph = fmodf(tt, 700) / 700, j = ph < 0.18f ? sinf(ph / 0.18f * 3.1416f) : 0;
        gy = -0.05f * j; lh = rh = 1 + 0.25f * j; moving = 1;
        break;
    }
    case F_SING: lh = rh = 0.55f; gy = -0.03f * fabsf(sinf(tt / 250)); gx = 0.02f * sinf(tt / 500); moving = 1; break;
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
    if (idle && !bedtime && fm == F_NONE && hungry(bedtime) && !fun.game_at && !fun.sick && s->now % 7000 < 900)
        moving = 1;                                             /* animate the lick, including the frame that clears it */
    if (idle && !bedtime && fm == F_NONE && mins >= 19 * 60 + 15) {   /* evening: the lids heavier towards bedtime */
        float q = clampf((mins - (19 * 60 + 15)) / 45.0f, 0, 1);
        lh *= 1 - 0.35f * q; rh *= 1 - 0.35f * q; k *= 1 - 0.12f * q;
    }
    /* the time of day: bright-eyed in the morning, a lull after lunch (slower blinks, the lids a little low) */
    int morning = idle && !bedtime && mins >= 6 * 60 + 30 && mins < 10 * 60, lull = idle && !bedtime && mins >= 13 * 60 + 30 && mins < 15 * 60 + 30;
    if (fm == F_NONE && morning) { ew *= 1.04f; lh *= 1.06f; rh *= 1.06f; }
    if (fm == F_NONE && lull) { lh *= 0.82f; rh *= 0.82f; gy += 0.01f; }
    int held = fm >= F_PUPPY || fm == F_WAVE || fm == F_CONTENT || fm == F_GRUMPY || fm == F_TICKLE || fm == F_DIZZY || fm == F_CROSS || fm == F_SNEEZE || fm == F_FULL || fm == F_YUCK || fm == F_CURIOUS || fm == F_SHY || fm == F_SING || fm == F_PET || fm == F_BATH || fm == F_SIGH || fm == F_LOOK || fm == F_DOZE ||
               fm == F_YAWN || fm == F_STRETCH || fm == F_NOD;
    if (fun.follow && idle && !held) {                          /* a finger (or the treat in it): the eyes follow */
        gx = clampf((fun.fx - w / 2) / w * 0.3f, -0.11f, 0.11f); gy = clampf((fun.fy - 0.43f * h) / h * 0.3f, -0.07f, 0.07f);
    }
    int groove = idle && !sleepy && s->music && s->mstate == 1 && fm == F_NONE && !fun.follow && (!fun.pw_on || fun.pw_dance) && !fun.sick;
    fun.groove = groove ? 1 + (int)((s->now / 8000 + fun.groove_seed) % (G_COUNT - 1)) : G_NONE;
    if (groove) {                                               /* music playing: the eyes move to it (no beat from hassmic: 120 a
                                                                 * minute), a new way every 8 s */
        float b = t * 3.1416f / 500;
        switch (fun.groove) {
        case G_BOP: gy = -0.045f * fabsf(sinf(b)); gx = 0.03f * sinf(b / 2); break;
        case G_SWAY: gx = 0.07f * sinf(b / 2); gy = -0.015f * fabsf(sinf(b)); break;
        case G_TILT: lh = 1 + 0.18f * sinf(b / 2); rh = 1 - 0.18f * sinf(b / 2); gx = 0.025f * sinf(b / 2); gy = -0.02f * fabsf(sinf(b)); break;
        case G_BLISS: gy = -0.02f - 0.025f * fabsf(sinf(b)); gx = 0.02f * sinf(b / 2); break;   /* (eyes: happy arcs) */
        case G_BANG: gy = -0.05f * fabsf(sinf(2 * b)); lh = rh = 0.8f; break;
        }
        moving = 1;
    }
    if ((m == M_IDLE || m == M_SETUP) && !fun.follow && !held && !sleepy && !groove) {   /* glancing about now and then (not asleep) */
        if (s->now >= s->face.sacc_at) {
            int centre = frand(s) < 0.35f;
            s->face.sgx = centre ? 0 : (frand(s) - 0.5f) * 0.14f; s->face.sgy = centre ? 0 : (frand(s) - 0.5f) * 0.1f;
            if (idle && hungry(bedtime) && frand(s) < 0.55f) { s->face.sgx = 0.1f; s->face.sgy = 0.07f; }   /* hungry: eyeing the pouch */
            s->face.sacc_at = s->now + (m == M_SETUP ? 900 : 1800) + (long long)(frand(s) * (m == M_SETUP ? 1200 : 4200));
        }
        gx += s->face.sgx; gy += s->face.sgy;
    }
    if (fun.pw_on && idle && !held && !fun.follow && !fun.pw_dance && !fun.pw_night) {   /* a princess passing: wide eyes follow her, an "ooooh" */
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
    if (blinks && fm != F_TRICK && fm != F_WINK_L && fm != F_WINK_R && fm != F_SNEEZE && fm != F_TICKLE && fm != F_FULL && fm != F_YAWN && fm != F_DOZE && fm != F_STRETCH) {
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
        if (s->now >= fun.game_at + GAME_MS) { fun.game_at = 0; fun.end_until = s->now + 3500; mood(s, fun.stars == STAR_GOAL ? F_JOY : fun.score ? F_CHEER : F_SURPRISE, 3000); }
        else for (int i = 0; i < NGAME; i++) {
            if (fun.item[i].alive) { fun.item[i].y += fun.item[i].v * dt / 1000; if (fun.item[i].y > 1.1f) game_spawn(s, i, 0); }
            else if (s->now - fun.item[i].pop_at > 600) game_spawn(s, i, 0);
        }
        moving = 1;
    }
    if (deco && !bedtime) {                                     /* behind the eyes (at night: none of it, even woken) */
        /* the pet's things out on a side: that side's picture steps aside into its corner (eased), back once clear */
        int mins = now_tm.tm_hour * 60 + now_tm.tm_min;
        float tl = idle && (poo_count() || fun.bag_held || fun.poo[0].out || fun.poo[1].out || can_shown(s)) ? 1 : 0;
        fun.moon_up = moon_shown(s, mins, sleepy_hour(&now_tm));
        float tr = 0;                                           /* (the right side: only what flies, fireworks; it stays) */
        float k = fminf(1, dt / 320.0f);
        fun.aside_l += (tl - fun.aside_l) * k; fun.aside_r += (tr - fun.aside_r) * k;
        if (fabsf(tl - fun.aside_l) > 0.01f || fabsf(tr - fun.aside_r) > 0.01f) moving = 1;
        else { fun.aside_l = tl; fun.aside_r = tr; }
        ids(100, 200); if (!fun.game_at) particles(s, th);
        if ((fun.aside_l > 0 && fun.aside_l < 1) || (fun.aside_r > 0 && fun.aside_r < 1)) {
            aside_measure(w); decor(s, th, week, left);          /* animated bounds matter only mid-slide */
        }
        aside(w, h, fun.aside_l, fun.aside_r);
        ids(200, 420); decor(s, th, week, left);
        aside_off();
    }
    float EW = 0.135f * w, EH = 0.38f * h, cy = 0.43f * h + f->gy.v * h, sep = 0.165f * w * fun.sep, cx = w / 2 + f->gx.v * w;
    /* A few pixels at rest, not a spring target that keeps the screen at 60 fps. */
    fun.breathing = idle && !bedtime && fm == F_NONE && !fun.follow && !fun.game_at && !fun.pw_on && !groove;
    if (fun.breathing) cy += roundf(0.006f * h * sinf((s->now % 4800) * (6.2832f / 4800)));
    for (int e = 0; e < 2; e++) {
        float ex = cx + (e ? sep : -sep), ww = EW * f->ew.v, hh = fmaxf(EH * (e ? f->rh.v : f->lh.v), 0.025f * h);
        if (sleepy) {                   /* asleep: shut lids, curved down, rising and falling with the breath */
            float r = 0.42f * EW, ly = cy - 0.55f * r + sleep_breath(s) * 0.008f * h;
            ids(640 + 4 * e, 644 + 4 * e);
            d_arc(s, ex, ly, r, 0.03f * h, 0.45f, 2.69f, c, 255);
            continue;
        }
        if ((fm == F_BATH || fm == F_TICKLE) && idle) {     /* giggling: squeezed shut, > < */
            float r = 0.3f * EW, in = e ? -1 : 1;
            ids(640 + 4 * e, 644 + 4 * e);
            d_seg(s, ex - in * r, cy - 0.6f * r, ex + in * r, cy, 0.03f * h, c, 255);
            d_seg(s, ex + in * r, cy, ex - in * r, cy + 0.6f * r, 0.03f * h, c, 255);
            continue;
        }
        if (((fm == F_WAVE || fm == F_CONTENT || fm == F_PET || fm == F_BLISS || fm == F_CHEER || fm == F_GIGGLE) && idle) || fun.groove == G_BLISS) {   /* happy: shut in upturned arcs */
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
        if ((fm == F_JOY || fm == F_PUPPY) && hh > 0.48f * EH) {
            ids(PET0 + 960 + 20 * e, PET0 + 980 + 20 * e);
            float r = fminf(ww, hh) * 0.33f;
            d_dot(s, ex, cy, r, 0x24436A, 255);
            if (fm == F_JOY) sparkle(s, ex, cy, r * (0.72f + 0.18f * sinf(tt / 170)), 0xFFE684);
            else {
                d_dot(s, ex - 0.3f * r, cy - 0.33f * r, 0.36f * r, 0xFFFFFF, 255);
                d_dot(s, ex + 0.4f * r, cy + 0.34f * r, 0.17f * r, 0xB4DBFF, 255);
            }
        }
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
        play(s, th, fm, sleepy, bedtime, cx, cy, c, dt);
        if (s->now < fun.end_until || fun.treat_held || s->now - fun.shown_at < 400 || s->now - fun.pouch_at < (long long)POUCH_MS + 400 || fun.bag_held || fun.carry || fun.armed || fun.lift || (fun.poo_gone_at && s->now - fun.poo_gone_at < TRASH_MS + 200) || s->now - fun.hint_at < 900 ||
            s->now - fun.can_hint_at < 900 || s->now - fun.can_at < (long long)CAN_MS || care_moving(s)) moving = 1;
        if ((fun.hearts_q > 0 && fun.hearts_q < 0.99f) || (fun.happy_q > 0 && fun.happy_q < 0.99f)) moving = 1;   /* (a meter sliding) */
        for (int i = 0; i < NPOO; i++) if (fun.poo[i].out == 2 && s->now - fun.poo[i].at < BAG_MS) moving = 1;   /* (knotting) */
        for (int i = 0; i < NPOO; i++) if (fun.poo[i].out && s->now - fun.poo[i].at < 400) moving = 1;   /* (landing) */
        /* play: the whole screen follows a finger and is tickled; above the eyes hello and the game; the
         * eyes wink; the treat goes in the mouth */
        hit_drag(s, 0, U(40), w, h, A_FUN, 0);
        hit_drag(s, 0.25f * w, U(40), 0.75f * w, 0.24f * h, A_FUN, 1);   /* (a drag here: petted) */
        hit_drag(s, cx - sep - EW / 2, cy - EH / 2, cx - sep + EW / 2, cy + EH / 2, A_POKE, 0);
        hit_drag(s, cx + sep - EW / 2, cy - EH / 2, cx + sep + EW / 2, cy + EH / 2, A_POKE, 1);
        if (!bedtime && !fun.game_at) hit(s, 0, U(40), 0.08f * w, 0.36f * h, A_FUN, 3);   /* the hearts: a snack, please */
        if (treat_out(s, bedtime)) {                            /* (bedtime: no treat out) */
            float tx = fun.treat_held ? fun.tx : POUCH_X * w, ty = fun.treat_held ? fun.ty : (POUCH_Y - 0.03f) * h;
            if (fun.treat_held || (fun.pouch && treat_rise(s) > 0.5f)) hit_free(s, tx - 0.08f * h, ty - 0.09f * h, tx + 0.08f * h, ty + 0.09f * h, A_FUN, 2);
        }
        if (pouch_item(s, bedtime) == PI_SPONGE && fun.pouch && treat_rise(s) > 0.5f && !fun.sponge_held && !fun.sponge_armed && s->now >= fun.auto_until)
            hit_free(s, POUCH_X * w - 0.08f * h, (POUCH_Y - 0.12f) * h, POUCH_X * w + 0.08f * h, (POUCH_Y + 0.06f) * h, A_FUN, 31);   /* the sponge, peeking */
        for (int i = 0; i < NPOO; i++) if (fun.poo[i].out) {   /* a poop: a tap, yuck (a bag is wanted); bagged: carried to the can */
            float px, py; poo_at(s, i, &px, &py);
            if (fun.poo[i].out == 1) hit(s, px - 0.075f * h, py - 0.11f * h, px + 0.075f * h, py + 0.04f * h, A_FUN, 10 + i);
            else if (fun.carry != i + 1) hit_free(s, px - 0.08f * h, py - 0.13f * h, px + 0.08f * h, py + 0.06f * h, A_FUN, 20 + i);
        }
        if (fun.carry) hit_free(s, fun.bx - 0.08f * h, fun.by - 0.09f * h, fun.bx + 0.08f * h, fun.by + 0.09f * h, A_FUN, 20 + fun.carry - 1);
        if (poo_count() || fun.bag_held) {                      /* the bags: one pulled out and carried */
            float bx = fun.bag_held ? fun.bx : BAGS_X * w, by = fun.bag_held ? fun.by : BAGS_Y * h;
            hit_free(s, fmaxf(0, bx - 0.09f * h), by - 0.09f * h, bx + 0.09f * h, by + 0.13f * h, A_FUN, 4);
        }
        if (fun.lift && fun.can) hit(s, 0, CAN_Y * h - 0.08f * h, CAN_X * w + 0.1f * h, h, A_FUN, 5);   /* a lifted bag: tap the can */
        care_hits(s, bedtime, w / 2, 0.43f * h);
    } else hit(s, cx - sep - EW, cy - EH, cx + sep + EW, cy + EH, A_POKE, 0);
    fun.ambient = (deco && th != T_NONE && !bedtime) || sleepy || (fun.door_side && !fun.door_hidden) || (idle && poo_count())   /* (poops: the smell rising) */
        || (idle && moon_shown(s, now_tm.tm_hour * 60 + now_tm.tm_min, sleepy_hour(&now_tm)));   /* (the moon: its stars, clouds drifting) */   /* (the door: twinkling) */   /* asleep: the breath, at the decorations' pace */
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
static void miniplayer(struct scene *s, float rise, float roll)
{
    float w = s->w, h = s->h, Y0 = 0.79f * h, Y1 = 0.95f * h, ph = Y1 - Y0, X0 = 0.22f * w, X1 = 0.78f * w;
    float dy = (1 - rise) * 0.25f * h, y0 = Y0 + dy, y1 = Y1 + dy;
    float half = ph / 2 + (X1 - X0 - ph) / 2 * roll, x0 = w / 2 - half, x1 = w / 2 + half;   /* rolled out from the middle */
    int whole = roll > 0.99f;
    float shown = clampf((roll - 0.6f) / 0.4f, 0, 1);           /* the words and the button come in as it is nearly out */
    if (roll > 0.01f) rrect(s, ID_FACE + 30, x0, y0, x1, y1, ph / 2, whole && pressed(s, A_TOMUSIC, 0) ? 0x2A2E35 : DARK, 255);
    float a = ph - U(12), pop = roll > 0.01f ? 1 : clampf(rise, 0, 1.2f);   /* alone: the badge a bit larger, and popping */
    float ac = roll > 0.01f ? a : ph * pop, ax = x0 + (roll > 0.01f ? U(6) : (ph - ac) / 2), ay = (y0 + y1) / 2 - ac / 2;
    if (!image(s, ID_FACE + 31, &s->art, ax, ay, ac, ac, ac / 2)) {
        rrect(s, ID_FACE + 31, ax, ay, ax + ac, ay + ac, ac / 2, 0x30343B, 255);
        icon(s, ID_FACE + 32, IC_NOTE, ax + ac / 2, ay + ac / 2, ac * 0.32f, DIM, 0x30343B);
    }
    if (shown <= 0) return;
    int al = (int)(255 * shown);
    float tx = x0 + U(18) + a, tw = x1 - tx - ph - U(8);
    text(s, ID_FACE + 35, s->title[0] ? s->title : "Music Assistant", U(23), 1, tw, tx, y0 + U(8), 0, FG, al);
    text(s, ID_FACE + 36, s->artist, U(19), 0, tw, tx, y0 + U(34), 0, DIM, al);
    if (whole) hit(s, x0, y0, x1 - ph, y1, A_TOMUSIC, 0);
    if (can(s, s->mstate == 1 ? "pause" : "play")) {
        float bx = x1 - ph / 2, by = (y0 + y1) / 2;
        rrect(s, ID_FACE + 37, bx - a / 2, by - a / 2, bx + a / 2, by + a / 2, a / 2, whole && pressed(s, A_PLAYPAUSE, 0) ? 0xB0B4BA : FG, al);
        if (whole) icon(s, ID_FACE + 38, s->mstate == 1 ? IC_PAUSE : IC_PLAY, bx + (s->mstate == 1 ? 0 : a * 0.03f), by, a * 0.27f, DARK, FG);
        if (whole) hit(s, x1 - ph, y0, x1, y1, A_PLAYPAUSE, 0);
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
    else if (player) miniplayer(s, 1, 1);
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
    toast_watch(s);
    moving = eyes(s, m, dt);
    caption(s, m, &used);
    clock_text(s, clk, sizeof clk);
    float rise, roll;
    if (!used && toast_anim(s, &rise, &roll)) miniplayer(s, rise, roll), used = 1;
    if (used) text(s, ID_FACE + 20, clk, U(33), 0, s->w, s->w - U(28), U(14), 2, DIM, 255);
    else {
        int tw = text(s, ID_FACE + 20, clk, U(47), 0, s->w, s->w / 2.0f, 0.83f * s->h, 1, DIM, (int)(255 * (1 - princess_cover(s))));   /* (a visit walking through it: faded) */
        if (player_up(s)) {                                     /* the clock: the toast again; a note beside it says so,
                                                                 * dancing while the music plays */
            float r = U(6.5f), x = s->w / 2.0f + tw / 2.0f + U(22), y = 0.83f * s->h + U(24);   /* (the digits' middle) */
            int on = s->mstate == 1;
            float b = (float)(s->now % 600000) * 3.1416f / 500, a = on ? 0.22f * sinf(b) : 0, c = cosf(a), sn = sinf(a);
            if (on) y -= U(4) * fabsf(sinf(b));
            uint32_t col = on ? 0xF6D58E : DIM;
            ids(PET0 + 180, PET0 + 192);
            d_dot(s, RX(-0.4f * r, 1.3f * r), RY(-0.4f * r, 1.3f * r), r, col, 255);          /* its head, below the middle */
            d_seg(s, RX(0.45f * r, 1.3f * r), RY(0.45f * r, 1.3f * r), RX(0.45f * r, -1.9f * r), RY(0.45f * r, -1.9f * r), 0.32f * r, col, 255);
            d_seg(s, RX(0.45f * r, -1.9f * r), RY(0.45f * r, -1.9f * r), RX(1.8f * r, -0.9f * r), RY(1.8f * r, -0.9f * r), 0.32f * r, col, 255);
            if (on) {                                           /* and a small one rising off it, fading */
                float q = fmodf((float)(s->now % 600000) / 1000, 1), nx = x + U(10) + q * U(16), ny = y - U(6) - q * U(22), rr = 0.6f * r;
                int al = (int)(220 * (q < 0.2f ? q / 0.2f : 1 - (q - 0.2f) / 0.8f));
                d_dot(s, nx, ny, rr, col, al);
                d_seg(s, nx + 0.85f * rr, ny, nx + 0.85f * rr, ny - 2.6f * rr, 0.35f * rr, col, al);
            }
            hit(s, 0.4f * s->w, 0.8f * s->h, fmaxf(0.6f * s->w, x + U(30)), 0.95f * s->h, A_TOAST, 0);
        }
    }
    if (m == M_IDLE) door_draw(s);                             /* the magic door, at the foot of the screen */
    princess_draw(s);                                          /* in front of the clock and the rest, walking past */
    if (m == M_IDLE) { princess_gift_draw(s); care_dim(s); }  /* her treat for it; lights out: all of it dimmed */
    if (s->face.poke_at && s->now - s->face.poke_at < POKE_MS + 400) moving = 1;
    if (m == M_IDLE && !used && player_up(s) && s->mstate == 1) moving = 1;   /* (the note dancing) */
    return moving;
}

int face_act(struct scene *s, int a, int arg, int ev)
{
    (void)arg;
    if (a == A_WAKE) { if (ev == EV_TAP || ev == EV_LONG) scene_active(s, "the clock touched"); return 1; }
    if (a == A_FUN) {
        struct tm tm; face_tm(&tm); int night = sleepy_hour(&tm) || fun.tucked;
        float px = (float)s->x, py = (float)s->y;
        if (arg == 40 || arg == 41) {
            if (ev != EV_TAP || !fun.pw_on || fun.pw_night || s->t0 < fun.pw_start) return 0;
            fun.pw_tap[arg - 40] = fun.touch_at = s->now;
            if (fun.until <= s->now) mood(s, F_GIGGLE, 950);
            scene_active(s, "visitor greeted");
            return 1;
        }
        int back = coming_back(s, ev);
        if (arg >= 30) {                                    /* the moon, the sponge, the face to scrub */
            if (!care_act(s, arg, ev, px, py)) return 0;
        } else if (arg >= 20) {                             /* a bagged poop: dragged into the trash can; let go elsewhere, back */
            int i = arg - 20;
            if (i >= NPOO || fun.poo[i].out != 2) return 0;
            if (ev == EV_DRAG) { if (s->dragging) { fun.carry = i + 1; fun.bx = px; fun.by = py; } }
            else if (ev == EV_DROP || ev == EV_TAP) {
                float cx = CAN_X * s->w, cy = CAN_Y * s->h;
                if (fun.carry && fabsf(px - cx) < 0.13f * s->h && py > cy - 0.2f * s->h) poo_trash(s, i);
                else if (!fun.carry) { fun.lift = i + 1; fun.armed_at = s->now; fun.can_hint_at = s->now; }   /* tapped (a drop with nothing carried): lifted, the can next */
                else fun.can_hint_at = s->now;                  /* not there: the can wiggles */
                fun.carry = 0;
            } else return 0;
        } else if (arg >= 10) {                             /* a poop, bare-handed: yuck, and the bags nudge */
            if (ev != EV_TAP && ev != EV_DROP && ev != EV_LONG) return 0;
            if (fun.armed && ev == EV_TAP) { fun.armed = 0; poo_bag(s, arg - 10); }   /* a bag tapped out first: this one bagged */
            else { mood(s, F_YUCK, 900); fun.hint_at = s->now; }
        } else if (arg == 5) {                              /* the can, a bag lifted: in it goes */
            if (ev != EV_TAP) return 0;
            if (fun.lift) poo_trash(s, fun.lift - 1);
            fun.lift = 0;
        } else if (arg == 4) {                              /* a bag: carried to a poop, it bags it; elsewhere, back it goes */
            if (ev == EV_DRAG) { if (s->dragging) { fun.bag_held = 1; fun.bx = px; fun.by = py; } }
            else if (ev == EV_DROP || ev == EV_TAP) {
                if (fun.bag_held) {
                    int best = -1; float bd = 0.13f * s->h;
                    for (int i = 0; i < NPOO; i++) if (fun.poo[i].out == 1) {
                        float x, y; poo_at(s, i, &x, &y); y -= 0.03f * s->h;
                        float d = hypotf(px - x, py - y);
                        if (d < bd) { bd = d; best = i; }
                    }
                    if (best >= 0) poo_bag(s, best);
                }
                else { fun.armed = !fun.armed; fun.armed_at = s->now; fun.hint_at = s->now; }   /* tapped (a drop with nothing carried): a bag out, then tap a poop */
                fun.bag_held = 0;
            } else return 0;
        } else if (arg == 1) {                              /* above the eyes: stroked, petted; tapped, hello and the catch game */
            if (ev == EV_DRAG) { if (s->dragging) pet_stroke(s, px, py); }
            else if (ev == EV_DROP && fun.petting) {
                fun.petting = 0; fun.follow = 0;
                if (!night && fun.mood == F_PET && s->now < fun.until) {
                    fun.until = s->now + 550;                   /* lean a little longer, then settle */
                    fun.warm_until = s->now + 45000;
                }
            }
            else if (ev != EV_TAP && ev != EV_LONG && ev != EV_DROP) return 0;
            else if (game_on(s) && catch_at(s, px, py)) {}
            else if (game_on(s)) tapped(s);
            else if (night) stirred(s);
            else { mood(s, F_SURPRISE, 1000); game_start(s); }
        } else if (arg == 3) {                              /* the hearts or the pouch: out comes a snack for a while (full: it shakes its head) */
            if (ev != EV_TAP && ev != EV_DROP) return 0;
            if (poo_left()) mood(s, F_YUCK, 1500);             /* not with that lying about */
            else if (fun.full >= PET_FULL) { mood(s, F_FULL, 1500); fun.meter_until = s->now + 2000; fun.offer_until = 0; }
            else { fun.offer_until = s->now + 15000; if (s->now < fun.treat_back) fun.treat_back = s->now; }
            fun.happy_pulse = s->now;                           /* (and the faces show how it feels) */
        } else if (arg == 2) {                              /* the treat: to the mouth, eaten; let go elsewhere, back */
            if (ev == EV_DRAG) {
                if (s->dragging) { fun.treat_held = 1; fun.tx = px; fun.ty = py; fun.follow = 1; fun.fx = px; fun.fy = py; }
            } else if (ev == EV_DROP) {
                if (fun.treat_held) {
                    if (fabsf(px - s->w / 2.0f) < 0.14f * s->w && fabsf(py - 0.7f * s->h) < 0.2f * s->h) {
                        if (fun.sick) { care_cure(s); fun.treat_back = s->now + 1500; }   /* the medicine: bleh, then well */
                        else if (poo_left()) mood(s, F_YUCK, 1700);     /* poops about: it eats nothing until they are in the trash */
                        else if (fun.full >= PET_FULL) { mood(s, F_FULL, 1700); fun.meter_until = s->now + 2500; }   /* full: no thanks, back it goes */
                        else { mood(s, F_MUNCH, 2400); fun.treat_back = s->now + 4000; fun.need_pick = 1; feed(s, fun.treat_kind); }
                    }
                    fun.treat_held = 0; fun.follow = 0;
                } else mood(s, F_SURPRISE, 800);
            } else return 0;
        } else if (ev == EV_DRAG) {                         /* the screen: the eyes follow the finger; back and forth tickles */
            if (s->dragging) rub(s, px, py);
        } else if (ev == EV_DROP) {
            if (fun.follow) fun.follow = 0;
            else if (!(game_on(s) && catch_at(s, px, py))) {
                if (fun.door_side && !fun.door_hidden && fabsf(px - door_x(s)) < 0.06f * s->w && py > 0.76f * s->h) door_tap(s);   /* the magic door */
                else if (night) stirred(s);
                else tapped(s);
            }
        } else if (ev == EV_TAP) {                              /* a plain tap: the magic door, or the face */
            if (fun.door_side && !fun.door_hidden && fabsf(px - door_x(s)) < 0.06f * s->w && py > 0.76f * s->h) door_tap(s);
            else if (!(game_on(s) && catch_at(s, px, py))) { if (night) stirred(s); else tapped(s); }
        } else return 0;
        if (back && !night) welcome(s);                          /* away a while: a hello */
        scene_active(s, "the face played with");
        return 1;
    }
    if (a == A_POKE && face_mode(s) == M_IDLE) {            /* an eye: tapped, a wink; held, heart eyes; rubbed, tickled */
        float px = (float)s->x, py = (float)s->y;
        int back = coming_back(s, ev);
        struct tm tm; face_tm(&tm);
        int night = sleepy_hour(&tm) || fun.tucked;
        if (ev == EV_LONG) {
            if (night || game_on(s)) return 0;
            fun.held_long = 1; mood(s, F_HEARTS, 2500);
        }
        else if (ev == EV_DRAG) { if (s->dragging && !fun.held_long) rub(s, px, py); }
        else if (ev == EV_DROP) {
            if (fun.held_long) fun.held_long = 0;
            else if (fun.follow) fun.follow = 0;
            else if (!(game_on(s) && catch_at(s, px, py))) {
                if (night) stirred(s);   /* (asleep: an eye poked wakes it, no wink) */
                else { tapped(s); if (fun.mood == F_SMILE) mood(s, arg ? F_WINK_R : F_WINK_L, 450); }
            }
        } else return 0;
        if (back && !night) welcome(s);
        scene_active(s, "the face played with");
        return 1;
    }
    if (ev != EV_TAP) return 0;
    switch (a) {
    case A_POKE: s->face.poke_at = s->now; s->face.pokex = clampf((s->x - s->w / 2.0f) / s->w * 0.2f, -0.08f, 0.08f); break;
    case A_PLAYPAUSE: music_toggle(s); break;
    case A_TOMUSIC: music_show(s, 0); break;
    case A_TOAST: if (toast_at < 0 || s->now - toast_at >= TOAST_MS) toast_at = s->now; break;   /* (out: stays as it is) */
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
