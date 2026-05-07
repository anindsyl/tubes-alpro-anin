#include "cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
 * F004 - Caching  (implementasi)
 * ============================================================ */

/* --- normalizeUrlKey ---------------------------------------- */
int normalizeUrlKey(const char *url) {
    int sum = 0;
    while (*url) {
        sum += (unsigned char)(*url);
        url++;
    }
    return sum % 997;
}

/* --- hash: map normalizeUrlKey → tabel slot ----------------- */
static int hash_url(const char *url) {
    return normalizeUrlKey(url) % CACHE_TABLE_SIZE;
}

/* --- Inisialisasi ------------------------------------------ */
void cache_init(Cache *cache) {
    for (int i = 0; i < CACHE_TABLE_SIZE; i++)
        cache->table[i] = NULL;
    cache->count     = 0;
    cache->lru_clock = 0;
}

/* --- Cari entry di bucket ---------------------------------- */
static CacheNode *find_node(Cache *cache, const char *url) {
    int slot = hash_url(url);
    CacheNode *cur = cache->table[slot];
    while (cur) {
        if (strcmp(cur->url, url) == 0)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

/* --- cache_get --------------------------------------------- */
const char *cache_get(Cache *cache, const char *url) {
    CacheNode *node = find_node(cache, url);
    if (!node) return NULL;
    /* Refresh LRU order */
    node->lru_order = ++cache->lru_clock;
    return node->content;
}

/* --- Evict LRU (entry paling lama tidak dipakai) ----------- */
static void evict_lru(Cache *cache) {
    /* Cari node dengan lru_order terkecil */
    CacheNode *lru_node = NULL;
    CacheNode *lru_prev = NULL;
    int        lru_slot = -1;

    for (int i = 0; i < CACHE_TABLE_SIZE; i++) {
        CacheNode *prev = NULL;
        CacheNode *cur  = cache->table[i];
        while (cur) {
            if (!lru_node || cur->lru_order < lru_node->lru_order) {
                lru_node = cur;
                lru_prev = prev;
                lru_slot = i;
            }
            prev = cur;
            cur  = cur->next;
        }
    }

    if (!lru_node) return; /* cache kosong, tidak seharusnya terjadi */

    /* Lepas dari linked list di slot-nya */
    if (lru_prev)
        lru_prev->next = lru_node->next;
    else
        cache->table[lru_slot] = lru_node->next;

    free(lru_node);
    cache->count--;
}

/* --- cache_put --------------------------------------------- */
void cache_put(Cache *cache, const char *url, const char *content) {
    /* Jika sudah ada → update saja */
    CacheNode *node = find_node(cache, url);
    if (node) {
        strncpy(node->content, content, MAX_CONTENT_LEN - 1);
        node->content[MAX_CONTENT_LEN - 1] = '\0';
        node->lru_order = ++cache->lru_clock;
        return;
    }

    /* Cache penuh → evict LRU */
    if (cache->count >= CACHE_MAX_AMOUNT)
        evict_lru(cache);

    /* Buat node baru */
    CacheNode *new_node = (CacheNode *)malloc(sizeof(CacheNode));
    if (!new_node) {
        fprintf(stderr, "ERROR: malloc gagal di cache_put\n");
        return;
    }
    strncpy(new_node->url, url, MAX_URL_LEN - 1);
    new_node->url[MAX_URL_LEN - 1] = '\0';
    strncpy(new_node->content, content, MAX_CONTENT_LEN - 1);
    new_node->content[MAX_CONTENT_LEN - 1] = '\0';
    new_node->lru_order = ++cache->lru_clock;

    /* Insert di depan bucket (prepend) */
    int slot = hash_url(url);
    new_node->next    = cache->table[slot];
    cache->table[slot] = new_node;
    cache->count++;
}

/* --- cache_remove ------------------------------------------ */
int cache_remove(Cache *cache, const char *url) {
    int slot       = hash_url(url);
    CacheNode *prev = NULL;
    CacheNode *cur  = cache->table[slot];

    while (cur) {
        if (strcmp(cur->url, url) == 0) {
            if (prev)
                prev->next = cur->next;
            else
                cache->table[slot] = cur->next;
            free(cur);
            cache->count--;
            return 1; /* berhasil dihapus */
        }
        prev = cur;
        cur  = cur->next;
    }
    return 0; /* tidak ditemukan */
}

/* --- cache_contains ---------------------------------------- */
int cache_contains(Cache *cache, const char *url) {
    return find_node(cache, url) != NULL;
}

/* --- cache_update ------------------------------------------ */
int cache_update(Cache *cache, const char *url, const char *new_content) {
    CacheNode *node = find_node(cache, url);
    if (!node) return 0;
    strncpy(node->content, new_content, MAX_CONTENT_LEN - 1);
    node->content[MAX_CONTENT_LEN - 1] = '\0';
    node->lru_order = ++cache->lru_clock;
    return 1;
}

/* --- cache_destroy ----------------------------------------- */
void cache_destroy(Cache *cache) {
    for (int i = 0; i < CACHE_TABLE_SIZE; i++) {
        CacheNode *cur = cache->table[i];
        while (cur) {
            CacheNode *tmp = cur->next;
            free(cur);
            cur = tmp;
        }
        cache->table[i] = NULL;
    }
    cache->count = 0;
}

/* --- cache_print (debug) ----------------------------------- */
void cache_print(const Cache *cache) {
    printf("=== Cache (%d/%d) ===\n", cache->count, CACHE_MAX_AMOUNT);
    for (int i = 0; i < CACHE_TABLE_SIZE; i++) {
        CacheNode *cur = cache->table[i];
        while (cur) {
            printf("  [slot %2d | lru=%3d] %s\n", i, cur->lru_order, cur->url);
            cur = cur->next;
        }
    }
}
