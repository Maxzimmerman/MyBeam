#include <stdio.h>
#include <stdlib.h>
#include "process.h"

/*
 * spawn_process: allocate the PCB and its one heap+stack block.
 * A real BEAM process starts with a small heap (~233 words) — we take that as a
 * parameter so the demo can mirror the live number you saw in IEx.
 */
Process *spawn_process(uint32_t pid, size_t heap_words) {
    Process *p = calloc(1, sizeof(Process));
    p->pid        = pid;
    p->heap       = malloc(sizeof(Eterm) * heap_words);
    p->heap_words = heap_words;

    /* heap grows UP from the bottom, stack grows DOWN from the top */
    p->htop = p->heap;                 /* nothing on the heap yet             */
    p->stop = p->heap + heap_words;    /* empty stack == stop at the very top */

    p->mbox_first = p->mbox_last = NULL;
    p->msg_queue_len = 0;
    p->reductions = 0;
    return p;
}

void free_process(Process *p) {
    Msg *m = p->mbox_first;
    while (m) { Msg *next = m->next; free(m); m = next; }
    free(p->heap);
    free(p);
}

/* words used by the heap = how far htop has climbed from the base */
size_t heap_size(const Process *p)  { return (size_t)(p->htop - p->heap); }

/* words used by the stack = how far stop has descended from the top */
size_t stack_size(const Process *p) { return (size_t)((p->heap + p->heap_words) - p->stop); }

/*
 * :memory = the whole block + the PCB + every message sitting in the mailbox.
 * Note the mailbox term is added here but NOT to heap_size — that's the lab's
 * golden detail made literal.
 */
size_t process_memory(const Process *p) {
    size_t bytes = sizeof(Process) + p->heap_words * sizeof(Eterm);
    for (Msg *m = p->mbox_first; m; m = m->next)
        bytes += sizeof(Msg) + m->nbytes;
    return bytes;
}

/* bump-allocate `words` on the heap and return the slot (no GC yet) */
Eterm *heap_alloc(Process *p, size_t words) {
    if (p->htop + words > p->stop) {
        fprintf(stderr, "heap full (pid %u): would collide with stack -> GC needed\n", p->pid);
        return NULL;
    }
    Eterm *slot = p->htop;
    p->htop += words;
    return slot;
}

/* push one word onto the stack (grows DOWN toward the heap) */
void push_stack(Process *p, Eterm val) {
    if (p->stop <= p->htop) {
        fprintf(stderr, "stack overflow (pid %u): met the heap -> GC needed\n", p->pid);
        return;
    }
    p->stop--;        /* move down first ... */
    *p->stop = val;   /* ... then write      */
}

/* append a message to the mailbox — grows :memory, never :heap_size */
void send_message(Process *p, Eterm term, size_t nbytes) {
    Msg *m = malloc(sizeof(Msg));
    m->term = term;
    m->nbytes = nbytes;
    m->next = NULL;
    if (p->mbox_last) p->mbox_last->next = m;
    else              p->mbox_first = m;
    p->mbox_last = m;
    p->msg_queue_len++;
}

void print_process(const char *label, const Process *p) {
    printf("%-26s pid=%u  heap_size=%zu  stack_size=%zu  msg_queue_len=%zu  memory=%zu  reductions=%llu\n",
           label, p->pid, heap_size(p), stack_size(p), p->msg_queue_len,
           process_memory(p), (unsigned long long)p->reductions);
}

/*
 * Demo: reproduce the IEx A2.1 lab in C.
 * Build target `process_demo` (see CMakeLists.txt), then ./process_demo.
 */
int main(void) {
    /* mirror the real fresh-process heap you saw: ~233 words */
    Process *p = spawn_process(1, 233);
    print_process("(1) fresh sleeper:", p);

    /* allocate some real terms on the heap -> heap_size climbs, memory climbs */
    heap_alloc(p, 40);
    print_process("(2) after heap_alloc(40):", p);

    /* send 3 messages it never receives -> msg_queue_len & memory climb,
       but heap_size does NOT move (mailbox is off-heap) */
    send_message(p, 0xAA, 16);
    send_message(p, 0xBB, 16);
    send_message(p, 0xCC, 16);
    print_process("(3) after 3 sends:", p);

    free_process(p);
    return 0;
}
