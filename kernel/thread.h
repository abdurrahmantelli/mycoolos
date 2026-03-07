#ifndef THREAD_H
#define THREAD_H

#include <stdint.h>

#define MAX_THREADS 8

#define THREAD_READY   1
#define THREAD_BLOCKED 2

struct Thread {
    uint64_t rsp;
    int state;
};

void thread_init(void);
void thread_create(void (*entry_point)(void));
int thread_get_current(void);
void thread_block(void);
void thread_unblock(int thread_id);
uint64_t schedule(uint64_t current_rsp);
void timer_isr(void);
void thread_yield(void);

#endif
