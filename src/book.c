#include <string.h>
#include "book.h"
#include <stdlib.h>

void bookarray_init(BookArray* a) {
    a->items = NULL;
    a->size = 0;
    a->cap = 0;
}

void bookarray_free(BookArray* a) {
    free(a->items);
    a->items = NULL;
    a->size = 0;
    a->cap = 0;
}

int bookarray_push(BookArray* a, const Book* b) {
    if (a->size == a->cap) {
        size_t newcap = (a->cap == 0) ? 16 : a->cap * 2;
        Book* p = (Book*)realloc(a->items, newcap * sizeof(Book));
        if (!p) return 0;
        a->items = p;
        a->cap = newcap;
    }
    a->items[a->size++] = *b;
    return 1;
}

int bookarray_remove_at(BookArray* a, size_t idx) {
    if (!a || idx >= a->size) return 0;

    // idx'den sonraki elemanları sola kaydır
    for (size_t i = idx + 1; i < a->size; i++) {
        a->items[i - 1] = a->items[i];
    }

    a->size--;
    return 1;
}

int bookarray_find_isbn(const BookArray* a, const char* isbn) {
    if (!a || !isbn) return -1;

    for (size_t i = 0; i < a->size; i++) {
        if (strcmp(a->items[i].isbn, isbn) == 0) {
            return (int)i;
        }
    }
    return -1;
}


static int isbnindex_push(IsbnIndex* ix, const IsbnIndexEntry* e) {
    if (ix->size == ix->cap) {
        size_t newcap = (ix->cap == 0) ? 16 : ix->cap * 2;
        IsbnIndexEntry* p = (IsbnIndexEntry*)realloc(ix->items, newcap * sizeof(IsbnIndexEntry));
        if (!p) return 0;
        ix->items = p;
        ix->cap = newcap;
    }
    ix->items[ix->size++] = *e;
    return 1;
}

void isbnindex_init(IsbnIndex* ix) {
    ix->items = NULL;
    ix->size = 0;
    ix->cap = 0;
}

void isbnindex_free(IsbnIndex* ix) {
    free(ix->items);
    ix->items = NULL;
    ix->size = 0;
    ix->cap = 0;
}

static int cmp_isbn_entry(const void* a, const void* b) {
    const IsbnIndexEntry* ea = (const IsbnIndexEntry*)a;
    const IsbnIndexEntry* eb = (const IsbnIndexEntry*)b;
    return strcmp(ea->isbn, eb->isbn);
}

int isbnindex_build(IsbnIndex* ix, const BookArray* books) {
    ix->size = 0; // yeniden kurmak için

    for (size_t i = 0; i < books->size; i++) {
        IsbnIndexEntry e;
        strncpy(e.isbn, books->items[i].isbn, ISBN_MAX - 1);
        e.isbn[ISBN_MAX - 1] = '\0';
        e.book_index = i;

        if (!isbnindex_push(ix, &e)) return 0;
    }

    // Sırala (qsort) -> binary search mümkün olsun
    qsort(ix->items, ix->size, sizeof(IsbnIndexEntry), cmp_isbn_entry);
    return 1;
}

int isbnindex_find(const IsbnIndex* ix, const char* isbn) {
    // klasik binary search
    int lo = 0;
    int hi = (int)ix->size - 1;

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int c = strcmp(ix->items[mid].isbn, isbn);

        if (c == 0) return mid;
        if (c < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

