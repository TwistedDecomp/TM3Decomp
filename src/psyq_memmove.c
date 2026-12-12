unsigned char *PsyqMemmove(void *dst, const unsigned char *src, int count) {
    unsigned char *out = dst;

    if ((unsigned long)out >= (unsigned long)src) {
        while (count-- > 0) {
            out[count] = src[count];
        }
    } else {
        while (count-- > 0) {
            *out = *src;
            src++;
            out++;
        }
    }
    /* The forward path returns the advanced destination in the retail library. */
    return out;
}
