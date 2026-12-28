#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
#include <time.h>
#include "nodes.h"

_Static_assert(sizeof(void *) == 8 && sizeof(Node) == 16 && sizeof(Indexed) == 8,
               "Use a 64-bit x86 build with default alignment");

static uint64_t now_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) { perror("clock"); exit(1); }
    return (uint64_t)ts.tv_sec * 1000000000 + ts.tv_nsec;
}

static void run(U32 n) {
    Node *p = malloc(n * sizeof *p);
    Indexed *a = malloc(n * sizeof *a);
    U32 *order = malloc(n * sizeof *order);
    if (!p || !a || !order) { perror("allocation"); exit(1); }

    // Shuffle once, then connect both arrays in the same single cycle.
    U32 state = 42;
    for (U32 i = 0; i < n; ++i) order[i] = i;
    for (U32 i = n - 1; i > 0; --i) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        U32 j = state % (i + 1);
        U32 temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }
    for (U32 i = 0; i < n; ++i) {
        U32 k = order[i], next = order[(i+1) % n];
        p[k] = (Node){&p[next], k};
        a[k] = (Indexed){next, k};
    }
    free(order);

    const U32 steps = 1u << 20;
    const uint64_t expected = (uint64_t)steps * (n - 1) / 2;
    // One warm-up pair and ten measured pairs. Reverse order each round.
    for (int round = 0; round <= 10; ++round) {
        for (int position = 0; position < 2; ++position) {
            int indexed = (round + position) % 2;
            uint64_t sum = 0;
            Node *node = p;
            U32 ix = 0;
            uint64_t start = now_ns();
            if (indexed) {
                for (U32 step = 0; step < steps; ++step) {
                    sum += a[ix].value;
                    ix = a[ix].next;
                }
            } else {
                for (U32 step = 0; step < steps; ++step) {
                    sum += node->value;
                    node = node->next;
                }
            }
            uint64_t elapsed = now_ns() - start;
            if (sum != expected || ix || node != p) {
                fputs("Traversal check failed\n", stderr);
                exit(1);
            }
            if (round)
                printf("%u,%d,%s,%zu,%u,%" PRIu64 ",%" PRIu64 "\n",
                       n, round, indexed ? "index" : "pointer",
                       indexed ? sizeof *a : sizeof *p, steps, elapsed, sum);
        }
    }
    free(a);
    free(p);
}

int main(void) {
    puts("nodes,round,link,node_bytes,steps,elapsed_ns,checksum");
    for (U32 n = 1024; n <= (1u << 20); n *= 4) run(n);
    return 0;
}
