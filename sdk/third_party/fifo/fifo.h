#ifndef FIFO_H
#define FIFO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint32_t in;   /*!< Define the write pointer.               */
    uint32_t out;  /*!< Define the read pointer.                */
    uint32_t mask; /*!< Define the write and read pointer mask. */
    void *pool;    /*!< Define the memory pointer.              */
} fifo_t;

extern int fifo_init(fifo_t *rb, void *pool, uint32_t size);
extern void fifo_reset(fifo_t *rb);
extern void fifo_reset_read(fifo_t *rb);

extern uint32_t fifo_get_size(fifo_t *rb);
extern uint32_t fifo_get_used(fifo_t *rb);
extern uint32_t fifo_get_free(fifo_t *rb);

extern bool fifo_check_full(fifo_t *rb);
extern bool fifo_check_empty(fifo_t *rb);

extern bool fifo_write_byte(fifo_t *rb, uint8_t byte);
extern bool fifo_overwrite_byte(fifo_t *rb, uint8_t byte);
extern bool fifo_peek_byte(fifo_t *rb, uint8_t *byte);
extern bool fifo_read_byte(fifo_t *rb, uint8_t *byte);
extern bool fifo_drop_byte(fifo_t *rb);

extern uint32_t fifo_write(fifo_t *rb, void *data, uint32_t size);
extern uint32_t fifo_overwrite(fifo_t *rb, void *data, uint32_t size);
extern uint32_t fifo_peek(fifo_t *rb, void *data, uint32_t size);
extern uint32_t fifo_read(fifo_t *rb, void *data, uint32_t size);
extern uint32_t fifo_drop(fifo_t *rb, uint32_t size);

extern void *fifo_linear_write_setup(fifo_t *rb, uint32_t *size);
extern void *fifo_linear_read_setup(fifo_t *rb, uint32_t *size);
extern uint32_t fifo_linear_write_done(fifo_t *rb, uint32_t size);
extern uint32_t fifo_linear_read_done(fifo_t *rb, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif
