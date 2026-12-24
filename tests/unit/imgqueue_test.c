#include "imgqueue.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    struct img_queue q = { 0 };
    struct img_job covers[2] = { { .is_art = 1 }, { .is_art = 1 } }, thumbs[IMG_JOBS_MAX] = { 0 };
    assert(!img_push(&q, covers));
    for (int i = 0; i < IMG_JOBS_MAX; i++)
        assert(img_push(&q, &thumbs[i]) == (i == IMG_JOBS_MAX - 1 ? thumbs : NULL));
    assert(q.n == IMG_JOBS_MAX && q.head == covers);
    assert(img_push(&q, covers + 1) == covers);
    assert(img_pop(&q) == covers + 1);
    assert(!img_push(&q, thumbs));
    assert(img_push(&q, covers) == thumbs + 1);     /* full of thumbnails when the track changes */
    assert(img_push(&q, NULL) == covers);
    assert(!img_push(&q, NULL));
    assert(img_pop(&q) == thumbs);
    for (int i = IMG_JOBS_MAX - 1; i >= 2; i--) assert(img_pop(&q) == thumbs + i);
    assert(!q.n && !img_pop(&q));
    puts("ok  current cover first, replaced or cleared, never evicted by thumbnails");
}
