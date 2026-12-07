/*
 * solver.c - Infer cache geometry and policies using only the probe API.
 */
#include "solver.h"

/* Fill count distinct blocks, then check whether they all fit together. */
static int blocks_fit(uint32_t stride, int count)
{
    cache_flush();
    for (int i = 0; i < count; ++i)
        cache_load((uint32_t)i * stride);

    for (int i = 0; i < count; ++i)
        if (!cache_load((uint32_t)i * stride))
            return 0;

    return 1;
}

static int replacement_policy(uint32_t set_stride, int E)
{
    if (E == 1)
        return POLICY_LRU;

    int oldest_hits = 0;
    int oldest_misses = 0;

    for (int trial = 0; trial < 512; ++trial) {
        cache_flush();
        for (int i = 0; i < E; ++i)
            cache_load((uint32_t)i * set_stride);

        /* Refresh block 0 without changing its insertion order. */
        cache_load(0);
        cache_load((uint32_t)E * set_stride);
        if (cache_load(0))
            oldest_hits = 1;
        else
            oldest_misses = 1;

        if (oldest_hits && oldest_misses)
            return POLICY_RANDOM;
    }

    return oldest_hits ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b = 0;
    cache_flush();
    cache_load(0);
    while (cache_load(UINT32_C(1) << b))
        ++b;

    /* A stride of 512 blocks maps to one set for every allowed s. */
    int E = 1;
    while (blocks_fit(UINT32_C(1) << (b + 9), E + 1))
        ++E;

    /* E + 1 blocks fit across two or more sets, but never in one set. */
    int s = 0;
    while (blocks_fit(UINT32_C(1) << (b + s), E + 1))
        ++s;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = replacement_policy(UINT32_C(1) << (b + s), E);

    report(b, s, E, policy, write_allocate);
}
