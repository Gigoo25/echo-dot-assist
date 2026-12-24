/* The real player loop. Count its wakes, not the test's, even when no music arrives. */
#include <assert.h>
#include <pthread.h>
#include <stdatomic.h>

static atomic_int sleeps, wakes;
static int counted(pthread_cond_t *cv, pthread_mutex_t *mu, const struct timespec *at)
{
    sleeps++;
    int rc = at ? pthread_cond_timedwait(cv, mu, at) : pthread_cond_wait(cv, mu);
    wakes++;
    return rc;
}
#define pthread_cond_wait(cv,mu) counted(cv,mu,NULL)
#define pthread_cond_timedwait counted
#include "sendspin.c"

_Atomic unsigned log_topics_mask;
static atomic_int opens, closes, stuck, padded, played, stale;
void core_music(int src, int on) { (void)src; (void)on; }
int btout_routed(void) { return 0; }
long long btout_latency_us(void) { return 0; }
int duck_active(void) { return 0; }
float settings_duck_gain(void) { return 1; }
void musiclight_feed(const int16_t *p, size_t n, int ch, unsigned hz, long long us)
{ (void)p; (void)n; (void)ch; (void)hz; (void)us; }
int music_open(unsigned hz, unsigned ch) { assert(hz == RATE && ch == CHANNELS); opens++; return 0; }
void music_close(void) { stuck = 0; closes++; }
long long music_prime_us(void) { return 0; }
long long music_steered_us(void) { return MUSIC_UNSTEERED; }
long long music_queued_us(void) { return stuck ? MIXER_TARGET_US + 1000 : 0; }
long long music_ahead_us(void) { return music_queued_us(); }
int music_write(const void *p, size_t n)
{
    assert(n >= 8);
    int sample = ((const int16_t *)p)[n / 4];
    if (!sample) { stuck = 1; padded++; }
    else if (sample < 150) stale++;
    else played++;
    return 0;
}

static void push(unsigned gen, int sample, long long ahead)
{
    int16_t pcm[RATE / 40 * CHANNELS];
    for (size_t i = 0; i < sizeof pcm / sizeof *pcm; i++) pcm[i] = sample;
    q_push(gen, raw_us() + output_latency_us + ahead, (const uint8_t *)pcm, sizeof pcm);
}

#define WAIT(ok) do { long long until = raw_us() + 4000000; \
    while (!(ok)) { assert(raw_us() < until); usleep(1000); } } while (0)
static int health(const char *s) { return !strcmp(sendspin_status().health, s); }

int main(void)
{
    pthread_t t;
    state_dir = "/dev/null";
    q_init();
    tf.count = 2;
    assert(!pthread_create(&t, NULL, player_thread, NULL));
    WAIT(sleeps);
    usleep(250000);
    assert(!wakes && health("idle"));
    printf("ok  idle: %d wakes in 250 ms\n", (int)wakes);

    stream_set(1);
    unsigned old = atomic_load(&q_gen);
    push(old, 111, 4000000);
    WAIT(padded);
    push(old, 111, 4025000);
    assert(sendspin_status().queued_ms == 25);
    long long start = raw_us();
    q_flush();
    push(old, 111, 0);                     /* a decode that was still running */
    assert(!queued() && health("buffering"));
    push(atomic_load(&q_gen), 222, 0);
    WAIT(played && health("playing"));
    assert(!stale && closes == 1 && raw_us() - start < 1000000);
    puts("ok  clear cancels scheduled audio and stale decode; next track plays at once");

    stuck = 1;
    start = raw_us();
    int before = wakes;
    push(atomic_load(&q_gen), 111, 0);
    WAIT(closes == 2);
    long long elapsed = raw_us() - start;
    int n = wakes - before;
    assert(elapsed >= 2000000 && elapsed < 3500000 && n <= 40);
    printf("ok  stalled 121 ms queue: %d wakes in %lld ms\n", n, elapsed / 1000);
    WAIT(health("recovering"));
    WAIT(sendspin_status().dropped == 1);
    push(atomic_load(&q_gen), 222, 0);
    WAIT(played == 2 && health("playing"));
    assert(!stale && opens == 3);
    puts("ok  stalled output closed and reopened");

    push(atomic_load(&q_gen), 111, 4000000);
    WAIT(padded == 2);
    start = raw_us();
    stream_set(0); q_flush();
    WAIT(closes == 3);
    assert(health("idle") && !stale && raw_us() - start < 1000000);
    puts("ok  stop interrupts padding");

    stream_set(1);
    struct quiet quiet = { .since = raw_us() - QUIET_US };
    quiet_check(&quiet, atomic_load(&q_gen));
    assert(health("silent") && !sendspin_status().have_error);
    atomic_store(&player_muted, 1);
    push(atomic_load(&q_gen), 222, 0);
    WAIT(health("muted"));
    stream_set(0); q_flush();
    WAIT(closes == 4);
    assert(health("idle") && sendspin_status().dropped == 1);
    puts("ok  silent, muted, idle; dropped count kept across streams");
    return 0;
}
