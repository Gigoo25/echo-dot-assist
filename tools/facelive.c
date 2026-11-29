/* The Echo Show's face, live on the PC: the same scene.c, face.c and gfx.c as tools/uishot.c, driven by lines on
 * stdin, the frames out on stdout as raw RGBA.  tools/facelive.py puts it in a browser.
 *   f                  advance to now and write a frame (W*H*4 bytes)
 *   d|m|u X Y          a finger down, moved, up
 *   at Y M D H MI      the wall clock pinned (the themes go by it); "at 0" lets it run
 *   anything else      to the scene as hassmic would send it, e.g. "p+ active-start 0", "p- active-start"
 */
#define main uishot_main
#include "uishot.c"
#undef main
#include <sys/time.h>

static long long wall_ms(void) { struct timeval tv; gettimeofday(&tv, NULL); return tv.tv_sec * 1000LL + tv.tv_usec / 1000; }

int main(int argc, char **argv)
{
    const char *fd = argc > 1 ? argv[1] : "fonts";
    char p0[512], p1[512]; snprintf(p0, sizeof p0, "%s/Roboto-Regular.ttf", fd); snprintf(p1, sizeof p1, "%s/Roboto-Bold.ttf", fd);
    if (FT_Init_FreeType(&ft) || FT_New_Face(ft, p0, 0, &face[0]) || FT_New_Face(ft, p1, 0, &face[1])) {
        fprintf(stderr, "facelive: no fonts in %s\n", fd); return 1;
    }
    out = "/tmp";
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
        else if (l[0]) line("%s", l);
        frame();
    }
    return 0;
}
