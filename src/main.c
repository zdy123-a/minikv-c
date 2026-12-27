#include "kv.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    KVStore *kv = kv_init(100, 64);
    if (!kv) {
        fprintf(stderr, "kv_init failed\n");
        return 1;
    }

    char line[1024];
    printf("miniKV ready. Commands: SET k v | GET k | DEL k | EXIT\n");
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = '\0';

        if (strncmp(line, "SET ", 4) == 0) {
            char *key = line + 4;
            char *space = strchr(key, ' ');
            if (!space) {
                printf("usage: SET key value\n");
                continue;
            }
            *space = '\0';
            char *value = space + 1;
            kv_set(kv, key, value);
            printf("OK\n");
        } else if (strncmp(line, "GET ", 4) == 0) {
            char *key = line + 4;
            char *v = kv_get(kv, key);
            printf("%s\n", v ? v : "(nil)");
        } else if (strncmp(line, "DEL ", 4) == 0) {
            char *key = line + 4;
            printf("%s\n", kv_del(kv, key) == 0 ? "OK" : "(nil)");
        } else if (strcmp(line, "EXIT") == 0) {
            break;
        } else {
            printf("unknown command\n");
        }
    }

    kv_free(kv);
    return 0;
}