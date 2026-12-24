/* The current cover goes first. Scrolling may evict the oldest thumbnail, never the cover. */
#ifndef IMGQUEUE_H
#define IMGQUEUE_H
#include <stddef.h>
#include <stdint.h>

#define IMG_JOBS_MAX 32
struct img_job { char key[40]; int px[8], n, is_art; unsigned seq; uint8_t *data; size_t len; uint32_t *out[8]; struct img_job *next; };
struct img_queue { struct img_job *head; int n; };

static inline struct img_job *img_pop(struct img_queue *q)
{
    struct img_job *j = q->head;
    if (j) { q->head = j->next; q->n--; }
    return j;
}

/* NULL clears the cover. The caller frees the displaced job, if any. */
static inline struct img_job *img_push(struct img_queue *q, struct img_job *j)
{
    struct img_job **p = &q->head, *drop = NULL;
    if (*p && (*p)->is_art) {
        if (!j || j->is_art) drop = img_pop(q);
        else p = &(*p)->next;
    }
    if (!j) return drop;
    j->next = *p; *p = j;
    if (++q->n > IMG_JOBS_MAX) {
        while ((*p)->next) p = &(*p)->next;
        drop = *p; *p = NULL; q->n--;
    }
    return drop;
}
#endif
