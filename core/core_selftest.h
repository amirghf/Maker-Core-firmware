#pragma once
// Core self-tests. This header is also included from main.c (C language).

#ifdef __cplusplus
extern "C" {
#endif

// Ring buffer test. 1 = healthy. Also sets result in mc_ring_selftest_ok.
int mc_ring_selftest_c(void);

// Scheduler test (takes about 100 ms). 1 = healthy. Also sets result in mc_sched_selftest_ok.
int mc_sched_selftest_c(void);

#ifdef __cplusplus
}
#endif
