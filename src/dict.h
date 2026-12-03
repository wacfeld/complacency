#ifndef DICT_H
#define DICT_H

#define KEY_LEN 20
#define MAX_DICT 100

typedef struct {
    char keys[MAX_DICT][KEY_LEN];
    void *values; // points to MAX_DICT * val_size bytes of memory
    int val_size;
    int len;
} dict_t;

dict_t make_dict(int val_size);
void destroy_dict(dict_t *dict);
void *lookup(dict_t *dict, const char *key);

// returns pointer to the value of the inserted element
void *insert(dict_t *dict, const char *key, void *value);

#endif
