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
       F_WAVE, F_CONTENT, F_GRUMPY, F_YUCK,
       F_CURIOUS, F_SHY, F_HICCUP, F_SING, F_PET, F_BATH, F_SIGH, F_PUPPY, F_TRICK, F_BLISS, F_JOY, F_FLUTTER, F_TASTE, F_EAGER };
/* the music's grooves, one after another while it plays (face.c eyes()) */
enum { G_NONE, G_BOP, G_SWAY, G_TILT, G_BLISS, G_BANG, G_COUNT };
#define NTREAT 40                               /* treat kinds (face_scenes.c TK_*) at most */
#define PET0 (ID_PET - ID_FACE)                 /* ids(PET0 + n, ...): the pet's own block of ids */
/* the pouch at the bottom right holds one thing at a time, in turn: medicine when poorly, then the sponge when
 * grubby, then food (and nothing while a poop or a bag is out: the bags first) */
#define POUCH_X 0.915f
#define POUCH_Y 0.80f                                           /* its mouth (fractions of the screen) */
#define SPONGE_AT 0.3f                                          /* grubbier than this: the sponge's turn */
enum { PI_NONE, PI_MED, PI_SPONGE, PI_TREAT };
#define NPUFF 12                                /* bubbles and purred hearts in the air at once */
#define NPOO 3                                  /* poops on screen at most, each in a place of its own */
#define PET_FULL 0.95f
#define STAR_GOAL 3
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
    long long game_at, end_until; int score, stars;     /* the catch game */
    struct { float x, y, v, ph; long long pop_at; int alive; } item[NGAME];
    int treat_held; float tx, ty; long long treat_back;  /* the treat, held, or eaten until treat_back */
    int held_long;                                      /* an eye held (heart eyes): its letting go is no tap */
    int treat_kind, treat_th, need_pick;                /* the treat out now, for which theme */
    float sep;                                          /* the eyes' distance */
    long long warm_until; int breathing;                 /* a smile after care; small breaths between glances */
    int ambient;                                        /* decorations moving: frames now and then */
    int pw_kind, pw_dir; long long pw_start, pw_dur;   /* a princess visiting: which, which way, since when, how long */
    int pw_on, pw_phase; float pw_x, pw_from;                   /* one on screen now, where (fraction of w) for the eyes to follow */
    int pw_gait, pw_two, pw_gift, pw_waved;                     /* how she walks, a friend along (-1 none), a kiss for the face */
    int moon_up;                                        /* the lights-out moon is up: a theme draws no moon of its own */
    int door_side; long long door_at, door_open_at, door_next;  /* the magic door: which side (0 none), up since, opened, the next */
    int door_dust, door_hidden;                                 /* only its magic dust so far (tapped: the door); kept out of sight */
    float full; long long full_at, meter_until, burp_at;        /* its tummy: 0 hungry .. 1 full, worked out at full_at */
    int fav[NTREAT];                                            /* each treat, how often eaten: the favourite */
    int groove, groove_seed; long long fidget_at;               /* the groove now (G_*), its order; the next fidget of its own */
    int wants, eaten;                                           /* hungry: treats until full; treats since the last poop */
    long long offer_until, shown_at; int shown;                 /* the treat out only when hungry or asked for (the hearts tapped) */
    long long touch_at, bored_at, yawn_at; int plays, day, hello;   /* last played with; today's plays (day: tm_yday + 1); a hello due */
    int last_m, slept, was_playing; long long m_at;                          /* the face's state before, since when; asleep before */
    struct { long long at; int out; } poo[NPOO];                /* what it left behind (out 1 a poop, 2 bagged), since when */
    int poo_owed, poo_gone; long long poo_due, poo_gone_at, yuck_at;   /* poops still to come, the next; the last bagged, when */
    int bag_held, carry; float bx, by; long long hint_at;       /* a poop bag carried from the dispenser, or a bagged poop (carry: slot + 1) */
    int can; long long can_at, can_hint_at;                     /* the trash can up (or going), since when; its nudge */
    int armed, lift; long long armed_at;                        /* by taps: a bag out of the dispenser, a bagged poop lifted (slot + 1) */
    int pouch; long long pouch_at;                              /* the pouch up (or going), since when it came or went */
    int meal_key;                                               /* the last meal served: day * 4 + 1 breakfast, 2 dinner */
    /* face_care.c: how happy it is, how grubby, poorly or not, tucked in for the night, petted */
    float happy; long long happy_at, care_at, happy_pulse;      /* 0 sad .. 1 glad; last worked out; a change shown */
    float dirt; long long clean_at, auto_until;                 /* 0 clean .. 1 filthy; bathed (a sparkle); a tapped sponge's scrub */
    int sponge, sponge_held, sponge_armed; long long sponge_at, armed_at2, puff_at;   /* the sponge out, carried, tapped out */
    float spx, spy, scx, scy;                                   /* the sponge carried; the scrub's last point */
    struct { float x, y, r; long long at; int heart; } puff[NPUFF]; int npuff;   /* bubbles, purred hearts */
    int sick; long long sick_at, immune_until, cheer_at, cough_at;   /* poorly since; well again for a while after medicine */
    int tucked, night_day; long long tuck_at, night_visit_at, night_smile_until;   /* lights out; tonight's goodnight visit */
    long long dream_at; int dream_kind;                         /* next thought bubble, and what is in it */
    int petting; float pet_x, pet_y, pet_dist; long long pet_heart_at, pet_happy_at;   /* a stroke above the eyes */
    float hearts_q, happy_q;                                    /* the meters slid in (0 away .. 1 shown): only while wanted */
    float aside_l, aside_r;                                     /* the theme's pictures stepped aside, each side 0..1 */
    int pw_treat, pw_fed, pw_dance, pw_night;                   /* a visit's treat for it, given; dancing to the music; goodnight */
};
extern struct face_fun fun;
extern int tst_kind, tst_two, tst_gait;   /* the test page's pick for the next visit (none: chance) */

