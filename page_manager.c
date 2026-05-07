#include "page_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
 * F005 - Page Management  (implementasi)
 * ============================================================ */

/* --- pageset_init ------------------------------------------ */
void pageset_init(PageSet *ps) {
    ps->head    = NULL;
    ps->count   = 0;
    ps->max_id  = 0;
}

/* --- pageset_find_by_url ----------------------------------- */
Page *pageset_find_by_url(PageSet *ps, const char *url) {
    Page *cur = ps->head;
    while (cur) {
        if (strcmp(cur->url, url) == 0) return cur;
        cur = cur->next;
    }
    return NULL;
}

/* --- pageset_find_by_id ------------------------------------ */
Page *pageset_find_by_id(PageSet *ps, int id) {
    Page *cur = ps->head;
    while (cur) {
        if (cur->id == id) return cur;
        cur = cur->next;
    }
    return NULL;
}

/* --- pageset_add (internal, tanpa cache/web-graph logic) --- */
int pageset_add(PageSet *ps, const char *url, const char *content) {
    if (pageset_find_by_url(ps, url)) return 0; /* sudah ada */

    Page *p = (Page *)malloc(sizeof(Page));
    if (!p) { fprintf(stderr, "malloc gagal\n"); return 0; }

    ps->max_id++;
    p->id = ps->max_id;

    strncpy(p->url, url, MAX_URL_LEN - 1);
    p->url[MAX_URL_LEN - 1] = '\0';

    strncpy(p->content, content, MAX_CONTENT_LEN - 1);
    p->content[MAX_CONTENT_LEN - 1] = '\0';

    p->linked_count = 0;

    /* Prepend ke linked list */
    p->next  = ps->head;
    ps->head = p;
    ps->count++;
    return 1;
}

/* --- pageset_destroy --------------------------------------- */
void pageset_destroy(PageSet *ps) {
    Page *cur = ps->head;
    while (cur) {
        Page *tmp = cur->next;
        free(cur);
        cur = tmp;
    }
    ps->head  = NULL;
    ps->count = 0;
}

/* =========================================================== */
/*  Operasi F005                                               */
/* =========================================================== */

/* --- page_add ---------------------------------------------- */
int page_add(PageSet *ps, Cache *cache,
             const char *url,
             const char *content,
             char linked_urls[][MAX_URL_LEN], int linked_count)
{
    /* Cek duplikat */
    if (pageset_find_by_url(ps, url)) return 0;

    /* Buat page baru */
    Page *p = (Page *)malloc(sizeof(Page));
    if (!p) { fprintf(stderr, "malloc gagal\n"); return 0; }

    ps->max_id++;
    p->id = ps->max_id;

    strncpy(p->url, url, MAX_URL_LEN - 1);
    p->url[MAX_URL_LEN - 1] = '\0';

    strncpy(p->content, content, MAX_CONTENT_LEN - 1);
    p->content[MAX_CONTENT_LEN - 1] = '\0';

    /* Resolve linked pages → simpan sebagai ID */
    p->linked_count = 0;
    for (int i = 0; i < linked_count && p->linked_count < MAX_LINKED_PAGES; i++) {
        Page *linked = pageset_find_by_url(ps, linked_urls[i]);
        if (linked) {
            p->linked_ids[p->linked_count++] = linked->id;
        }
    }

    /* Prepend */
    p->next  = ps->head;
    ps->head = p;
    ps->count++;

    /* Cache tidak perlu diupdate saat add (belum pernah diakses) */
    (void)cache;
    return 1;
}

