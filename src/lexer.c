#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include "lexer.h"

// whitespace characters
const char delim[] = " \r\n\t\v\f";

// return true iff all the characters in s are digits and s is nonempty
bool all_digits(const char *s) {
    if(!*s) return false;
    while(*s) {
        if(!isdigit(*s)) {
            return false;
        }
        s++;
    }
    return true;
}

// return true iff:
// - s is nonempty
// - all the characters in s are alphanumeric or underscores
// - s does not start with a digit
// i.e. the same as C identifiers
bool isident(const char *s) {
    if(!*s) return false;
    if(isdigit(*s)) return false;
    while(*s) {
        if(!isalnum(*s) && *s != '_') return false;
        s++;
    }
    return true;
}

bool islabel(const char *s) {
    if(!*s) return false;
    char t[BUF_LEN];
    if(sscanf(s, "%[a-zA-Z0-9_]", t) == 1 && isident(t) && s[strlen(s)-1] == ':') {
        return true;
    }
    return false;
}

bool isempty(const char *s) {
    while(*s) {
        if(!isspace(*s)) {
            return false;
        }
        s++;
    }
    return true;
}

// read next line of fp into s, removing comments
// maximum line length n
// skips blank lines (lines containing only whitespace and comments)
// returns false on failure
bool readline(char *s, int n, FILE *fp, file_t *f) {
    while(fgets(s, n, fp) != NULL) {
        f->line++;
        parser_assert(f, strchr(s, '\n') != NULL, "line longer than %d characters\n", n); // make sure full line was read

        // if comment character is present, terminate the string early
        char *p = strchr(s, '#');
        if(p != NULL) {
            *p = '\0';
        }

        // strip trailing newline
        p = strchr(s, '\n');
        if(p != NULL) {
            *p = '\0';
        }

        if(isempty(s)) { // skip empty lines
            continue;
        } else {
            return true;
        }
    }

    return false; // reached EOF without valid line
}

