/* See face_int.h: the face's own personality, a little pet's: a tummy to fill, mornings and evenings, boredom when
 * nobody is about, a hello for whoever comes back. */
#include "face_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- its own personality: a tummy, mornings and evenings, boredom, remembering who plays ---- */
#define PECKISH 0.3f                    /* below this: hungry */
#define EMPTY_HRS 4.3f                  /* full to empty, awake (asleep at night: no hungrier) */
#define BORED_MS (3 * 60000)            /* untouched this long by day: bored */
#define AWAY_MS (5 * 60000)             /* back after this long: a hello */
int hungry(int bedtime) { return fun.full < PECKISH && !bedtime; }
int treat_out(struct scene *s, int bedtime)      /* the treat on screen: held, or hungry, or a snack asked for; never at night */
{
    if (fun.treat_held) return 1;
    return !bedtime && s->now >= fun.treat_back && (fun.full < PECKISH || s->now < fun.offer_until);
}
int fav_treat(int k)             /* eaten at least twice, and more than any other */
{
    if (k < 0 || k >= 24 || fun.fav[k] < 2) return 0;
    for (int i = 0; i < 24; i++) if (i != k && fun.fav[i] >= fun.fav[k]) return 0;
    return 1;
}
void feed(struct scene *s, int k)        /* a treat in the mouth: munched, the tummy fuller, a burp when full */
{
    fun.full = fminf(1, fun.full + 0.45f); fun.meter_until = s->now + 4500;
    if (fun.full >= 0.95f) fun.burp_at = s->now + 2700;
    if (k >= 0 && k < 24) fun.fav[k]++;
}
/* a finger on the face: was it away a while (a hello after), and one more play today */
int coming_back(struct scene *s, int ev)
{
    if (fun.touch_at && s->now - fun.touch_at > AWAY_MS) fun.hello = 1;   /* (the hello on the touch's end: a press comes as a drag) */
    fun.touch_at = s->now;
    int done = ev == EV_TAP || ev == EV_DROP || ev == EV_LONG;
    if (done) fun.plays++;
    if (!done || !fun.hello) return 0;
    fun.hello = 0;
    return 1;
}
void welcome(struct scene *s)            /* played with a lot today: a happy bounce; else it perks up */
{
    if (fun.mood == F_MUNCH || fun.mood == F_FULL || fun.mood == F_DIZZY || fun.mood == F_HEARTS) return;
    if (fun.plays >= 8) mood(s, F_CHEER, 1500); else mood(s, F_WAKE, 900);
}
/* each frame before the eyes: the tummy, the day, Alexa coming and going, and what it does by itself */
void persona(struct scene *s, int m, const struct tm *tm, int bedtime, int sleepy)
{
    int idle = m == M_IDLE;
    if (!fun.touch_at) fun.touch_at = s->now;
    if (fun.day != tm->tm_yday + 1) { fun.day = tm->tm_yday + 1; fun.plays = 0; }
    if (!fun.full_at) fun.full = 0.6f;
    else if (!bedtime) fun.full = fmaxf(0, fun.full - (float)(s->now - fun.full_at) / (EMPTY_HRS * 3600000));
    fun.full_at = s->now;
    int playing = s->music && s->mstate == 1;
    if (playing && !fun.was_playing && idle && !sleepy && !bedtime && s->now >= fun.until) mood(s, F_WAKE, 900);   /* music on: it perks up */
    fun.was_playing = playing;
    if (m != fun.last_m) {                                      /* Alexa done talking: a little nod */
        if (fun.last_m == M_TALK && idle) mood(s, F_NOD, 950);
        fun.last_m = m; fun.m_at = s->now;
    }
    int out = treat_out(s, bedtime);
    if (out && !fun.shown) fun.shown_at = s->now;               /* (just out: it pops up) */
    fun.shown = out;
    if (!idle) { fun.touch_at = s->now; return; }               /* (talked to: not bored) */
    if (sleepy) { fun.slept = 1; return; }
    if (fun.slept && !bedtime) {                                /* morning: a stretch and a yawn, and hungry for breakfast */
        fun.slept = 0; fun.full = fminf(fun.full, 0.25f); mood(s, F_STRETCH, 3200); return;
    }
    int free = s->now >= fun.until && !fun.pw_on && !fun.game_at && !fun.follow && !fun.treat_held;
    if (fun.burp_at && s->now >= fun.burp_at && free) { fun.burp_at = 0; mood(s, F_BURP, 1100); return; }
    if (!free || bedtime) return;                               /* (woken at night: nothing of its own) */
    int mins = tm->tm_hour * 60 + tm->tm_min;
    if (mins >= 19 * 60 + 15) {                                 /* evening: getting sleepy, a yawn now and then */
        if (!fun.yawn_at || fun.yawn_at > s->now + 90000) fun.yawn_at = s->now + 15000;
        if (s->now >= fun.yawn_at) { mood(s, F_YAWN, 2400); fun.yawn_at = s->now + 35000 + (long long)(frand(s) * 35000); }
    } else if (s->now - fun.touch_at > BORED_MS && !(s->music && s->mstate == 1)) {   /* nobody about: bored */
        if (s->now >= fun.bored_at) {
            static const int what[] = { F_YAWN, F_LOOK, F_WHISTLE, F_DOZE };
            int k = (int)(frand(s) * 4) % 4;
            mood(s, what[k], k == 0 ? 2400 : 3000);
            fun.bored_at = s->now + 20000 + (long long)(frand(s) * 15000);
        }
    }
}
long long persona_due(struct scene *s)   /* the next thing it does by itself, for a frame then */
{
    long long d = 0;
    soon(&d, fun.burp_at, s->now); soon(&d, fun.yawn_at, s->now); soon(&d, fun.offer_until, s->now);   /* (the snack going back) */
    if (s->now - fun.touch_at > BORED_MS) soon(&d, fun.bored_at, s->now);
    if (fun.full < PECKISH) soon(&d, s->now - s->now % 7000 + 7000, s->now);   /* hungry: licking its lips */
    return d;
}
#ifdef FACE_TEST
/* tools/facelive's page: hours of a day in a click ("ft hungry", "ft full", "ft bored", "ft away", "ft fav", "ft plays N",
 * "ft door [K [K2 [GAIT]]]": the magic door now, and who comes out: K2 -1 alone) */