/* --- page_edit --------------------------------------------- */
int page_edit(PageSet *ps, Cache *cache,
              const char *url,
              const char *new_content,
              char new_linked[][MAX_URL_LEN],
              int  new_linked_count)
{
    Page *p = pageset_find_by_url(ps, url);
    if (!p) return 0;

    /* Update konten jika tidak NULL dan tidak kosong */
    if (new_content && new_content[0] != '\0') {
        strncpy(p->content, new_content, MAX_CONTENT_LEN - 1);
        p->content[MAX_CONTENT_LEN - 1] = '\0';

        /* Sinkronisasi cache */
        if (cache_contains(cache, url)) {
            cache_update(cache, url, new_content);
            printf("[Status: Cache-Hit] Konten di cache diperbarui.\n");
        }
    }

    /* Update linked pages jika tidak NULL */
    if (new_linked && new_linked_count >= 0) {
        p->linked_count = 0;
        for (int i = 0; i < new_linked_count && p->linked_count < MAX_LINKED_PAGES; i++) {
            Page *linked = pageset_find_by_url(ps, new_linked[i]);
            if (linked) {
                p->linked_ids[p->linked_count++] = linked->id;
            }
        }
    }

    return 1;
}

/* --- page_delete ------------------------------------------- */
int page_delete(PageSet *ps, Cache *cache, const char *url) {
    /* Cari page yang akan dihapus */
    Page *target = pageset_find_by_url(ps, url);
    if (!target) return 0;
    int target_id = target->id;

    /* 1. Hapus dari cache */
    if (cache_remove(cache, url)) {
        printf("[Status: Cache-Hit] URL ditemukan di cache dan telah dibersihkan.\n");
    }

    /* 2. Bersihkan referensi ke target di semua halaman lain */
    printf("Membersihkan relasi linked pages...\n");
    Page *cur = ps->head;
    while (cur) {
        if (cur->id == target_id) { cur = cur->next; continue; }
        int new_count = 0;
        for (int i = 0; i < cur->linked_count; i++) {
            if (cur->linked_ids[i] != target_id) {
                cur->linked_ids[new_count++] = cur->linked_ids[i];
            }
        }
        cur->linked_count = new_count;
        cur = cur->next;
    }

    /* 3. Hapus dari linked list PageSet */
    Page *prev = NULL;
    cur = ps->head;
    while (cur) {
        if (cur->id == target_id) {
            if (prev)
                prev->next = cur->next;
            else
                ps->head = cur->next;
            free(cur);
            ps->count--;
            return 1;
        }
        prev = cur;
        cur  = cur->next;
    }
    return 0; /* seharusnya tidak sampai sini */
}

/* =========================================================== */
/*  Helper I/O                                                 */
/* =========================================================== */

/* --- read_multiline_content -------------------------------- */
void read_multiline_content(char *buf, int buf_size) {
    buf[0] = '\0';
    char line[512];
    int  total = 0;

    while (1) {
        printf(">>> ");
        if (!fgets(line, sizeof(line), stdin)) break;

        /* Hapus newline */
        int len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';

        /* Baris berisi hanya '.' → selesai */
        if (strcmp(line, ".") == 0) break;

        /* Tambahkan ke buffer */
        if (total + len + 1 < buf_size) {
            if (total > 0) { buf[total++] = '\n'; buf[total] = '\0'; }
            strncpy(buf + total, line, buf_size - total - 1);
            total += len;
            buf[total] = '\0';
        }
    }
}

/* --- read_linked_pages ------------------------------------- */
int read_linked_pages(PageSet *ps, char out_urls[][MAX_URL_LEN], int max_count) {
    int count = 0;
    char line[MAX_URL_LEN];

    while (count < max_count) {
        printf(">>> ");
        if (!fgets(line, sizeof(line), stdin)) break;

        /* Hapus newline */
        int len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';

        if (strcmp(line, "DONE") == 0) break;

        /* Validasi URL ada di PageSet */
        if (pageset_find_by_url(ps, line)) {
            strncpy(out_urls[count], line, MAX_URL_LEN - 1);
            out_urls[count][MAX_URL_LEN - 1] = '\0';
            count++;
        } else {
            printf("URL tidak ditemukan!\n");
        }
    }
    return count;
}

/* =========================================================== */
/*  Command Handlers                                           */
/* =========================================================== */

