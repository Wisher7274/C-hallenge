#ifndef SMILE_H
#define SMILE_H

#include <stddef.h>

typedef struct {
    char *ptr;
    size_t len;
} str;

static const str NULLSTR = { NULL, 0 };

int is_nullstr(str s);

int is_equal(str s1, str s2);

int chkfmt(str s);

str newstrf(const char* s);

void freestr(str *s);

#endif /* SMILE_H */