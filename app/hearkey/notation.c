/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "notation.h"

#include <string.h>

struct Text whole_text(const char *text)
{
    return (struct Text){text, text + strlen(text)};
}

struct Text text_in_mode(const char *text, int is_minor)
{
    const char *mark = strstr(text, "//");
    if (!mark) return whole_text(text);
    return is_minor ? whole_text(mark + 2) : (struct Text){text, mark};
}

int count_parts(struct Text text, char separator)
{
    int count = 1;
    for (const char *p = text.at; p < text.end; p++) count += *p == separator;
    return count;
}

struct Text part_of(struct Text text, char separator, int i)
{
    for (; i; text.at++) i -= *text.at == separator;
    struct Text part = {text.at, text.at};
    while (part.end < text.end && *part.end != separator) part.end++;
    return part;
}

int next_word(struct Text *text, char word[MAX_WORD])
{
    int length = 0;
    while (text->at < text->end && *text->at == ' ') text->at++;
    for (; text->at < text->end && *text->at != ' '; text->at++)
        if (length < MAX_WORD - 1) word[length++] = *text->at;
    word[length] = '\0';
    return length;
}

int read_signs(const char **text)
{
    int shift = 0;
    for (; **text == 'b' || **text == '#'; (*text)++) shift += **text == '#' ? 1 : -1;
    return shift;
}

int read_number(const char **text)
{
    int sign = **text == '-' ? -1 : 1, number = 0;
    if (sign < 0) (*text)++;
    while (**text >= '0' && **text <= '9') number = 10 * number + *(*text)++ - '0';
    return sign * number;
}
