/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_PROF_H
#define BUNUELO_PROF_H
enum { BP_EXEC, BP_GPU_CMD, BP_SPU, BP_VOUT, BP_JIT_CACHE, BP_COUNT };
#ifdef _3DS
#include <stdint.h>
#include <3ds/svc.h>
extern unsigned bunuelo_prof_active;
extern uint64_t bunuelo_prof_ticks[BP_COUNT];
#define BP_BEGIN(name) uint64_t name=bunuelo_prof_active?svcGetSystemTick():0
#define BP_END(name,kind) do { if(name) bunuelo_prof_ticks[kind]+=svcGetSystemTick()-(name); } while(0)
#else
#define BP_BEGIN(name) ((void)0)
#define BP_END(name,kind) ((void)0)
#endif
#endif
