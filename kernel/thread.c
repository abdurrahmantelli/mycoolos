#include "thread.h"
#include "pmm.h"
#include <stddef.h>

struct Thread threads[MAX_THREADS];
int current_thread = -1;
int num_threads = 0;

void thread_init(void) {
    for (int i = 0; i < MAX_THREADS; i++) {
        threads[i].state = 0;
    }
    // Main thread (kmain) is at index 0
    threads[0].state = THREAD_READY;
    num_threads = 1;
    current_thread = 0;
}

void thread_create(void (*entry_point)(void)) {
    if (num_threads >= MAX_THREADS) return;
    
    uint8_t *stack = (uint8_t *)pmm_alloc_page();
    if (!stack) return; // Out of memory
    
    uint64_t *sp = (uint64_t *)(stack + 4096);
    
    // Hardware interrupt frame (iretq pops these)
    *(--sp) = 0x10; // SS (Data Segment)
    *(--sp) = (uint64_t)(stack + 4096); // RSP
    *(--sp) = 0x202; // RFLAGS (IF=1 for interrupts enabled)
    *(--sp) = 0x08; // CS (Code Segment)
    *(--sp) = (uint64_t)entry_point; // RIP
    
    // 15 general-purpose registers
    for (int i = 0; i < 15; i++) {
        *(--sp) = 0;
    }
    
    threads[num_threads].rsp = (uint64_t)sp;
    threads[num_threads].state = THREAD_READY;
    num_threads++;
}

int thread_get_current(void) {
    return current_thread;
}

void thread_block(void) {
    if (current_thread >= 0 && current_thread < MAX_THREADS) {
        threads[current_thread].state = THREAD_BLOCKED;
    }
}

void thread_unblock(int thread_id) {
    if (thread_id >= 0 && thread_id < MAX_THREADS) {
        threads[thread_id].state = THREAD_READY;
    }
}

uint64_t schedule(uint64_t current_rsp) {
    if (num_threads == 0) return current_rsp;
    
    // Save current thread state
    threads[current_thread].rsp = current_rsp;
    
    // Round-Robbin next task that is READY
    int next_thread = current_thread;
    for (int i = 0; i < num_threads; i++) {
        next_thread = (next_thread + 1) % num_threads;
        if (threads[next_thread].state == THREAD_READY) {
            break;
        }
    }
    current_thread = next_thread;
    
    return threads[current_thread].rsp;
}

void thread_yield(void) {
    // Software interrupt on timer vector (INT 32 / 0x20)
    __asm__ volatile ("int $0x20");
}

__attribute__((naked)) void timer_isr(void) {
    __asm__ volatile (
        "push %rax\n"
        "push %rbx\n"
        "push %rcx\n"
        "push %rdx\n"
        "push %rsi\n"
        "push %rdi\n"
        "push %rbp\n"
        "push %r8\n"
        "push %r9\n"
        "push %r10\n"
        "push %r11\n"
        "push %r12\n"
        "push %r13\n"
        "push %r14\n"
        "push %r15\n"
        
        "mov %rsp, %rdi\n"
        "call schedule\n"
        "mov %rax, %rsp\n"
        
        "mov $0x20, %al\n"
        "outb %al, $0x20\n" // EOI to Master PIC
        
        "pop %r15\n"
        "pop %r14\n"
        "pop %r13\n"
        "pop %r12\n"
        "pop %r11\n"
        "pop %r10\n"
        "pop %r9\n"
        "pop %r8\n"
        "pop %rbp\n"
        "pop %rdi\n"
        "pop %rsi\n"
        "pop %rdx\n"
        "pop %rcx\n"
        "pop %rbx\n"
        "pop %rax\n"
        "iretq\n"
    );
}