/* face.c: the moods, the clock, the themes by date */
void soon(long long *due, long long t, long long now);
int story(int left);
void mood(struct scene *s, int m, long long ms);
extern time_t face_time_override;
void face_tm(struct tm *tm);

/* face_draw.c: the shapes (each the next id of ids()) */
void ids(int from, int to);
void zoom(float x, float y, float k);
void zoom_off(void);
void aside_measure(float w);
void aside(float w, float h, float left, float right);
void aside_off(void);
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
int poo_count(void);
int poo_left(void);
void poo_at(struct scene *s, int i, float *x, float *y);
void poo_bag(struct scene *s, int i);
void poo_trash(struct scene *s, int i);

/* face_care.c: happiness, bath, sickness and medicine, lights out, petting */
void happy_add(struct scene *s, float d);
void care_update(struct scene *s, int idle, int bedtime, int sleepy);
void care_morning(struct scene *s, int night, int mins);
long long care_due(struct scene *s);
int care_moving(struct scene *s);
void care_puff(struct scene *s, float x, float y, int heart);
int dream_draw(struct scene *s);
void care_draw(struct scene *s, int bedtime, int sleepy, float cx, float cy, uint32_t c);
void care_meter(struct scene *s, float x);
int care_attention(struct scene *s);
void care_dim(struct scene *s);
void care_hits(struct scene *s, int bedtime, float cx, float cy);
int care_act(struct scene *s, int arg, int ev, float px, float py);
void care_cure(struct scene *s);
int pouch_item(struct scene *s, int bedtime);
void sponge_draw(struct scene *s, float x, float y, float r);
void medicine(struct scene *s, float x, float y, float r);
int moon_shown(struct scene *s, int mins, int night);
int coming_back(struct scene *s, int ev);
void welcome(struct scene *s);
void persona(struct scene *s, int m, const struct tm *tm, int bedtime, int sleepy);
long long persona_due(struct scene *s);

/* face_princess.c: the princesses and the magic door */
int princess_update(struct scene *s, int allow);
void princess_draw(struct scene *s);
float princess_cover(struct scene *s);            /* 0..1: a visit walking along the foot, the clock faded under her */
void door_update(struct scene *s, int allow);
float door_x(struct scene *s);
void door_draw(struct scene *s);
void door_tap(struct scene *s);
void princess_night(struct scene *s);
void princess_gift_draw(struct scene *s);
int corner_busy(struct scene *s, int side);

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
