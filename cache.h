#ifndef CACHE_H
#define CACHE_H

/* ============================================================
 * F004 - Caching
 * Implementasi cache menggunakan ADT Map (hash table dengan
 * chaining). Eviction policy: LRU (Least Recently Used).
 * ============================================================ */

#define CACHE_MAX_AMOUNT 10
#define CACHE_TABLE_SIZE 97   /* prime number untuk distribusi hash */

#define MAX_URL_LEN      256
#define MAX_CONTENT_LEN  2048

/* ----- normalizeUrlKey (WAJIB per spesifikasi) ----- */
/* Rumus: jumlah ASCII semua karakter URL, modulo 997   */
int normalizeUrlKey(const char *url);

/* ----- Struktur Node untuk chaining di hash table ----- */
typedef struct CacheNode {
    char url[MAX_URL_LEN];
    char content[MAX_CONTENT_LEN];
    int  lru_order;          /* makin besar = makin baru dipakai */
    struct CacheNode *next;  /* chaining untuk collision */
} CacheNode;

/* ----- ADT Map (Cache) ----- */
typedef struct {
    CacheNode *table[CACHE_TABLE_SIZE];
    int        count;        /* jumlah entry saat ini */
    int        lru_clock;   /* counter global untuk LRU */
} Cache;

/* ----- Operasi Cache ----- */

/* Inisialisasi cache (wajib dipanggil sekali di awal) */
void cache_init(Cache *cache);

/* Cari URL di cache.
 * Return: pointer ke content string jika Cache-Hit, NULL jika Cache-Miss */
const char *cache_get(Cache *cache, const char *url);

/* Simpan URL + content ke cache.
 * Jika sudah ada → update content & refresh LRU.
 * Jika cache penuh → evict LRU entry terlebih dahulu. */
void cache_put(Cache *cache, const char *url, const char *content);

/* Hapus satu entry dari cache (dipakai oleh delete_page) */
int cache_remove(Cache *cache, const char *url);

/* Cek apakah URL ada di cache (tanpa mengubah LRU order) */
int cache_contains(Cache *cache, const char *url);

/* Update content URL yang sudah ada di cache (dipakai oleh edit_page) */
int cache_update(Cache *cache, const char *url, const char *new_content);

/* Bebaskan semua memori cache */
void cache_destroy(Cache *cache);

/* Debug: cetak isi cache ke stdout */
void cache_print(const Cache *cache);

#endif /* CACHE_H */
