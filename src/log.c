#include "log.h"

#include <time.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

// dir should be the path to the log directory, with no trailing slash
bool init_log(char *dir) {
    time_t rawtime;
    struct tm *tm;
    time(&rawtime);
    tm = localtime(&rawtime);

    char timestamp[50];
    strftime(timestamp, 50, "%Y-%m-%d_%H-%M-%S", tm);

    char path[100];
    sprintf(path, "%s/%s.txt", dir, timestamp);

    // redirect stderr to file
    FILE *fp = freopen(path, "wx", stderr);
    if(fp == NULL) {
        printf("Could not open logfile %s!\n", path);
        SDL_Log("Could not open logfile %s!", path);
        return false;
    }
    return true;
}

void terminate_log() {
    fclose(stderr);
}

static inline void print_file_info(file_t *f, SDL_LogPriority priority) {
    SDL_LogMessage(0, priority, "parsing file %s at line %d: ", f->name, f->line);
    printf("parsing file %s at line %d: ", f->name, f->line);
}

void parser_log(file_t *f, char  *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    if(f) {
        print_file_info(f, SDL_LOG_PRIORITY_INFO);
    }

    SDL_LogMessageV(0, SDL_LOG_PRIORITY_INFO, fmt, args);
    vprintf(fmt, args);

    va_end(args);
}

void parser_warn(file_t *f, char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    if(f) {
        print_file_info(f, SDL_LOG_PRIORITY_WARN);
    }

    SDL_LogMessageV(0, SDL_LOG_PRIORITY_WARN, fmt, args);
    vprintf(fmt, args);

    va_end(args);
}

void parser_error(file_t *f, char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    if(f) {
        print_file_info(f, SDL_LOG_PRIORITY_CRITICAL);
    }

    SDL_LogMessageV(0, SDL_LOG_PRIORITY_CRITICAL, fmt, args);
    vprintf(fmt, args);

    va_end(args);

    if(f != NULL) {
        longjmp(f->jumpbuf, 1);
    } else {
        SDL_Log("no jump buffer provided - exiting!");
        exit(1);
    }
}

void parser_assert(file_t *f, bool statement, char *fmt, ...) {
    if(!statement) {
        va_list args;
        va_start(args, fmt);

        if(f) {
            print_file_info(f, SDL_LOG_PRIORITY_CRITICAL);
        }

        SDL_LogMessageV(0, SDL_LOG_PRIORITY_CRITICAL, fmt, args);
        vprintf(fmt, args);

        va_end(args);

        if(f != NULL) {
            longjmp(f->jumpbuf, 1);
        } else {
            SDL_Log("no jump buffer provided - exiting!");
            exit(1);
        }
    }
}

void log_msg(char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    time_t rawtime;
    struct tm *tm;
    time(&rawtime);
    tm = localtime(&rawtime);

    char timestamp[50];
    strftime(timestamp, 50, "%Y-%m-%d_%H-%M-%S", tm);

    char buf[1024];
    sprintf(buf, "[%s] ", timestamp);
    char *p = buf + strlen(buf);
    vsprintf(p, fmt, args);

    SDL_LogMessage(0, SDL_LOG_PRIORITY_INFO, buf);
    printf("%s", buf);

    va_end(args);
}
