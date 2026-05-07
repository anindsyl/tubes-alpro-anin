/* ============================================================
 * Contoh integrasi F004 + F005 dengan main loop sederhana.
 * File ini menunjukkan cara memakai cache.h & page_manager.h
 * dari main browser. Sesuaikan dengan kode tim kamu.
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cache.h"
#include "page_manager.h"

/* ---- Validasi URL sederhana (E01) ------------------------- */
/* Implementasi manual tanpa regex library.                    */
static int is_valid_url(const char *url) {
    if (!url || url[0] == '\0') return 0;

    /* Tidak boleh diawali '-' */
    if (url[0] == '-') return 0;

    /* Iterasi karakter */
    int  i   = 0;
    int  len = strlen(url);
    int  dot_found = 0;
    int  segment_len = 0;

    while (i < len) {
        char c = url[i];
        if (c == '.') {
            /* Segmen sebelum titik tidak boleh diakhiri '-' */
            if (segment_len == 0) return 0;
            if (url[i - 1] == '-') return 0;
            dot_found    = 1;
            segment_len  = 0;
        } else if ((c >= 'A' && c <= 'Z') ||
                   (c >= 'a' && c <= 'z') ||
                   (c >= '0' && c <= '9') ||
                   c == '-') {
            segment_len++;
            if (segment_len > 63) return 0;
        } else {
            return 0; /* karakter tidak valid */
        }
        i++;
    }

    /* Harus ada setidaknya satu '.' */
    if (!dot_found) return 0;
    /* TLD terakhir harus >= 2 karakter huruf saja */
    if (segment_len < 2) return 0;
    /* TLD tidak boleh berisi angka atau '-' (cek karakter terakhir segment) */
    /* (simplified: cek segment terakhir hanya huruf) */
    int tld_start = len - segment_len;
    for (int j = tld_start; j < len; j++) {
        char c = url[j];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')))
            return 0;
    }

    return 1;
}

/* ---- open_page: mendemonstrasikan F004 -------------------- */
static void cmd_open_page(PageSet *ps, Cache *cache, const char *url) {
    /* Coba ambil dari cache dulu */
    const char *content = cache_get(cache, url);
    if (content) {
        printf("[Status: Cache-Hit] Mengambil data dari cache...\n\n");
        printf("%s\n", content);
    } else {
        /* Linear search di database */
        Page *p = pageset_find_by_url(ps, url);
        if (!p) {
            printf("404 Not Found! Halaman tidak ditemukan.\n");
            return;
        }
        printf("[Status: Cache-Miss] Mengambil data dari database...\n\n");
        printf("%s\n", p->content);

        /* Simpan ke cache */
        cache_put(cache, url, p->content);

        /* Tampilkan linked pages */
        if (p->linked_count > 0) {
            printf("\nLinked pages:\n");
            for (int i = 0; i < p->linked_count; i++) {
                Page *linked = pageset_find_by_id(ps, p->linked_ids[i]);
                if (linked)
                    printf("[%d] %s\n", i + 1, linked->url);
            }
        }
    }
}

/* ---- main loop minimal ------------------------------------ */
int main(void) {
    PageSet ps;
    Cache   cache;

    pageset_init(&ps);
    cache_init(&cache);

    /* Seed data contoh */
    pageset_add(&ps, "mysteryshack.com",
                "SELAMAT DATANG DI MYSTERY SHACK!\n"
                "Tempat paling ajaib di Nangor Falls.");
    pageset_add(&ps, "topi-pinus-original.com",
                "TOPI PINUS IKONIK - SEPERTI YANG DIPAKAI ANAK ITU!\n"
                "Stok terbatas!");
    pageset_add(&ps, "gideon-tent.org",
                "TENDA GIDEON - MAGIC SHOW TERBAIK DI NANGOR FALLS!\n"
                "Tersedia setiap akhir pekan.");

    printf("=== Browser IF1210 - F004 & F005 Demo ===\n");
    printf("Commands: open, add_page, edit_page, delete_page, cache_debug, exit\n\n");

    char line[512];
    while (1) {
        printf(">>> ");
        if (!fgets(line, sizeof(line), stdin)) break;

        /* Hapus newline */
        int len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';
        if (len == 0) continue;

        /* Parse command + argumen */
        char cmd[64]  = {0};
        char arg[256] = {0};
        sscanf(line, "%63s %255s", cmd, arg);

        if (strcmp(cmd, "exit") == 0) {
            printf("Sampai jumpa!\n");
            break;

        } else if (strcmp(cmd, "open") == 0) {
            if (arg[0] == '\0') { printf("Usage: open <url>\n"); continue; }
            if (!is_valid_url(arg)) { printf("Format URL tidak valid!\n"); continue; }
            cmd_open_page(&ps, &cache, arg);

        } else if (strcmp(cmd, "add_page") == 0) {
            if (arg[0] == '\0') { printf("Usage: add_page <url>\n"); continue; }
            if (!is_valid_url(arg)) { printf("Format URL tidak valid!\n"); continue; }
            cmd_add_page(&ps, &cache, arg);

        } else if (strcmp(cmd, "edit_page") == 0) {
            if (arg[0] == '\0') { printf("Usage: edit_page <url>\n"); continue; }
            if (!is_valid_url(arg)) { printf("Format URL tidak valid!\n"); continue; }
            cmd_edit_page(&ps, &cache, arg);

        } else if (strcmp(cmd, "delete_page") == 0) {
            if (arg[0] == '\0') { printf("Usage: delete_page <url>\n"); continue; }
            if (!is_valid_url(arg)) { printf("Format URL tidak valid!\n"); continue; }
            cmd_delete_page(&ps, &cache, arg);

        } else if (strcmp(cmd, "cache_debug") == 0) {
            cache_print(&cache);

        } else {
            printf("Command tidak dikenal: %s\n", cmd);
        }
    }

    /* Cleanup */
    cache_destroy(&cache);
    pageset_destroy(&ps);
    return 0;
}
