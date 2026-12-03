#ifndef LEXER_H
#define LEXER_H

#include "log.h"

#define BUF_LEN 1024

extern const char delim[];

bool readline(char *s, int n, FILE *fp, file_t *f);
bool all_digits(const char *s);
bool isident(const char *s);
bool islabel(const char *s);
bool isempty(const char *s);

#endif
