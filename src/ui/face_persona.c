/* See face_int.h: the face's own personality, a little pet's: a tummy to fill, mornings and evenings, boredom when
 * nobody is about, a hello for whoever comes back. */
#include "face_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- its own personality: a tummy, mornings and evenings, boredom, remembering who plays ---- */
#define PECKISH 0.3f                    /* below this: hungry */
#define EMPTY_HRS 16.0f                 /* full to empty, awake (asleep at night: no hungrier): hungry at meals, not between */
#define DINNER (17 * 60 + 30)           /* meals: breakfast as it wakes, dinner at half past five */
#define BORED_MS (3 * 60000)            /* untouched this long by day: bored */
#define AWAY_MS (5 * 60000)             /* back after this long: a hello */
#define POO_AFTER_MS 45000              /* a treat eaten: a poop 45 to 90 s later */
#define POO_NEXT_MS 30000               /* several owed: one every 30 s */
int hungry(int bedtime) { return fun.wants && !bedtime; }   /* hungry once under PECKISH, until full again: several treats */
int treat_out(struct scene *s, int bedtime)      /* the treat on screen: held, or hungry, or a snack asked for; never at night */
{
    if (fun.treat_held) return 1;
    if (fun.sick) return !bedtime && s->now >= fun.treat_back;   /* poorly: the medicine out */
    if (fun.dirt > SPONGE_AT) return 0;                         /* grubby: the sponge's turn first */
    return !bedtime && s->now >= fun.treat_back && (fun.wants || s->now < fun.offer_until);
}
int fav_treat(int k)             /* eaten at least twice, and more than any other */
{
    if (k < 0 || k >= NTREAT || fun.fav[k] < 2) return 0;
    for (int i = 0; i < NTREAT; i++) if (i != k && fun.fav[i] >= fun.fav[k]) return 0;
    return 1;
}
void feed(struct scene *s, int k)        /* a treat in the mouth: munched, the tummy fuller, a burp when full */
{
    fun.full = fminf(1, fun.full + 0.25f); fun.meter_until = s->now + 4500;   /* a heart a treat: four from empty */
    if (fun.full >= PET_FULL) { fun.burp_at = s->now + 2700; fun.wants = 0; }
    if (k >= 0 && k < NTREAT) fun.fav[k]++;
    happy_add(s, 0.06f); fun.dirt = fminf(1, fun.dirt + 0.03f);   /* glad, and a messy eater */
    if (++fun.eaten < 2) return;                                /* what goes in comes out: a poop a while after every second treat */
    fun.eaten = 0; fun.poo_owed++;
    if (!fun.poo_due) fun.poo_due = s->now + POO_AFTER_MS + (long long)(frand(s) * POO_AFTER_MS);
}
/* the poops: one a while after every second treat, where neither the music's bar, the pouch, the door nor the hearts
 * are; a bag from the dispenser picks one up, and the bag goes in the trash can.  Left lying about, it pulls a face now and
 * then, and it eats nothing until every one is in the trash */
