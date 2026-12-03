/* The Echo Show's face, live on the PC: the same scene.c, face.c and gfx.c as tools/uishot.c, driven by lines on
 * stdin, the frames out on stdout as raw RGBA.  tools/facelive.py puts it in a browser.
 *   f                  advance to now and write a frame (W*H*4 bytes)
 *   d|m|u X Y          a finger down, moved, up
 *   at Y M D H MI      the wall clock pinned (the themes go by it); "at 0" lets it run
 *   ft WHAT            face.c's test hooks: hungry, full, bored, away, fav, poo, plays N, door|visit [K [K2 [GAIT]]]
 *   anything else      to the scene as hassmic would send it, e.g. "p+ active-start 0", "p- active-start"
 */
#define main uishot_main
#include "uishot.c"
#undef main
#include <sys/time.h>

/* the miniplayer's buttons, answered as Music Assistant would (queued: the answer comes after the tap, not inside it) */
long long music_pos(const struct scene *s);              /* (src/ui/ui.h: not in uishot.c's headers) */
static char reply_q[4][160]; static int nreply;
static int song;
static void live_send(const char *l)
{
    static const char *songs[][2] = { { "Paranoid Android", "Radiohead" }, { "Let It Go", "Idina Menzel" }, { "Teardrop", "Massive Attack" },
                                      { "How Far I'll Go", "Auli'i Cravalho" }, { "Jóga", "Björk" } };
    int n = (int)(sizeof songs / sizeof songs[0]);
    if (nreply > 2) return;
    if (!strcmp(l, "cmd play")) snprintf(reply_q[nreply++], 160, "mp 1 %lld 240000 1000", music_pos(sc));
    else if (!strcmp(l, "cmd pause")) snprintf(reply_q[nreply++], 160, "mp 2 %lld 240000 1000", music_pos(sc));
    else if (!strcmp(l, "cmd next") || !strcmp(l, "cmd previous")) {
        song = (song + (l[4] == 'n' ? 1 : n - 1)) % n;
        snprintf(reply_q[nreply++], 160, "mt %s\t%s\t", songs[song][0], songs[song][1]);
        snprintf(reply_q[nreply++], 160, "mp 1 0 240000 1000");
    }
}

void face_test(struct scene *s, const char *l);   /* src/ui/face.c, built with -DFACE_TEST */
static long long wall_ms(void) { struct timeval tv; gettimeofday(&tv, NULL); return tv.tv_sec * 1000LL + tv.tv_usec / 1000; }

int main(int argc, char **argv)
{
    const char *fd = argc > 1 ? argv[1] : "fonts";
    char p0[512], p1[512]; snprintf(p0, sizeof p0, "%s/Roboto-Regular.ttf", fd); snprintf(p1, sizeof p1, "%s/Roboto-Bold.ttf", fd);
    if (FT_Init_FreeType(&ft) || FT_New_Face(ft, p0, 0, &face[0]) || FT_New_Face(ft, p1, 0, &face[1])) {
        fprintf(stderr, "facelive: no fonts in %s\n", fd); return 1;
    }
    out = "/tmp"; on_send = live_send;
    fb = calloc((size_t)W * H, 4);
    sc = scene_new(W, H, BAND, &plat, NULL, now);
    scene_top(sc, UI_HOME_PKG, now);
    line("name Echo Show 5 live"); line("home -"); line("h12 1"); line("ev 40");
    run(300);
    long long last = wall_ms();
    unsigned char *rgba = malloc((size_t)W * H * 4);
    char l[1100];
    while (fgets(l, sizeof l, stdin)) {
        l[strcspn(l, "\n")] = 0;
        long long t = wall_ms(), dt = t - last; last = t;
        if (dt > 0 && dt < 5000) { long long end = now + dt; while (now + 16 < end) { now += 16; frame(); } now = end; }
        int x, y, Y, M, D, h, mi;
        if (!strcmp(l, "f")) {
            frame();
            for (int i = 0; i < W * H; i++) { uint32_t p = fb[i]; rgba[4 * i] = p & 255; rgba[4 * i + 1] = p >> 8 & 255; rgba[4 * i + 2] = p >> 16 & 255; rgba[4 * i + 3] = 255; }
            fwrite(rgba, 1, (size_t)W * H * 4, stdout); fflush(stdout);
        } else if (sscanf(l, "d %d %d", &x, &y) == 2) scene_touch(sc, TOUCH_DOWN, x, y, now);
        else if (sscanf(l, "m %d %d", &x, &y) == 2) scene_touch(sc, TOUCH_MOVE, x, y, now);
        else if (sscanf(l, "u %d %d", &x, &y) == 2) scene_touch(sc, TOUCH_UP, x, y, now);
        else if (sscanf(l, "at %d %d %d %d %d", &Y, &M, &D, &h, &mi) == 5) at(Y, M, D, h, mi);
        else if (!strcmp(l, "at 0")) face_time_override = 0;
        else if (!strncmp(l, "ft ", 3)) face_test(sc, l + 3);
        else if (l[0]) line("%s", l);
        for (int i = 0; i < nreply; i++) line("%s", reply_q[i]);
        nreply = 0;
        frame();
    }
    return 0;
}
