/*
 * solver.c - Cache Lab Bonus: reverse-engineer an unknown cache.
 *
 * Strategy:
 *   1. b: load block 0, then probe offsets 1, 2, 4, ...; the first probe
 *      that misses is the first byte of the next block.
 *   2. Capacity with stride 2^b: cap(t) = E * 2^(max(s-t,0)) blocks can be
 *      resident at once. cap(0) = S * E. cap(t) halves while t < s and stops
 *      at E once t >= s, which gives both s and E.
 *   3. write_allocate: after a store miss, read the same block.
 *   4. policy: fill one set, hit line 0 (changes LRU recency, not FIFO
 *      order), insert a new line, then check which of lines 0/1 survived.
 */
#include "solver.h"

/* Can n blocks with stride 2^shift all stay resident? */
static int all_resident(uint32_t n, int shift)
{
    uint32_t i;

    cache_flush();
    for (i = 0; i < n; i++)
        cache_load(i << shift);
    for (i = 0; i < n; i++)
        if (!cache_load(i << shift))
            return 0;
    return 1;
}

/* Largest n in [1, hi] that stays fully resident. */
static uint32_t capacity(int shift, uint32_t hi)
{
    uint32_t lo = 1;

    while (lo < hi) {
        uint32_t mid = lo + (hi - lo + 1) / 2;
        if (all_resident(mid, shift))
            lo = mid;
        else
            hi = mid - 1;
    }
    return lo;
}

/* Which line survives an insertion after line 0 was touched? */
static int survives(uint32_t stride, int E, uint32_t line)
{
    int i;

    cache_flush();
    for (i = 0; i < E; i++)
        cache_load((uint32_t)i * stride);
    cache_load(0);                 /* hit: LRU moves line 0 to the front */
    cache_load((uint32_t)E * stride);  /* insert: LRU drops line 1, FIFO drops line 0 */
    return cache_load(line * stride);
}

void solve(void)
{
    int b = 0, s = 0, E = 1, policy = POLICY_LRU, write_allocate = 1;
    uint32_t cap0, prev, cur;
    uint32_t stride;
    int t, i;
    int lru_hits = 0, fifo_hits = 0;
    const int trials = 24;

    /* 1. block size */
    cache_flush();
    cache_load(0);
    while (b < 7 && cache_load(1u << b))
        b++;

    /* 2. S * E, then s and E from the stride capacity */
    cap0 = capacity(b, 8192);
    prev = cap0;
    for (t = 1; t <= 10; t++) {
        cur = capacity(b + t, prev);
        if (cur == prev) {
            s = t - 1;
            E = (int)prev;
            break;
        }
        prev = cur;
    }

    /* 3. write allocate */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    /* 4. replacement policy (E == 1 is not graded) */
    stride = 1u << (b + s);
    for (i = 0; i < trials; i++)
        if (survives(stride, E, 0))
            lru_hits++;
    for (i = 0; i < trials; i++)
        if (survives(stride, E, 1))
            fifo_hits++;

    if (E > 1) {
        if (lru_hits == trials && fifo_hits == 0)
            policy = POLICY_LRU;
        else if (lru_hits == 0 && fifo_hits == trials)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, write_allocate);
}
