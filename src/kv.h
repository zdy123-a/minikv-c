#ifndef KV_H
#define KV_H

typedef struct KVStore KVStore;

KVStore *kv_init(int capacity, int bucket_count);
int kv_set(KVStore *kv, const char *key, const char *value);
char *kv_get(KVStore *kv, const char *key);
int kv_del(KVStore *kv, const char *key);
void kv_free(KVStore *kv);

#endif