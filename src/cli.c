#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "book.h"
#include "io.h"

static void json_escape_print(const char* s) {
    for (const unsigned char* p = (const unsigned char*)s; *p; p++) {
        unsigned char c = *p;
        if (c == '\\') fputs("\\\\", stdout);
        else if (c == '"') fputs("\\\"", stdout);
        else if (c == '\n') fputs("\\n", stdout);
        else if (c == '\r') fputs("\\r", stdout);
        else if (c == '\t') fputs("\\t", stdout);
        else putchar((int)c);
    }
}

static void print_book_json(const Book* b) {
    printf("{\"isbn\":\""); json_escape_print(b->isbn);
    printf("\",\"title\":\""); json_escape_print(b->title);
    printf("\",\"author\":\""); json_escape_print(b->author);
    printf("\",\"year\":%d", b->year);
    printf(",\"tags\":\""); json_escape_print(b->tags);
    printf("\",\"available\":%d}", b->available);
}

static int contains_case_insensitive(const char* haystack, const char* needle) {
    if (!needle || !*needle) return 1;
    if (!haystack) return 0;

    size_t nlen = strlen(needle);
    for (const char* h = haystack; *h; h++) {
        size_t i = 0;
        while (i < nlen) {
            unsigned char hc = (unsigned char)h[i];
            unsigned char nc = (unsigned char)needle[i];
            if (!hc) break;
            if (tolower(hc) != tolower(nc)) break;
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

static int cmd_list(const char* path) {
    BookArray books;
    bookarray_init(&books);

    if (!load_books_csv(path, &books)) {
        printf("{\"ok\":false,\"error\":\"load_failed\"}\n");
        bookarray_free(&books);
        return 1;
    }

    printf("{\"ok\":true,\"books\":[");
    for (size_t i = 0; i < books.size; i++) {
        print_book_json(&books.items[i]);
        if (i + 1 < books.size) putchar(',');
    }
    printf("]}\n");

    bookarray_free(&books);
    return 0;
}

static int cmd_search_isbn(const char* path, const char* isbn) {
    BookArray books;
    bookarray_init(&books);

    if (!load_books_csv(path, &books)) {
        printf("{\"ok\":false,\"error\":\"load_failed\"}\n");
        bookarray_free(&books);
        return 1;
    }

    int idx = bookarray_find_isbn(&books, isbn);
    if (idx < 0) {
        printf("{\"ok\":false,\"error\":\"not_found\"}\n");
        bookarray_free(&books);
        return 0;
    }

    printf("{\"ok\":true,\"book\":");
    print_book_json(&books.items[idx]);
    printf("}\n");

    bookarray_free(&books);
    return 0;
}

static int cmd_search_title(const char* path, const char* q) {
    BookArray books;
    bookarray_init(&books);

    if (!load_books_csv(path, &books)) {
        printf("{\"ok\":false,\"error\":\"load_failed\"}\n");
        bookarray_free(&books);
        return 1;
    }

    printf("{\"ok\":true,\"books\":[");
    int first = 1;
    for (size_t i = 0; i < books.size; i++) {
        if (contains_case_insensitive(books.items[i].title, q)) {
            if (!first) putchar(',');
            print_book_json(&books.items[i]);
            first = 0;
        }
    }
    printf("]}\n");

    bookarray_free(&books);
    return 0;
}

static int write_books_csv(const char* path, const BookArray* books) {
    FILE* f = fopen(path, "w");
    if (!f) return 0;

    fprintf(f, "isbn,title,author,year,tags,available\n");
    for (size_t i = 0; i < books->size; i++) {
        const Book* b = &books->items[i];
        fprintf(f, "%s,%s,%s,%d,%s,%d\n",
                b->isbn, b->title, b->author, b->year, b->tags, b->available);
    }
    fclose(f);
    return 1;
}

static int cmd_add_fields(const char* path,
                          const char* isbn,
                          const char* title,
                          const char* author,
                          int year,
                          const char* tags,
                          int available) {
    BookArray books;
    bookarray_init(&books);

    if (load_books_csv(path, &books)) {
        if (bookarray_find_isbn(&books, isbn) >= 0) {
            printf("{\"ok\":false,\"error\":\"duplicate_isbn\"}\n");
            bookarray_free(&books);
            return 0;
        }
    }
    bookarray_free(&books);

    FILE* f = fopen(path, "a");
    if (!f) {
        printf("{\"ok\":false,\"error\":\"write_failed\"}\n");
        return 1;
    }

    fprintf(f, "%s,%s,%s,%d,%s,%d\n", isbn, title, author, year, tags, available);
    fclose(f);

    Book b;
    memset(&b, 0, sizeof(b));
    snprintf(b.isbn, sizeof(b.isbn), "%s", isbn);
    snprintf(b.title, sizeof(b.title), "%s", title);
    snprintf(b.author, sizeof(b.author), "%s", author);
    b.year = year;
    snprintf(b.tags, sizeof(b.tags), "%s", tags);
    b.available = available;

    printf("{\"ok\":true,\"book\":");
    print_book_json(&b);
    printf("}\n");
    return 0;
}

static int cmd_delete_isbn(const char* path, const char* isbn) {
    BookArray books;
    bookarray_init(&books);

    if (!load_books_csv(path, &books)) {
        printf("{\"ok\":false,\"error\":\"load_failed\"}\n");
        bookarray_free(&books);
        return 1;
    }

    int idx = bookarray_find_isbn(&books, isbn);
    if (idx < 0) {
        printf("{\"ok\":false,\"error\":\"not_found\"}\n");
        bookarray_free(&books);
        return 0;
    }

    Book deleted = books.items[idx];
    bookarray_remove_at(&books, idx);

    if (!write_books_csv(path, &books)) {
        printf("{\"ok\":false,\"error\":\"write_failed\"}\n");
        bookarray_free(&books);
        return 1;
    }

    printf("{\"ok\":true,\"deleted\":");
    print_book_json(&deleted);
    printf("}\n");

    bookarray_free(&books);
    return 0;
}

int main(int argc, char** argv) {
    const char* path = "data/books.csv";

    if (argc < 2) {
        printf("{\"ok\":false,\"error\":\"usage\"}\n");
        return 1;
    }

    if (strcmp(argv[1], "list") == 0)
        return cmd_list(path);

    if (strcmp(argv[1], "search-isbn") == 0 && argc >= 3)
        return cmd_search_isbn(path, argv[2]);

    if (strcmp(argv[1], "search-title") == 0 && argc >= 3)
        return cmd_search_title(path, argv[2]);

    if (strcmp(argv[1], "add") == 0) {
        if (argc < 8) {
            printf("{\"ok\":false,\"error\":\"usage\"}\n");
            return 1;
        }
        const char* isbn = argv[2];
        const char* title = argv[3];
        const char* author = argv[4];
        int year = atoi(argv[5]);
        const char* tags = argv[6];
        int available = atoi(argv[7]);
        return cmd_add_fields(path, isbn, title, author, year, tags, available);
    }

    if (strcmp(argv[1], "delete") == 0 && argc >= 3)
        return cmd_delete_isbn(path, argv[2]);

    printf("{\"ok\":false,\"error\":\"unknown_command\"}\n");
    return 1;
}
