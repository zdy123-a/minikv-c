#include "kv.h"
#include <stdlib.h>
#include <string.h>

typedef struct Entry {
    char *key;
    char *value;
    struct Entry *hnext;
} Entry;

struct KVStore {
    Entry **buckets;
    int bucket_count;
    int size;
    int capacity;
};

static char *xstrdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *p = (char *)malloc(len);
    if (p) memcpy(p, s, len);
    return p;
}

static unsigned int hash_str(const char *s) {
    unsigned int h = 5381;
    while (*s) {
        h = ((h << 5) + h) + (unsigned char)(*s++);
    }
    return h;
}

KVStore *kv_init(int capacity, int bucket_count) {
    KVStore *kv = (KVStore *)calloc(1, sizeof(KVStore));
    if (!kv) return NULL;
    kv->buckets = (Entry **)calloc(bucket_count, sizeof(Entry *));
    if (!kv->buckets) {
        free(kv);
        return NULL;
    }
    kv->bucket_count = bucket_count;
    kv->capacity = capacity;
    kv->size = 0;
    return kv;
}

int kv_set(KVStore *kv, const char *key, const char *value) {
    if (!kv || !key || !value) return -1;
    unsigned int idx = hash_str(key) % kv->bucket_count;
    Entry *e = kv->buckets[idx];
    while (e) {
        if (strcmp(e->key, key) == 0) {
            char *nv = xstrdup(value);
            if (!nv) return -1;
            free(e->value);
            e->value = nv;
            return 0;
        }
        e = e->hnext;
    }

    Entry *ne = (Entry *)calloc(1, sizeof(Entry));
    if (!ne) return -1;
    ne->key = xstrdup(key);
    ne->value = xstrdup(value);
    if (!ne->key || !ne->value) {
        free(ne->key);
        free(ne->value);
        free(ne);
        return -1;
    }
    ne->hnext = kv->buckets[idx];
    kv->buckets[idx] = ne;
    kv->size++;
    return 0;
}

char *kv_get(KVStore *kv, const char *key) {
    if (!kv || !key) return NULL;
    unsigned int idx = hash_str(key) % kv->bucket_count;
    Entry *e = kv->buckets[idx];
    while (e) {
        if (strcmp(e->key, key) == 0) return e->value;
        e = e->hnext;
    }
    return NULL;
}

int kv_del(KVStore *kv, const char *key) {
    if (!kv || !key) return -1;
    unsigned int idx = hash_str(key) % kv->bucket_count;
    Entry **pp = &kv->buckets[idx];
    while (*pp) {
        Entry *e = *pp;
        if (strcmp(e->key, key) == 0) {
            *pp = e->hnext;
            free(e->key);
            free(e->value);
            free(e); 
            kv->size--;
            return 0;
        }
        pp = &e->hnext;
    }
    return -1;
}

void kv_free(KVStore *kv) {
    if (!kv) return;
    for (int i = 0; i < kv->bucket_count; i++) {
        Entry *e = kv->buckets[i];
        while (e) {
            Entry *next = e->hnext;
            free(e->key);
            free(e->value);
            free(e);
            e = next;
        }
    }
    free(kv->buckets);
    free(kv);
}