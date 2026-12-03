#ifndef LOG_H
#define LOG_H

#include <setjmp.h>
#include <stdbool.h>

// keeps track of debugging info when parsing files
typedef struct {
    const char *name;
    int line;
    jmp_buf jumpbuf;
} file_t;

bool init_log(char *dir);
void terminate_log();

void log_msg(char *fmt, ...);

void parser_log(file_t *f, char  *fmt, ...);
void parser_warn(file_t *f, char *fmt, ...);
void parser_error(file_t *f, char *fmt, ...);
void parser_assert(file_t *f, bool statement, char *fmt, ...);

#endif
