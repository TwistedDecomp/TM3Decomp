#ifndef TM3_KERNEL_EVENTS_H
#define TM3_KERNEL_EVENTS_H

/* PsyQ 4.4 KERNEL.H and LIBAPI.H. */
#define HwSPU 0xF0000009UL
#define EvSpCOMP 0x0020
#define EvMdNOINTR 0x2000

long OpenEvent(unsigned long descriptor, long spec, long mode, long (*callback)());
long EnableEvent(long event);
long TestEvent(long event);
long CloseEvent(long event);
long DisableEvent(long event);

#endif