int poo_count(void)                      /* poops lying bare */
{
    int n = 0;
    for (int i = 0; i < NPOO; i++) n += fun.poo[i].out == 1;
    return n;
}
int poo_left(void)                       /* and bagged ones not in the trash yet */
{
    int n = 0;
    for (int i = 0; i < NPOO; i++) n += fun.poo[i].out != 0;
    return n;
}
void poo_at(struct scene *s, int i, float *x, float *y)
{
    static const float at[NPOO][2] = { { 0.16f, 0.88f }, { 0.12f, 0.70f }, { 0.89f, 0.60f } };   /* (above the pouch) */
    *x = at[i][0] * s->w; *y = at[i][1] * s->h;
}
void poo_bag(struct scene *s, int i)
{
    if (i < 0 || i >= NPOO || fun.poo[i].out != 1) return;
    fun.poo[i].out = 2; fun.poo[i].at = s->now;
    mood(s, F_SMILE, 700);
    if (!poo_count()) fun.yuck_at = 0;
}
void poo_trash(struct scene *s, int i)
{
    if (i < 0 || i >= NPOO || fun.poo[i].out != 2) return;
    fun.poo[i].out = 0; fun.poo_gone = i; fun.poo_gone_at = s->now;
    mood(s, poo_left() ? F_SMILE : F_CHEER, poo_left() ? 700 : 1400);   /* all in the trash: a happy wiggle */
    happy_add(s, 0.04f);
}
static void poo_drop(struct scene *s)
{
    int free[NPOO], n = 0;
    for (int i = 0; i < NPOO; i++) if (!fun.poo[i].out) free[n++] = i;
    if (!n) return;                                             /* no room: it waits until one is cleaned up */
    int i = free[(int)(frand(s) * n) % n];
    fun.poo[i].out = 1; fun.poo[i].at = s->now;
    if (--fun.poo_owed > 0) fun.poo_due = s->now + POO_NEXT_MS; else fun.poo_due = 0;
    mood(s, F_SURPRISE, 900);                                   /* oops */
    if (!fun.yuck_at) fun.yuck_at = s->now + 6000;
}
/* a finger on the face: was it away a while (a hello after), and one more play today */
int coming_back(struct scene *s, int ev)
{
    if (fun.touch_at && s->now - fun.touch_at > AWAY_MS) fun.hello = 1;   /* (the hello on the touch's end: a press comes as a drag) */
    fun.touch_at = s->now;
    int done = ev == EV_TAP || ev == EV_DROP || ev == EV_LONG;
    if (done) { fun.plays++; happy_add(s, 0.01f); }
    if (!done || !fun.hello) return 0;
    fun.hello = 0;
    return 1;
}
void welcome(struct scene *s)            /* played with a lot today: a happy bounce; else it perks up */
{
    if (fun.mood == F_PET || fun.mood == F_MUNCH || fun.mood == F_FULL || fun.mood == F_DIZZY || fun.mood == F_HEARTS) return;
    if (fun.plays >= 8) mood(s, F_JOY, 2300); else mood(s, F_WAKE, 900);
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
    {                                                           /* meal times: twice a day it wants a whole meal */
        int mins = tm->tm_hour * 60 + tm->tm_min, meal = mins >= DINNER ? 2 : 1, key = (tm->tm_yday + 1) * 4 + meal;
        if (!bedtime && fun.meal_key != key) {
            if (fun.meal_key && (meal == 2 || !fun.slept)) { fun.full = fminf(fun.full, 0.05f); fun.wants = 1; }   /* (breakfast: the morning's below); four treats */
            fun.meal_key = key;
        }
    }
    if (fun.full < PECKISH) fun.wants = 1; else if (fun.full >= PET_FULL) fun.wants = 0;
    int playing = s->music && s->mstate == 1;
    if (playing && !fun.was_playing) fun.groove_seed = (int)(frand(s) * (G_COUNT - 1));   /* each song its own order of grooves */
    if (playing && !fun.was_playing && idle && !sleepy && !bedtime && s->now >= fun.until) mood(s, F_WAKE, 900);   /* music on: it perks up */
    fun.was_playing = playing;
    if (m != fun.last_m) {                                      /* Alexa done talking: a little nod */
        if (fun.last_m == M_TALK && idle) mood(s, F_NOD, 950);
        fun.last_m = m; fun.m_at = s->now;
    }
    int out = treat_out(s, bedtime);
    if (out && !fun.shown) fun.shown_at = s->now;               /* (just out: it pops up) */
    fun.shown = out;
    care_update(s, idle, bedtime, sleepy);
    if (!idle) { fun.touch_at = s->now; return; }               /* (talked to: not bored) */
    if (sleepy) { fun.slept = 1; return; }
    if (fun.slept && !bedtime) {                                /* morning: a stretch and a yawn, and hungry for breakfast */
        fun.slept = 0; fun.full = fminf(fun.full, 0.05f); fun.wants = 1; mood(s, F_STRETCH, 3200); return;
    }
    int free = s->now >= fun.until && !fun.pw_on && !fun.game_at && !fun.follow && !fun.treat_held;
    if (fun.burp_at && s->now >= fun.burp_at && free) { fun.burp_at = 0; mood(s, F_BURP, 1100); return; }
    if (!free || bedtime || s->down) return;                               /* (woken at night: nothing of its own) */
    if (fun.sick) {                                             /* poorly: a sneeze or a sigh now and then, nothing else */
        if (s->now >= fun.cough_at) {
            mood(s, frand(s) < 0.6f ? F_SNEEZE : F_SIGH, 1800);
            fun.cough_at = s->now + 12000 + (long long)(frand(s) * 10000);
        }
        return;
    }
    /* Follow through only if nothing else took its place. Never replay a reaction after a long absence. */
    if (s->now - fun.until < 400) {
        if (fun.mood == F_MUNCH) { mood(s, F_TASTE, 850); return; }
        if (fun.mood == F_TASTE || fun.mood == F_BURP) { mood(s, F_BLISS, 1500); return; }
        if (fun.mood == F_JOY) { mood(s, F_CONTENT, 1000); return; }
        if (fun.mood == F_PET) { mood(s, F_BLISS, 2000); return; }
    }
    if (fun.poo_owed && fun.poo_due && s->now >= fun.poo_due && poo_left() < NPOO) { poo_drop(s); return; }
    if (poo_count() && fun.yuck_at && s->now >= fun.yuck_at) {  /* left lying about: yuck, sooner the more there are */
        mood(s, F_YUCK, 1800);
        fun.yuck_at = s->now + (12000 + (long long)(frand(s) * 10000)) / poo_count();
        return;
    }
    int mins = tm->tm_hour * 60 + tm->tm_min;
    if (mins >= 19 * 60 + 15) {                                 /* evening: getting sleepy, a yawn now and then */
        if (!fun.yawn_at || fun.yawn_at > s->now + 90000) fun.yawn_at = s->now + 15000;
        if (s->now >= fun.yawn_at) {
            if (mins >= 19 * 60 + 40 && fun.mood != F_DOZE) mood(s, F_DOZE, 3100);
            else mood(s, F_YAWN, 2400);
            fun.yawn_at = s->now + 35000 + (long long)(frand(s) * 35000);
        }
    } else if (s->now - fun.touch_at > BORED_MS && !(s->music && s->mstate == 1)) {   /* nobody about: bored */
        if (s->now >= fun.bored_at) {
            static const int what[] = { F_YAWN, F_LOOK, F_WHISTLE, F_DOZE, F_FLUTTER, F_WAVE, F_PUPPY, F_TRICK };
            int k = (int)(frand(s) * 8) % 8;
            if (what[k] == fun.mood) k = (k + 1) % 8;
            int next = what[k];
            if (next == F_TRICK && fun.plays < 4) next = F_SHY;
            mood(s, next, next == F_FLUTTER ? 4400 : next == F_YAWN ? 2400 : 3000);
            fun.bored_at = s->now + 20000 + (long long)(frand(s) * 15000);
        }
        return;
    }
    /* by day, now and then something of its own: a look about, a tilt of the head, shy, hiccups; with music it sings along */
    /* how happy it is shows here too: glad, more often and brighter; sad, sighs and looks about for someone */
    if (!fun.fidget_at) fun.fidget_at = s->now + 20000 + (long long)(frand(s) * 25000);
    if (s->now >= fun.fidget_at && mins < 19 * 60 + 15) {
        static const int quiet[] = { F_LOOK, F_CURIOUS, F_CURIOUS, F_SHY, F_WHISTLE, F_CONTENT, F_WINK_L, F_WINK_R, F_HICCUP, F_SNEEZE };
        static const int glad[] = { F_CHEER, F_CONTENT, F_WHISTLE, F_WINK_L, F_WINK_R, F_CURIOUS, F_SHY, F_GIGGLE };
        static const int sad[] = { F_SIGH, F_SIGH, F_LOOK, F_SHY };
        static const int music[] = { F_SING, F_SING, F_SING, F_CONTENT, F_WINK_R, F_CURIOUS };
        const int *l = playing ? music : fun.happy > 0.8f ? glad : fun.happy < 0.3f ? sad : quiet;
        int k, n = playing ? 6 : fun.happy > 0.8f ? 8 : fun.happy < 0.3f ? 4 : 10;
        k = l[(int)(frand(s) * n) % n];
        if (k == F_LOOK && !poo_count() && !playing && frand(s) < 0.5f) k = F_FLUTTER;
        if (k == F_WINK_R && fun.plays >= 4) k = F_TRICK;
        if (k == F_CURIOUS && fun.wants) k = F_PUPPY;
        if (k == F_HICCUP && frand(s) < 0.5f) k = F_LOOK;       /* hiccups: rarer */
        mood(s, k, k == F_FLUTTER ? 4400 : k == F_HICCUP ? 4200 : k == F_SING ? 3500 : k == F_SNEEZE ? 1600 : k == F_SIGH ? 1800 : k == F_WINK_L || k == F_WINK_R ? 450 : 2400);
        fun.fidget_at = s->now + (long long)((25000 + frand(s) * 30000) * (fun.happy > 0.8f ? 0.6f : 1));
    }
}
long long persona_due(struct scene *s)   /* the next thing it does by itself, for a frame then */
{
    long long d = 0;
    soon(&d, fun.burp_at, s->now); soon(&d, fun.yawn_at, s->now); soon(&d, fun.offer_until, s->now);   /* (the snack going back) */
    if (s->now - fun.touch_at > BORED_MS) soon(&d, fun.bored_at, s->now);
    if (fun.wants) soon(&d, s->now - s->now % 7000 + 7000, s->now);   /* hungry: licking its lips */
    if (fun.poo_owed) soon(&d, fun.poo_due, s->now);
    soon(&d, care_due(s), s->now);
    if (poo_count()) soon(&d, fun.yuck_at, s->now);
    soon(&d, fun.fidget_at, s->now);
    soon(&d, fun.warm_until, s->now);
    if (fun.breathing) soon(&d, s->now - s->now % 200 + 200, s->now);
    return d;
}
#ifdef FACE_TEST
/* tools/facelive's page: hours of a day in a click ("ft hungry", "ft full", "ft bored", "ft away", "ft fav", "ft poo", "ft plays N",
 * "ft dirty", "ft sick", "ft sad", "ft glad", "ft door [K [K2 [GAIT]]]": the magic door now, and who comes out: K2 -1 alone) */