/* --- cmd_add_page ------------------------------------------ */
void cmd_add_page(PageSet *ps, Cache *cache, const char *url) {
    /* Cek duplikat */
    if (pageset_find_by_url(ps, url)) {
        printf("Sudah terdapat halaman dengan url %s. Gunakan url lain yang belum terdaftar!\n", url);
        return;
    }

    /* Baca konten */
    printf("Masukkan konten (Akhiri dengan titik '.' di baris baru):\n");
    char content[MAX_CONTENT_LEN];
    read_multiline_content(content, sizeof(content));

    /* Baca linked pages */
    printf("Masukkan linked pages (Ketik 'DONE' jika sudah selesai):\n");
    char linked_urls[MAX_LINKED_PAGES][MAX_URL_LEN];
    int  linked_count = read_linked_pages(ps, linked_urls, MAX_LINKED_PAGES);

    /* Tambahkan ke database */
    if (page_add(ps, cache, url, content, linked_urls, linked_count)) {
        printf("Halaman %s berhasil ditambahkan!\n", url);
    } else {
        printf("Gagal menambahkan halaman %s.\n", url);
    }
}

/* --- cmd_edit_page ----------------------------------------- */
void cmd_edit_page(PageSet *ps, Cache *cache, const char *url) {
    Page *p = pageset_find_by_url(ps, url);
    if (!p) {
        printf("Tidak ada halaman dengan url %s!\n", url);
        return;
    }

    /* Tampilkan konten & linked pages saat ini */
    /* Cek cache dulu untuk status display */
    if (cache_contains(cache, url)) {
        printf("[Status: Cache-Hit] Mengambil data dari cache...\n\n");
    } else {
        printf("[Status: Cache-Miss] Mengambil data dari database...\n\n");
    }

    printf("Konten saat ini:\n%s\n\n", p->content);

    if (p->linked_count > 0) {
        printf("Linked pages:\n");
        for (int i = 0; i < p->linked_count; i++) {
            Page *linked = pageset_find_by_id(ps, p->linked_ids[i]);
            if (linked)
                printf("[%d] %s\n", i + 1, linked->url);
        }
    } else {
        printf("Linked pages: (tidak ada)\n");
    }
    printf("\n");

    /* Baca konten baru */
    printf("Masukkan konten baru (akhiri dengan '.' atau ketik '.' saja jika tidak ingin mengubah konten):\n");
    char new_content[MAX_CONTENT_LEN];
    read_multiline_content(new_content, sizeof(new_content));
    /* Jika langsung '.', new_content akan kosong → tidak ubah */

    /* Baca linked pages baru */
    printf("Masukkan linked pages baru (Ketik 'DONE' jika sudah selesai, atau ketik 'SKIP' jika tidak ingin mengubah linked pages):\n");

    /* Cek apakah user ketik SKIP */
    char line[MAX_URL_LEN + 8];
    printf(">>> ");
    fgets(line, sizeof(line), stdin);
    int len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';

    char  new_linked[MAX_LINKED_PAGES][MAX_URL_LEN];
    int   new_linked_count = -1; /* -1 = SKIP */

    if (strcmp(line, "SKIP") != 0) {
        new_linked_count = 0;
        /* Proses baris pertama yang sudah dibaca */
        if (strcmp(line, "DONE") != 0) {
            if (pageset_find_by_url(ps, line)) {
                strncpy(new_linked[new_linked_count++], line, MAX_URL_LEN - 1);
            } else {
                printf("URL tidak ditemukan!\n");
            }
            /* Lanjut baca sampai DONE */
            int extra = read_linked_pages(ps, new_linked + new_linked_count,
                                          MAX_LINKED_PAGES - new_linked_count);
            new_linked_count += extra;
        }
    }

    /* Terapkan edit */
    page_edit(ps, cache, url,
              (new_content[0] != '\0') ? new_content : NULL,
              (new_linked_count >= 0)  ? new_linked  : NULL,
              new_linked_count);

    printf("Halaman %s berhasil diperbarui!\n", url);
}

/* --- cmd_delete_page --------------------------------------- */
void cmd_delete_page(PageSet *ps, Cache *cache, const char *url) {
    if (!pageset_find_by_url(ps, url)) {
        printf("Tidak ada halaman dengan url %s!\n", url);
        return;
    }

    if (page_delete(ps, cache, url)) {
        printf("\nHalaman %s berhasil dihapus!\n", url);
    } else {
        printf("Gagal menghapus halaman %s.\n", url);
    }
}
