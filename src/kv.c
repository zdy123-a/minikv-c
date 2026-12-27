#include "kv.h"
#include <stdlib.h>
#include <string.h>

typedef struct Entry {
    char *key;
    char *value;
    struct Entry *hnext;  /* 哈希桶链表的下一个 */
    struct Entry *prev;   /* LRU 前一个（更近使用的） */
    struct Entry *next;   /* LRU 后一个（更久未使用的） */
} Entry;

struct KVStore {
    Entry **buckets;
    int bucket_count;
    int size;
    int capacity;
    Entry *head;          /* LRU 链表头：最近刚用过 */
    Entry *tail;          /* LRU 链表尾：最久没用，优先淘汰 */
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

/* 把结点 e 从 LRU 链表里摘掉（不释放内存） */
static void lru_remove(KVStore *kv, Entry *e) {
    if (e->prev) e->prev->next = e->next;
    else kv->head = e->next;

    if (e->next) e->next->prev = e->prev;
    else kv->tail = e->prev;

    e->prev = e->next = NULL;
}

/* 把结点 e 挂到 LRU 最前面（变成最近使用） */
static void lru_push_front(KVStore *kv, Entry *e) {
    e->prev = NULL;
    e->next = kv->head;
    if (kv->head) kv->head->prev = e;
    else kv->tail = e;
    kv->head = e;
}

/* 访问了 e，把它挪到最前面 */
static void lru_touch(KVStore *kv, Entry *e) {
    if (kv->head == e) return;
    lru_remove(kv, e);
    lru_push_front(kv, e);
}

/* 从哈希桶链表里摘掉 e（不释放内存） */
static void hash_remove(KVStore *kv, Entry *e) {
    unsigned int idx = hash_str(e->key) % kv->bucket_count;
    Entry **pp = &kv->buckets[idx];
    while (*pp) {
        if (*pp == e) {
            *pp = e->hnext;
            e->hnext = NULL;
            return;
        }
        pp = &(*pp)->hnext;
    }
}

/* 容量满时，淘汰最久未使用的 tail 结点 */
static void evict_one(KVStore *kv) {
    Entry *victim = kv->tail;
    if (!victim) return;

    lru_remove(kv, victim);
    hash_remove(kv, victim);

    free(victim->key);
    free(victim->value);
    free(victim);
    kv->size--;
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
    kv->head = kv->tail = NULL;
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
            lru_touch(kv, e);
            return 0;
        }
        e = e->hnext;
    }

    if (kv->size >= kv->capacity) {
        evict_one(kv);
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

    unsigned int idx2 = hash_str(key) % kv->bucket_count;
    ne->hnext = kv->buckets[idx2];
    kv->buckets[idx2] = ne;

    lru_push_front(kv, ne);
    kv->size++;
    return 0;
}

char *kv_get(KVStore *kv, const char *key) {
    if (!kv || !key) return NULL;
    unsigned int idx = hash_str(key) % kv->bucket_count;
    Entry *e = kv->buckets[idx];
    while (e) {
        if (strcmp(e->key, key) == 0) {
            lru_touch(kv, e);
            return e->value;
        }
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
            lru_remove(kv, e);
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
    Entry *e = kv->head;
    while (e) {
        Entry *next = e->next;
        free(e->key);
        free(e->value);
        free(e);
        e = next;
    } 
    free(kv->buckets);
    free(kv);
}