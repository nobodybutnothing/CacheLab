/*
 * solver.c - Cache Lab Bonus: reverse-engineer a mystery cache.
 *
 * Strategy:
 *   1. b: first power-of-two offset that misses (given by the template).
 *   2. s, E: "two-pass" capacity probe, independent of the replacement
 *      policy. Loading K same-set blocks twice misses on the second pass
 *      iff K > E, so E = (first such K) - 1. The smallest candidate s that
 *      attains the minimum E over all candidates is the real s.
 *   3. write_allocate: store a fresh block, then load it.
 *   4. policy: replay a sequence that forces LRU/FIFO to differ, compare the
 *      real hit/miss stream against an LRU and a FIFO simulation; matching
 *      neither means RANDOM.
 */
#include "solver.h"

#define TAGS   17   /* > max E (16) */
#define SEQMAX 400

static int B, S;

static uint32_t blk(uint32_t tag, uint32_t set)
{
    return (tag << (B + S)) | (set << B);
}

/* Find s and E; returns s, stores E in *Eout. */
static int find_s_and_e(int *Eout)
{
    int ecand[10];
    const int NONE = 1000;

    for (int cand = 1; cand <= 9; cand++) {
        S = cand;                       /* blk() uses the candidate s */
        int kmin = 0;
        for (int K = 1; K <= TAGS; K++) {
            cache_flush();
            for (int u = 0; u < K; u++)
                cache_load(blk((uint32_t)u, 0));
            int miss2 = 0;
            for (int u = 0; u < K; u++)
                if (!cache_load(blk((uint32_t)u, 0)))
                    miss2++;
            if (miss2 > 0) { kmin = K; break; }
        }
        ecand[cand] = kmin ? kmin - 1 : NONE;
    }

    int minE = NONE;
    for (int c = 1; c <= 9; c++)
        if (ecand[c] < minE)
            minE = ecand[c];

    int s_true = 9;
    for (int c = 1; c <= 9; c++)
        if (ecand[c] == minE) { s_true = c; break; }

    S = s_true;
    *Eout = minE;
    return s_true;
}

/* Classify LRU / FIFO / RANDOM for one set of E ways. */
static int detect_policy(int E)
{
    if (E <= 1)
        return POLICY_LRU;              /* not graded when E == 1 */

    int seq[SEQMAX];
    int n = 0;
    for (int u = 0; u < E; u++)
        seq[n++] = u;                   /* fill the set */
    seq[n++] = 0;                       /* touch tag 0 */
    seq[n++] = E;                       /* trigger one eviction */
    seq[n++] = 0;                       /* LRU: hit,  FIFO: miss */
    seq[n++] = 1;                       /* LRU: miss, FIFO: hit */

    uint32_t st = 1234567u;
    for (int i = 0; i < 300; i++) {
        st = (st * 1103515245u + 12345u) & 0x7fffffffu;
        seq[n++] = (int)(st % (uint32_t)(2 * E + 2));
    }

    int lt[16], lst[16], ln = 0, lc = 0;   /* LRU sim */
    int ft[16], fst[16], fn = 0, fc = 0;   /* FIFO sim */
    int okL = 1, okF = 1;

    cache_flush();
    for (int i = 0; i < n; i++) {
        int tag = seq[i];
        int real = cache_load(blk((uint32_t)tag, 0));

        lc++;
        int hit = 0, pl;
        for (int j = 0; j < ln; j++)
            if (lt[j] == tag) { hit = 1; lst[j] = lc; break; }
        if (hit) {
            pl = 1;
        } else {
            pl = 0;
            if (ln < E) { lt[ln] = tag; lst[ln] = lc; ln++; }
            else {
                int v = 0;
                for (int j = 1; j < ln; j++)
                    if (lst[j] < lst[v]) v = j;
                lt[v] = tag; lst[v] = lc;
            }
        }

        fc++;
        hit = 0;
        int pf;
        for (int j = 0; j < fn; j++)
            if (ft[j] == tag) { hit = 1; break; }
        if (hit) {
            pf = 1;
        } else {
            pf = 0;
            if (fn < E) { ft[fn] = tag; fst[fn] = fc; fn++; }
            else {
                int v = 0;
                for (int j = 1; j < fn; j++)
                    if (fst[j] < fst[v]) v = j;
                ft[v] = tag; fst[v] = fc;
            }
        }

        if (real != pl) okL = 0;
        if (real != pf) okF = 0;
    }

    if (okL && !okF) return POLICY_LRU;
    if (okF && !okL) return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;
    B = b;

    int E;
    int s = find_s_and_e(&E);

    cache_flush();
    cache_store(blk(1, 0));
    int wa = cache_load(blk(1, 0)) ? 1 : 0;

    int policy = detect_policy(E);

    report(B, s, E, policy, wa);
}
