#include "psx3d_prof.h"
#include <stddef.h>
#include <stdio.h>
#include "r3000a.h"
#include "cdrom.h"
#include "psxdma.h"
#include "mdec.h"
#include "psxevents.h"
#include "bunuelo_irq_scan.h"

//#define evprintf printf
#define evprintf(...)

static psxRegisters *cp0TOpsxRegs(psxCP0Regs *cp0)
{
#ifndef LIGHTREC
	return (void *)((char *)cp0 - offsetof(psxRegisters, CP0));
#else
	// lightrec has its own cp0
	return &psxRegs;
#endif
}

u32 schedule_timeslice(psxRegisters *regs)
{
#ifdef _3DS
    regs->next_interupt = bunuelo_next_event_periodic(regs->cycle, regs->interrupt,
        regs->event_cycles, PSXCLK, PSXINT_RCNT, PSXINT_SPU_UPDATE);
#else
    regs->next_interupt = bunuelo_next_event(regs->cycle, regs->interrupt,
        regs->event_cycles, PSXCLK);
#endif
    return regs->next_interupt;
}

static void irqNoOp() {
}

typedef void (irq_func)();

static irq_func * const irq_funcs[] = {
	[PSXINT_SIO]	= sioInterrupt,
	[PSXINT_CDR]	= cdrInterrupt,
	[PSXINT_CDREAD]	= cdrPlayReadInterrupt,
	[PSXINT_GPUDMA]	= gpuInterrupt,
	[PSXINT_MDECOUTDMA] = mdec1Interrupt,
	[PSXINT_SPUDMA]	= spuInterrupt,
	[PSXINT_MDECINDMA] = mdec0Interrupt,
	[PSXINT_GPUOTCDMA] = gpuotcInterrupt,
	[PSXINT_CDRDMA] = cdrDmaInterrupt,
	[PSXINT_NEWDRC_CHECK] = irqNoOp,
	[PSXINT_CDRLID] = cdrLidSeekInterrupt,
	[PSXINT_IRQ10] = irq10Interrupt,
	[PSXINT_SPU_UPDATE] = spuUpdate,
	[PSXINT_SPU_IRQ] = spuDelayedIrq,
	[PSXINT_RCNT] = psxRcntUpdate,
};

// PSX3D: time per event type (with psx3d_prof_on)
unsigned long long psx3d_irq_t[32];
unsigned int psx3d_irq_c[32];

void irq_test(psxCP0Regs *cp0)
{
	psxRegisters *regs = cp0TOpsxRegs(cp0);
	u32 cycle = regs->cycle;
	u32 irq, irq_bits;

    // Keep the original snapshot; callbacks can mutate live bits and times.
    // With only the periodic events, direct calls avoid CTZ and indirect
    // dispatch without reordering RCNT (11) before SPU_UPDATE (14).
#define DISPATCH_IRQ(index, handler) do { \
    if ((s32)(cycle - regs->event_cycles[index]) >= 0) { \
        regs->interrupt &= ~(1u << (index)); \
        if (psx3d_prof_on) { \
            unsigned long long t0 = PROF_TICK(); \
            handler(); \
            psx3d_irq_t[index] += PROF_TICK() - t0; \
            psx3d_irq_c[index]++; \
        } else handler(); \
    } \
} while (0)
    irq_bits = regs->interrupt;
#ifdef _3DS
    _Static_assert(PSXINT_RCNT < PSXINT_SPU_UPDATE, "IRQ order");
    if (bunuelo_irq_periodic_only(irq_bits, PSXINT_RCNT, PSXINT_SPU_UPDATE)) {
        if (irq_bits & (1u << PSXINT_RCNT))
            DISPATCH_IRQ(PSXINT_RCNT, psxRcntUpdate);
        if (irq_bits & (1u << PSXINT_SPU_UPDATE))
            DISPATCH_IRQ(PSXINT_SPU_UPDATE, spuUpdate);
    } else
#endif
    while (irq_bits) {
        irq = bunuelo_irq_pop(&irq_bits);
        DISPATCH_IRQ(irq, irq_funcs[irq]);
    }
#undef DISPATCH_IRQ

	cp0->n.Cause &= ~0x400;
	if (psxHu32_(regs, 0x1070) & psxHu32_(regs, 0x1074))
		cp0->n.Cause |= 0x400;
	if (((cp0->n.Cause | 1) & cp0->n.SR & 0x401) == 0x401)
		psxException(0, 0, cp0);
}

static void gen_interupt_(psxCP0Regs *cp0);
void gen_interupt(psxCP0Regs *cp0)
{
	PROF_BEGIN(PROF_IRQ);
	gen_interupt_(cp0);
	PROF_END(PROF_IRQ);
}

static void gen_interupt_(psxCP0Regs *cp0)
{
	psxRegisters *regs = cp0TOpsxRegs(cp0);

	evprintf("  +ge %08x, %u->%u (%d)\n", regs->pc, regs->cycle,
		regs->next_interupt, regs->next_interupt - regs->cycle);

	irq_test(cp0);
	schedule_timeslice(regs);

	evprintf("  -ge %08x, %u->%u (%d)\n", regs->pc, regs->cycle,
		regs->next_interupt, regs->next_interupt - regs->cycle);
}

void events_restore(void)
{
	int i;
	for (i = 0; i < PSXINT_COUNT; i++)
		psxRegs.event_cycles[i] = psxRegs.intCycle[i].sCycle + psxRegs.intCycle[i].cycle;

	psxRegs.event_cycles[PSXINT_RCNT] = psxRegs.psxNextsCounter + psxRegs.psxNextCounter;
	psxRegs.interrupt |=  1 << PSXINT_RCNT;
	psxRegs.interrupt &= (1 << PSXINT_COUNT) - 1;
}
