#pragma once
// MakerCore core main loop. This header is also included from main.c (C language).

#ifdef __cplusplus
extern "C" {
#endif

// Registers core tasks. Called once after timebase initialization.
void mc_core_init_c(void);
// Called on every iteration of main.c main loop.
void mc_core_loop_c(void);

#ifdef __cplusplus
}
#endif
