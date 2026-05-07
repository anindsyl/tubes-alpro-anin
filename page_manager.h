#ifndef PAGE_MANAGER_H
#define PAGE_MANAGER_H

/* ============================================================
 * F005 - Page Management (Add, Edit, Delete)
 * Mengelola database halaman web utama menggunakan ADT Set
 * (implementasi: array dinamis / linked list).
 * Menjaga konsistensi dengan Cache dan Web Graph.
 * ============================================================ */

#include "cache.h"

#define MAX_LINKED_PAGES 32   /* maks linked page per halaman */

/* ----- Struktur satu halaman web ----- */
typedef struct Page {
    int  id;
    char url[MAX_URL_LEN];
    char content[MAX_CONTENT_LEN];

    /* Linked pages (Web Graph) */
    int  linked_ids[MAX_LINKED_PAGES];  /* id halaman yang ditautkan */
    int  linked_count;

    struct Page *next;  /* untuk linked list di PageSet */
} Page;

/* ----- ADT Set (database halaman web) ----- */
typedef struct {
    Page *head;
    int   count;
    int   max_id;   /* untuk auto-increment ID */
} PageSet;

/* ----- Operasi PageSet ----- */
void pageset_init(PageSet *ps);

/* Cari halaman berdasarkan URL. Return NULL jika tidak ada. */
Page *pageset_find_by_url(PageSet *ps, const char *url);

/* Cari halaman berdasarkan ID. Return NULL jika tidak ada. */
Page *pageset_find_by_id(PageSet *ps, int id);

/* Tambah halaman baru. Return 0 jika URL sudah ada, 1 jika sukses. */
int pageset_add(PageSet *ps, const char *url, const char *content);

/* Hapus semua halaman. Bebaskan memori. */
void pageset_destroy(PageSet *ps);

/* ----- Operasi F005 ----- */

/*
 * add_page: Tambah halaman baru ke database.
 *   - Validasi URL sudah dilakukan sebelum memanggil fungsi ini.
 *   - linked_urls : array string URL yang akan ditautkan
 *   - linked_count: jumlah linked URL
 *   - cache       : untuk menjaga konsistensi (tidak perlu update saat add baru)
 * Return: 1 sukses, 0 URL sudah ada
 */
int page_add(PageSet *ps, Cache *cache,
             const char *url,
             const char *content,
             char linked_urls[][MAX_URL_LEN], int linked_count);

/*
 * edit_page: Edit konten dan/atau linked pages.
 *   - new_content NULL atau "" → konten tidak diubah (SKIP '.')
 *   - new_linked NULL / linked_count < 0 → linked pages tidak diubah (SKIP)
 *   - cache diupdate jika URL ada di cache
 * Return: 1 sukses, 0 URL tidak ditemukan
 */
int page_edit(PageSet *ps, Cache *cache,
              const char *url,
              const char *new_content,        /* NULL = tidak ubah */
              char new_linked[][MAX_URL_LEN], /* NULL = tidak ubah */
              int  new_linked_count);

/*
 * delete_page: Hapus halaman dari database.
 *   - Hapus dari cache jika ada.
 *   - Hapus semua referensi ke halaman ini di linked_pages halaman lain.
 * Return: 1 sukses, 0 URL tidak ditemukan
 */
int page_delete(PageSet *ps, Cache *cache, const char *url);

/* ----- Helper I/O untuk F005 ----- */

/* Baca konten multi-baris dari stdin sampai '.' di baris sendiri.
 * Hasil disimpan di buf (ukuran buf_size). */
void read_multiline_content(char *buf, int buf_size);

/* Baca linked pages dari stdin sampai "DONE".
 * Hanya URL yang ADA di PageSet yang diterima.
 * Hasil disimpan di out_urls. Return jumlah URL valid. */
int read_linked_pages(PageSet *ps, char out_urls[][MAX_URL_LEN], int max_count);

/* ----- Command handlers (dipanggil dari main loop) ----- */
void cmd_add_page(PageSet *ps, Cache *cache, const char *url);
void cmd_edit_page(PageSet *ps, Cache *cache, const char *url);
void cmd_delete_page(PageSet *ps, Cache *cache, const char *url);

#endif /* PAGE_MANAGER_H */
