#ifndef RING_BUF_H_
#define RING_BUF_H_

#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>

typedef struct ringbuf {
  uint8_t *buf;
  size_t elsiz;
  size_t cnt;
  size_t write_idx;
  size_t read_idx;
  pthread_mutex_t mtx;
} ringbuf_t;

ringbuf_t ringbuf_alloc(size_t cnt, size_t elsiz);
void ringbuf_free(ringbuf_t *rb);

bool ringbuf_put(ringbuf_t *rb, const void *src, size_t elsiz);
bool ringbuf_get(ringbuf_t *rb, void *dest, size_t elsiz);

typedef bool (*pred)(const void *data, void *user);
bool ringbuf_get_if(ringbuf_t *rb, pred p, void *user, void *dest, size_t elsiz);
int ringbuf_drop_while(ringbuf_t *rb, pred p, void *user);
int ringbuf_iter_while(ringbuf_t *rb, pred p, void *user);

#endif /* RING_BUF_H_ */
