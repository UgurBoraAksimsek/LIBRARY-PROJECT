#include "io.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void trim_newline(char* s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static void safe_copy(char* dst, size_t dstsz, const char* src) {
    if (dstsz == 0) return;
    strncpy(dst, src ? src : "", dstsz - 1);
    dst[dstsz - 1] = '\0';
}

// Basit CSV: alanların içinde virgül ve tırnak YOK varsayımı
static int parse_book_csv_line(const char* line, Book* b) {
    char buf[512];
    safe_copy(buf, sizeof(buf), line);
    trim_newline(buf);

    char* fields[6] = {0};
    int count = 0;

    char* save = NULL;
    char* tok = strtok_r(buf, ",", &save);
    while (tok && count < 6) {
        fields[count++] = tok;
        tok = strtok_r(NULL, ",", &save);
    }
    if (count != 6) return 0;

    safe_copy(b->isbn, sizeof(b->isbn), fields[0]);
    safe_copy(b->title, sizeof(b->title), fields[1]);
    safe_copy(b->author, sizeof(b->author), fields[2]);
    b->year = atoi(fields[3]);
    safe_copy(b->tags, sizeof(b->tags), fields[4]);
    b->available = atoi(fields[5]) ? 1 : 0;

    if (b->isbn[0] == '\0' || b->title[0] == '\0') return 0;
    return 1;
}

int load_books_csv(const char* path, BookArray* out) {
    FILE* f = fopen(path, "r");
    if (!f) return 0;

    char line[512];

    // header
    if (!fgets(line, sizeof(line), f)) {
        fclose(f);
        return 0;
    }

    while (fgets(line, sizeof(line), f)) {
        Book b;
        if (!parse_book_csv_line(line, &b)) {
            continue; // bozuk satırı atla
        }
        if (!bookarray_push(out, &b)) {
            fclose(f);
            return 0;
        }
    }

    fclose(f);
    return 1;
}
