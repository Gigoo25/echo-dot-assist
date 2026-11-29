/* The face's own parts, shared between its files (not for the rest of the UI: that is ui.h):
 *   face.c           the face: the core's patterns, the eyes and mouth, play, the clock, the themes picked by date
 *   face_draw.c      the shapes everything is drawn with, each taking the next id of the range ids() set
 *   face_persona.c   its personality: a tummy, mornings and evenings, boredom, remembering who plays
 *   face_princess.c  the princesses: the figures, their companions, a visit out of the magic door
 *   face_scenes.c    the feasts' pictures, the falling things, the hats, the treats */
#ifndef FACE_INT_H
#define FACE_INT_H
#include "ui.h"
#include <math.h>
#include <time.h>

/* what the face shows, first wins */
enum { M_IDLE, M_RESET, M_CALL_IN, M_CALL_OUT, M_CALL, M_LISTEN, M_THINK, M_TALK, M_TIMER, M_ERROR, M_MUTE, M_DND,
       M_IDENTIFY, M_LOGIN, M_PLUGIN, M_PAIRING, M_SETUP };

/* Themes picked on the Echo itself, from the date and the hour (face.c theme()) */
enum { T_NONE, T_NEWYEAR, T_EPIPHANY, T_VALENTINE, T_PATRICK, T_PALM, T_EASTER, T_PENTECOST, T_JULY4, T_HALLOWEEN,
       T_THANKS, T_ADVENT, T_CHRISTMAS };
enum { S_ANGEL, S_ROAD, S_TOWN, S_SHEPHERDS, S_STAR, S_NATIVITY };

/* play: the moods a finger (or the face itself) sets off */
enum { F_NONE, F_WINK_L, F_WINK_R, F_SMILE, F_GIGGLE, F_DIZZY, F_HEARTS, F_SURPRISE, F_WAKE, F_TICKLE, F_CROSS, F_SNEEZE,
       F_MUNCH, F_CHEER, F_FULL, F_BURP, F_STRETCH, F_YAWN, F_NOD, F_LOOK, F_WHISTLE, F_DOZE,
       F_WAVE, F_CONTENT, F_GRUMPY };
#define GAME_MS 20000
#define NGAME 8
#define RX(px, py) (x + (px) * c - (py) * sn)   /* a point turned by the angle whose cos, sin are c, sn, about x, y */
#define RY(px, py) (y + (px) * sn + (py) * c)
static const uint32_t bright[] = { 0xFF5C8A, 0xFFD23F, 0x3EC1D3, 0x7BE07B, 0xB388FF };   /* confetti, the game's pops */

struct face_fun {
    int mood; long long mood_at, until;
    long long taps[10]; int ntap;
    int follow; float fx, fy;
    float lastx; int dir; long long revs[8];             /* tickle: the finger turning back and forth */
    long long game_at, end_until; int score;            /* the catch game */
    struct { float x, y, v, ph; long long pop_at; int alive; } item[NGAME];
    int treat_held; float tx, ty; long long treat_back;  /* the treat, held, or eaten until treat_back */
    int held_long;                                      /* an eye held (heart eyes): its letting go is no tap */
    int treat_kind, treat_th, need_pick;                /* the treat out now, for which theme */
    float sep;                                          /* the eyes' distance */
    int ambient;                                        /* decorations moving: frames now and then */
    int pw_kind, pw_dir; long long pw_start, pw_dur;   /* a princess visiting: which, which way, since when, how long */
    int pw_on, pw_phase; float pw_x, pw_from;                   /* one on screen now, where (fraction of w) for the eyes to follow */
    int pw_gait, pw_two, pw_gift, pw_waved;                     /* how she walks, a friend along (-1 none), a kiss for the face */
    int door_side; long long door_at, door_open_at, door_next;  /* the magic door: which side (0 none), up since, opened, the next */
    float full; long long full_at, meter_until, burp_at;        /* its tummy: 0 hungry .. 1 full, worked out at full_at */
    int fav[24];                                                /* each treat, how often eaten: the favourite */
    long long offer_until, shown_at; int shown;                 /* the treat out only when hungry or asked for (the hearts tapped) */
    long long touch_at, bored_at, yawn_at; int plays, day, hello;   /* last played with; today's plays (day: tm_yday + 1); a hello due */
    int last_m, slept, was_playing; long long m_at;                          /* the face's state before, since when; asleep before */
};
extern struct face_fun fun;
extern int tst_kind, tst_two, tst_gait;   /* the test page's pick for the next visit (none: chance) */

/* face.c: the moods, the clock, the themes by date */
void soon(long long *due, long long t, long long now);
int story(int left);
void mood(struct scene *s, int m, long long ms);

/* face_draw.c: the shapes (each the next id of ids()) */
void ids(int from, int to);
void zoom(float x, float y, float k);
void zoom_off(void);
void d_rect(struct scene *s, float x0, float y0, float x1, float y1, float r, uint32_t rgb, int a);
void d_dot(struct scene *s, float x, float y, float r, uint32_t rgb, int a);
void d_tri(struct scene *s, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t rgb, int a);
void d_quad(struct scene *s, float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t rgb, int a);
void d_seg(struct scene *s, float x0, float y0, float x1, float y1, float wd, uint32_t rgb, int a);
void d_arc(struct scene *s, float x, float y, float r, float t, float a0, float a1, uint32_t rgb, int a);
void heart(struct scene *s, float x, float y, float r, uint32_t rgb);
void sparkle(struct scene *s, float x, float y, float r, uint32_t rgb);
void snowflake(struct scene *s, float x, float y, float r);
void shamrock(struct scene *s, float x, float y, float r);
void leaf(struct scene *s, float x, float y, float r, float ang, uint32_t rgb);
void flame(struct scene *s, float x, float y, float r);
void egg(struct scene *s, float x, float y, float r, uint32_t rgb, uint32_t band);
void burst(struct scene *s, float x, float y, float r, uint32_t rgb, int a);
void person(struct scene *s, float x, float g, float ht, uint32_t robe, uint32_t cloth, int beard);

/* face_persona.c: its tummy, its day, being played with */
int hungry(int bedtime);
int treat_out(struct scene *s, int bedtime);
int fav_treat(int k);
void feed(struct scene *s, int k);
int coming_back(struct scene *s, int ev);
void welcome(struct scene *s);
void persona(struct scene *s, int m, const struct tm *tm, int bedtime, int sleepy);
long long persona_due(struct scene *s);

/* face_princess.c: the princesses and the magic door */
int princess_update(struct scene *s, int allow);
void princess_draw(struct scene *s);
void door_update(struct scene *s, int allow);
float door_x(struct scene *s);
void door_draw(struct scene *s);
void door_tap(struct scene *s);

/* face_scenes.c: the feasts' pictures, the hats, the treats */
void falling_one(struct scene *s, int kind, int i, float x, float y, float r);
void particles(struct scene *s, int th);
void decor(struct scene *s, int th, int week, int left);
void wear(struct scene *s, int th, float cx, float cy, float sep, float top);
int treat_set(int th, const unsigned char **l);
void fan(struct scene *s, float x, float y, float rx, float ry, float a0, float a1, int n, uint32_t rgb);
void treat(struct scene *s, int k, float x, float y);
int game_kind(int th);

#endif
