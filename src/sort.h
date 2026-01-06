#ifndef SORT_H
#define SORT_H

#include "book.h"

// books.items'i BOZMADAN sıralı bir kopya üretir.
// caller free() eder.
Book* copy_books(const BookArray* books);

// MergeSort: yıla göre artan (eski -> yeni)
void mergesort_books_by_year(Book* arr, size_t n);

// QuickSort: başlığa göre alfabetik (case-insensitive basit)
void quicksort_books_by_title(Book* arr, int left, int right);

#endif
