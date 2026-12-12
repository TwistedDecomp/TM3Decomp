void *PsyqMemchr(unsigned char *cursor, unsigned char value, int count) {
    if (cursor == 0 || count <= 0) {
        return 0;
    }
    while (--count >= 0) {
        if (*cursor++ == value) {
            return cursor - 1;
        }
    }
    return 0;
}