void face_test(struct scene *s, const char *l);
void face_test(struct scene *s, const char *l)
{
    if (!strcmp(l, "hungry")) fun.full = 0.1f;
    else if (!strcmp(l, "full")) { fun.full = 0.95f; fun.wants = 0; fun.offer_until = 0; }
    else if (!strcmp(l, "bored")) { fun.touch_at = s->now - BORED_MS - 1000; fun.bored_at = 0; fun.until = 0; }
    else if (!strcmp(l, "away")) fun.touch_at = s->now - AWAY_MS - 1000;
    else if (!strcmp(l, "fav")) fun.fav[fun.treat_kind] = 9;
    else if (!strcmp(l, "clean")) {                             /* (the preview's checks: everything back to a calm, fed pet) */
        memset(fun.poo, 0, sizeof fun.poo); fun.poo_owed = 0; fun.sick = 0; fun.dirt = 0; fun.full = 0.95f; fun.wants = 0;
        fun.offer_until = 0; fun.tucked = 0; fun.until = 0; fun.happy = 0.7f; fun.bag_held = 0; fun.carry = 0; fun.pw_start = 0;
        fun.door_side = 0; fun.game_at = 0; fun.mood = F_NONE; fun.warm_until = 0; fun.burp_at = 0; fun.slept = 0;
    }
    else if (!strncmp(l, "mood ", 5)) {
        static const int moods[] = { F_PUPPY, F_TRICK, F_BLISS, F_CURIOUS, F_JOY, F_SHY, F_FLUTTER, F_DOZE };
        int i = (int)clampf(strtol(l + 5, NULL, 10), 0, 7);
        mood(s, moods[i], moods[i] == F_FLUTTER ? 4400 : 3000);
    }
    else if (!strncmp(l, "dream ", 6)) {
        fun.dream_kind = (int)clampf(strtol(l + 6, NULL, 10), 0, 2);
        fun.dream_at = s->now;
    }
    else if (!strcmp(l, "dirty")) fun.dirt = 0.85f;
    else if (!strcmp(l, "sick")) { fun.sick = 1; fun.sick_at = s->now; fun.cough_at = s->now + 3000; fun.immune_until = 0; fun.until = 0; }
    else if (!strcmp(l, "sad")) happy_add(s, 0.12f - fun.happy);
    else if (!strcmp(l, "glad")) happy_add(s, 0.95f - fun.happy);
    else if (!strcmp(l, "dinner")) { fun.meal_key = 1; fun.full = 0.9f; }   /* (with "at ... 17 31": dinner time comes) */
    else if (!strcmp(l, "poo")) { fun.poo_owed++; fun.poo_due = s->now; fun.until = 0; }
    else if (!strncmp(l, "plays ", 6)) fun.plays = (int)strtol(l + 6, NULL, 10);
    else if (!strncmp(l, "door", 4) || !strncmp(l, "visit", 5)) {   /* "door [K [K2 [GAIT]]]": the door now, and who comes out of
                                                                 * it; "visit ...": the same, opened at once */
        int now = l[0] == 'v';
        char *p = (char *)l + (now ? 5 : 4);
        fun.door_side = corner_busy(s, 1) ? -1 : corner_busy(s, -1) ? 1 : fun.door_side == 1 ? -1 : 1; fun.door_at = s->now; fun.door_open_at = 0; fun.pw_start = 0;
        fun.door_dust = !now; fun.door_hidden = 0;              /* ("door": its dust first, as by day) */
        tst_kind = *p ? (int)strtol(p, &p, 10) : -1; tst_two = *p ? (int)strtol(p, &p, 10) : -2; tst_gait = *p ? (int)strtol(p, &p, 10) : -1;
        if (now) door_tap(s);
    }
}
#endif
