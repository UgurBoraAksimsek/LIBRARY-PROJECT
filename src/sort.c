#include "sort.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

Book* copy_books(const BookArray* books) {
    if (!books || books->size == 0) return NULL;
    Book* c = (Book*)malloc(sizeof(Book) * books->size);
    if (!c) return NULL;
    memcpy(c, books->items, sizeof(Book) * books->size);
    return c;
}

/* ---------------- MergeSort (by year) ---------------- */

static void merge_by_year(Book* arr, Book* tmp, size_t l, size_t m, size_t r) {
    size_t i = l, j = m, k = l;
    while (i < m && j < r) {
        if (arr[i].year <= arr[j].year) tmp[k++] = arr[i++];
        else                         tmp[k++] = arr[j++];
    }
    while (i < m) tmp[k++] = arr[i++];
    while (j < r) tmp[k++] = arr[j++];

    for (size_t t = l; t < r; t++) arr[t] = tmp[t];
}

static void mergesort_rec(Book* arr, Book* tmp, size_t l, size_t r) {
    if (r - l <= 1) return;
    size_t m = l + (r - l) / 2;
    mergesort_rec(arr, tmp, l, m);
    mergesort_rec(arr, tmp, m, r);
    merge_by_year(arr, tmp, l, m, r);
}

void mergesort_books_by_year(Book* arr, size_t n) {
    if (!arr || n < 2) return;
    Book* tmp = (Book*)malloc(sizeof(Book) * n);
    if (!tmp) return;
    mergesort_rec(arr, tmp, 0, n);
    free(tmp);
}

/* ---------------- QuickSort (by title) ---------------- */

static int ci_cmp_char(char a, char b) {
    unsigned char ca = (unsigned char)tolower((unsigned char)a);
    unsigned char cb = (unsigned char)tolower((unsigned char)b);
    return (int)ca - (int)cb;
}

// basit case-insensitive string compare (ASCII)
static int ci_strcmp(const char* a, const char* b) {
    while (*a && *b) {
        int d = ci_cmp_char(*a, *b);
        if (d != 0) return d;
        a++; b++;
    }
    return (int)(unsigned char)tolower((unsigned char)*a) -
           (int)(unsigned char)tolower((unsigned char)*b);
}

static void swap_book(Book* a, Book* b) {
    Book t = *a;
    *a = *b;
    *b = t;
}

void quicksort_books_by_title(Book* arr, int left, int right) {
    if (!arr || left >= right) return;

    int i = left;
    int j = right;
    Book pivot = arr[left + (right - left) / 2];

    while (i <= j) {
        while (ci_strcmp(arr[i].title, pivot.title) < 0) i++;
        while (ci_strcmp(arr[j].title, pivot.title) > 0) j--;
        if (i <= j) {
            swap_book(&arr[i], &arr[j]);
            i++;
            j--;
        }
    }

    if (left < j)  quicksort_books_by_title(arr, left, j);
    if (i < right) quicksort_books_by_title(arr, i, right);
}
