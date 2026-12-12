#ifndef TM3_ENTITY_SPAWN_ARGS_H
#define TM3_ENTITY_SPAWN_ARGS_H

/* Match the PsyQ 4.3 STDARG.H expansion used for a void-pointer cursor.
   Each argument occupies a word. Reading u16 takes the low half on the PS1. */
#define SPAWN_ARG_ROUNDED_SIZE(type) \
    (((sizeof(type) + sizeof(int) - 1) / sizeof(int)) * sizeof(int))
#define NEXT_SPAWN_ARG(cursor, type) \
    ((cursor) = ((char *)(cursor)) += SPAWN_ARG_ROUNDED_SIZE(type), \
     *((type *)((char *)(cursor) - SPAWN_ARG_ROUNDED_SIZE(type))))

#endif
