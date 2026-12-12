#ifndef TM3_FIELD_OFFSET_H
#define TM3_FIELD_OFFSET_H

/* PsyQ C spelling of offsetof for byte-pointer accesses whose load order
   changes when compiled as direct structure-member accesses. */
#define FIELD_OFFSET(type, member) ((unsigned long)&((type *)0)->member)

/* Use the declared type and displacement while keeping the caller's byte
 * base. This preserves PsyQ's load order when a direct member access differs. */
#define READ_FIELD(base, type, member) \
    (*(const __typeof__(((type *)0)->member) *)((const u8 *)(base) + FIELD_OFFSET(type, member)))

#endif