void face_test(struct scene *s, const char *l);
void face_test(struct scene *s, const char *l)
{
    if (!strcmp(l, "hungry")) fun.full = 0.1f;
    else if (!strcmp(l, "full")) fun.full = 0.95f;
    else if (!strcmp(l, "bored")) { fun.touch_at = s->now - BORED_MS - 1000; fun.bored_at = 0; fun.until = 0; }
    else if (!strcmp(l, "away")) fun.touch_at = s->now - AWAY_MS - 1000;
    else if (!strcmp(l, "fav")) fun.fav[fun.treat_kind] = 9;
    else if (!strncmp(l, "plays ", 6)) fun.plays = (int)strtol(l + 6, NULL, 10);
    else if (!strncmp(l, "door", 4) || !strncmp(l, "visit", 5)) {   /* "door [K [K2 [GAIT]]]": the door now, and who comes out of
                                                                 * it; "visit ...": the same, opened at once */
        int now = l[0] == 'v';
        char *p = (char *)l + (now ? 5 : 4);
        fun.door_side = fun.door_side == 1 ? -1 : 1; fun.door_at = s->now; fun.door_open_at = 0; fun.pw_start = 0;
        tst_kind = *p ? (int)strtol(p, &p, 10) : -1; tst_two = *p ? (int)strtol(p, &p, 10) : -2; tst_gait = *p ? (int)strtol(p, &p, 10) : -1;
        if (now) door_tap(s);
    }
}
#endif
