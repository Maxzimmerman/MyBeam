#pragma once
#include <stdint.h>
#include <stddef.h>

/*
 * A BEAM term is, in the real VM, a single tagged machine word. We simplify:
 * one Eterm == one word. That's all we need to reason about heap/stack sizes.
 */
typedef uintptr_t Eterm;

/*
 * The mailbox is a linked list of messages. Crucially it is SEPARATE from the
 * process heap — this is why, in the IEx lab, sending messages grew :memory but
 * left :heap_size unchanged.
 */
typedef struct Msg {
    Eterm        term;    /* the payload (simplified to one word)              */
    size_t       nbytes;  /* bytes this message occupies (for :memory)         */
    struct Msg  *next;
} Msg;

/*
 * The PCB. The heap and the stack share ONE contiguous block:
 *
 *     heap[0]                                           heap[heap_words-1]
 *       |  heap grows UP -->                <-- stack grows DOWN  |
 *       v                                                         v
 *     [ htop .................................... stop ...........]
 *       \______ heap in use ______/            \__ stack in use __/
 *
 * When htop meets stop, the block is full -> GC (that's module A2.2).
 */
typedef struct Process {
    uint32_t  pid;

    Eterm    *heap;        /* base of the shared block                         */
    size_t    heap_words;  /* total capacity of the block, in words            */
    Eterm    *htop;        /* next free heap slot; grows UP from heap[0]        */
    Eterm    *stop;        /* current stack top; grows DOWN from the high end   */

    Msg      *mbox_first;  /* mailbox: a list, NOT on the heap                  */
    Msg      *mbox_last;
    size_t    msg_queue_len;

    uint64_t  reductions;  /* work done, for the scheduler (module A4)          */
} Process;

Process *spawn_process(uint32_t pid, size_t heap_words);
void     free_process(Process *p);

/* --- the numbers that mirror Process.info --- */
size_t   heap_size(const Process *p);    /* words used by the heap  -> :heap_size      */
size_t   stack_size(const Process *p);   /* words used by the stack -> :stack_size     */
size_t   process_memory(const Process *p); /* total bytes           -> :memory         */

/* --- mutating the process so we can watch the numbers move --- */
Eterm   *heap_alloc(Process *p, size_t words); /* bump the heap up (allocate terms)    */
void     push_stack(Process *p, Eterm val);    /* push one word onto the stack (grows down) */
void     send_message(Process *p, Eterm term, size_t nbytes); /* append to the mailbox */

void     print_process(const char *label, const Process *p);
