#ifndef GETTEXT_H
#define GETTEXT_H

#include "vocabulary.h"
#include <stdint.h>

typedef enum {
    LANGUAGE_CHINESE,
    LANGUAGE_ENGLISH,
} Language;

static inline char *
get_text(Language l, Word w)
{
    return vocabulary[w][l];
}

#endif
