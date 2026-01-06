#ifndef BOOK_H
#define BOOK_H

#include <stddef.h>

#define ISBN_MAX   32
#define TITLE_MAX  128
#define AUTHOR_MAX 96
#define TAGS_MAX   128

typedef struct {
    char isbn[ISBN_MAX];
    char title[TITLE_MAX];
    char author[AUTHOR_MAX];
    int  year;
    char tags[TAGS_MAX];   // "fantasy;magic"
    int  available;        // 0/1
} Book;

typedef struct {
    Book*  items;
    size_t size;
    size_t cap;
} BookArray;

void bookarray_init(BookArray* a);
void bookarray_free(BookArray* a);
int  bookarray_push(BookArray* a, const Book* b);
int  bookarray_remove_at(BookArray* a, size_t idx);
int  bookarray_find_isbn(const BookArray* a, const char* isbn); // yoksa -1

typedef struct {
    char isbn[ISBN_MAX];
    size_t book_index;   // books.items içindeki index
} IsbnIndexEntry;

typedef struct {
    IsbnIndexEntry* items;
    size_t size;
    size_t cap;
} IsbnIndex;

void isbnindex_init(IsbnIndex* ix);
void isbnindex_free(IsbnIndex* ix);
int  isbnindex_build(IsbnIndex* ix, const BookArray* books);
int  isbnindex_find(const IsbnIndex* ix, const char* isbn); // bulursa entry index, yoksa -1

#endif
