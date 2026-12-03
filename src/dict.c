#include <stdlib.h>

#include "dict.h"
#include "log.h"
#include "util.h"

dict_t make_dict(int val_size) {
    dict_t dict = {.val_size=val_size, .len=0};
    dict.values = malloc(MAX_DICT * val_size);

    if(dict.values == NULL) {
        parser_error(NULL, "could not allocate %d bytes for dict.values!\n", MAX_DICT * val_size);
    }

    return dict;
}

void destroy_dict(dict_t *dict) {
    free(dict->values);
    dict->values = NULL;
    dict->len = 0;
}

void *lookup(dict_t *dict, const char *key) {
    if(strlen(key) > KEY_LEN) {
        parser_error(NULL, "key %s is longer than max key length %d\n", key, KEY_LEN);
    }
    for(int i = 0; i < dict->len; i++) {
        if(streq(dict->keys[i], key)) {
            return dict->values + i*dict->val_size;
        }
    }
    return NULL;
}

void *insert(dict_t *dict, const char *key, void *value) {
    if(dict->len >= MAX_DICT) {
        parser_error(NULL, "dictionary maximum size (%d) reached trying to insert key %s\n", MAX_DICT, key);
    }

    strcpy(dict->keys[dict->len], key);

    void *dest = dict->values + dict->len*dict->val_size;
    memcpy(dest, value, dict->val_size);

    dict->len++;

    return dest;
}
