#include "graph.h"
#include "undo.h"
#include <stdlib.h>
#include "sort.h"
#include "trie.h"
#include <stdio.h>
#include <string.h>
#include "book.h"
#include "io.h"
#include <time.h>


static void print_book(const Book* b) {
    printf("%s | %s | %s | %d | %s | %s\n",
           b->isbn, b->title, b->author,
           b->year, b->tags,
           b->available ? "available" : "borrowed");
}

static int rebuild_indexes(IsbnIndex* ix, Trie* trie, Graph* g, const BookArray* books) {
    if (!isbnindex_build(ix, books)) return 0;

    trie_free(trie);
    trie_init(trie);
    for (size_t i = 0; i < books->size; i++) {
        if (!trie_insert(trie, books->items[i].title, i)) return 0;
    }

    graph_build(g, books);
    return 1;
}


static double elapsed_ms(clock_t start, clock_t end) {
    return (double)(end - start) * 1000.0 / CLOCKS_PER_SEC;
}


int main(void) {
    BookArray books;
    bookarray_init(&books);

    if (!load_books_csv("data/sample.csv", &books)) {
        printf("CSV yuklenemedi: data/sample.csv\n");
        bookarray_free(&books);
        return 1;
    }

    IsbnIndex ix;
    isbnindex_init(&ix);

    if (!isbnindex_build(&ix, &books)) {
        printf("ISBN index olusturulamadi.\n");
        isbnindex_free(&ix);
        bookarray_free(&books);
        return 1;
    }

Trie trie;
trie_init(&trie);

for (size_t i = 0; i < books.size; i++) {
    // title -> i
    if (!trie_insert(&trie, books.items[i].title, i)) {
        printf("Trie insert hatasi.\n");
        trie_free(&trie);
        isbnindex_free(&ix);
        bookarray_free(&books);
        return 1;
    }
}

Graph graph;
graph_build(&graph, &books);

ActionStack undoS, redoS;
stack_init(&undoS);
stack_init(&redoS);


    while (1) {
        int secim = -1;
        printf("\n--- MENU ---\n");
        printf("1) ISBN ile ara\n");
        printf("2) Tum kitaplari yazdir\n");
        printf("3) Baslik prefix ara (Trie)\n");
        printf("4) Yila gore sirala (MergeSort)\n");
        printf("5) Basliga gore sirala (QuickSort)\n");
        printf("6) Kitap ekle\n");
        printf("7) ISBN ile sil\n");
        printf("8) UNDO\n");
        printf("9) REDO\n");
        printf("10) Benzer kitap oner (BFS)\n");
        printf("11) Performans testi\n");
        printf("0) Cikis\n");
        printf("Secim: ");
        if (scanf("%d", &secim) != 1) {
            // hatalı input temizle
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            continue;
        }

        if (secim == 0) break;

        if (secim == 2) {
            printf("\nToplam kitap: %zu\n", books.size);
            for (size_t i = 0; i < books.size; i++) {
                printf("[%zu] ", i);
                print_book(&books.items[i]);
            }
            continue;
        }

        if (secim == 1) {
            char isbn[ISBN_MAX];
            printf("ISBN gir: ");
            scanf("%31s", isbn);

            int pos = isbnindex_find(&ix, isbn);
            if (pos < 0) {
                printf("Bulunamadi.\n");
            } else {
                size_t bi = ix.items[pos].book_index;
                printf("Bulundu: ");
                print_book(&books.items[bi]);
            }
            continue;
        }

        if (secim == 3) {
            char prefix[128];
            printf("Prefix gir (or: har): ");
            scanf("%127s", prefix);

            size_t results[10]; // ilk 10 sonucu gösterelim
            size_t n = trie_search_prefix(&trie, prefix, results, 10);

            if (n == 0) {
                printf("Sonuc yok.\n");
            } else {
                printf("Bulunan %zu sonuc (ilk %zu):\n", n, n);
                for (size_t k = 0; k < n; k++) {
                    size_t bi = results[k];
                    printf("- ");
                    print_book(&books.items[bi]);
                }
            }
            continue;
        }

        if (secim == 4) {
            Book* c = copy_books(&books);
            if (!c) {
                printf("Kopya olusturulamadi.\n");
                continue;
            }
            mergesort_books_by_year(c, books.size);

            printf("Yila gore sirali liste:\n");
            for (size_t i = 0; i < books.size; i++) {
                printf("- ");
                print_book(&c[i]);
            }
            free(c);
            continue;
        }

        if (secim == 5) {
            Book* c = copy_books(&books);
            if (!c) {
                printf("Kopya olusturulamadi.\n");
                continue;
            }
            if (books.size > 0) {
                quicksort_books_by_title(c, 0, (int)books.size - 1);
            }

            printf("Basliga gore sirali liste:\n");
            for (size_t i = 0; i < books.size; i++) {
                printf("- ");
                print_book(&c[i]);
            }
            free(c);
            continue;
        }

        if (secim == 6) {
            Book b;
            memset(&b, 0, sizeof(b));

            printf("ISBN: ");
            scanf("%31s", b.isbn);

            if (bookarray_find_isbn(&books, b.isbn) >= 0) {
                printf("Bu ISBN zaten var.\n");
                continue;
            }

            printf("Title (bosluksuz, or: Harry_Potter_1): ");
            scanf("%127s", b.title);

            printf("Author (bosluksuz, or: JK_Rowling): ");
            scanf("%95s", b.author);

            printf("Year: ");
            scanf("%d", &b.year);

            printf("Tags (bosluksuz, or: fantasy;magic): ");
            scanf("%127s", b.tags);

            printf("Available (1/0): ");
            scanf("%d", &b.available);
            b.available = b.available ? 1 : 0;

            if (!bookarray_push(&books, &b)) {
                printf("Ekleme basarisiz (memory).\n");
                continue;
            }

            Action a;
            a.type = ACT_ADD;
            a.book = b;
            stack_push(&undoS, &a);
            stack_clear(&redoS);

            if (!rebuild_indexes(&ix, &trie, &graph, &books)) {
                printf("Index rebuild hatasi.\n");
            } else {
                printf("Eklendi.\n");
            }
            continue;
        }

        if (secim == 7) {
            char isbn[ISBN_MAX];
            printf("Silinecek ISBN: ");
            scanf("%31s", isbn);

            int pos = bookarray_find_isbn(&books, isbn);
            if (pos < 0) {
                printf("Bulunamadi.\n");
                continue;
            }

            Book deleted = books.items[pos];

            if (!bookarray_remove_at(&books, (size_t)pos)) {
                printf("Silme basarisiz.\n");
                continue;
            }

            Action a;
            a.type = ACT_DELETE;
            a.book = deleted;
            stack_push(&undoS, &a);
            stack_clear(&redoS);

            if (!rebuild_indexes(&ix, &trie, &graph, &books)) {
                printf("Index rebuild hatasi.\n");
            } else {
                printf("Silindi.\n");
            }
            continue;
        }

        if (secim == 8) {
            Action a;
            if (!stack_pop(&undoS, &a)) {
                printf("Undo yok.\n");
                continue;
            }

            if (a.type == ACT_ADD) {
                int pos = bookarray_find_isbn(&books, a.book.isbn);
                if (pos >= 0) bookarray_remove_at(&books, (size_t)pos);
                printf("UNDO: ekleme geri alindi.\n");
            } else if (a.type == ACT_DELETE) {
                bookarray_push(&books, &a.book);
                printf("UNDO: silme geri alindi.\n");
            }

            stack_push(&redoS, &a);
            rebuild_indexes(&ix, &trie, &graph, &books);

            continue;
        }

        if (secim == 9) {
            Action a;
            if (!stack_pop(&redoS, &a)) {
                printf("Redo yok.\n");
                continue;
            }

            if (a.type == ACT_ADD) {
                if (bookarray_find_isbn(&books, a.book.isbn) < 0) {
                    bookarray_push(&books, &a.book);
                }
                printf("REDO: ekleme tekrarlandi.\n");
            } else if (a.type == ACT_DELETE) {
                int pos = bookarray_find_isbn(&books, a.book.isbn);
                if (pos >= 0) bookarray_remove_at(&books, (size_t)pos);
                printf("REDO: silme tekrarlandi.\n");
            }

            stack_push(&undoS, &a);
            rebuild_indexes(&ix, &trie, &graph, &books);

            continue;
        }

        if (secim == 10) {
            char isbn[ISBN_MAX];
            printf("Referans ISBN: ");
            scanf("%31s", isbn);

            int pos = bookarray_find_isbn(&books, isbn);
            if (pos < 0) {
                printf("Kitap bulunamadi.\n");
                continue;
            }

            size_t results[10];
            size_t n = graph_bfs_recommend(&graph, (size_t)pos, 2, results, 10);

            if (n == 0) {
                printf("Oneri yok.\n");
            } else {
                printf("Oneriler:\n");
                for (size_t i = 0; i < n; i++) {
                    printf("- ");
                    print_book(&books.items[results[i]]);
                }
            }
            continue;
        }

if (secim == 11) {
    printf("\n--- PERFORMANS TESTI ---\n");

    clock_t t1, t2;

    /* ISBN index rebuild */
    t1 = clock();
    isbnindex_build(&ix, &books);
    t2 = clock();
    printf("ISBN index build: %.3f ms\n", elapsed_ms(t1, t2));

    /* MergeSort */
    Book* c1 = copy_books(&books);
    t1 = clock();
    mergesort_books_by_year(c1, books.size);
    t2 = clock();
    printf("MergeSort (year): %.3f ms\n", elapsed_ms(t1, t2));
    free(c1);

    /* QuickSort */
    Book* c2 = copy_books(&books);
    t1 = clock();
    if (books.size > 0)
        quicksort_books_by_title(c2, 0, (int)books.size - 1);
    t2 = clock();
    printf("QuickSort (title): %.3f ms\n", elapsed_ms(t1, t2));
    free(c2);

    /* Binary Search (1000 kez) */
    if (books.size > 0) {
        t1 = clock();
        for (int i = 0; i < 1000; i++) {
            isbnindex_find(&ix, books.items[0].isbn);
        }
        t2 = clock();
        printf("Binary Search (1000x): %.3f ms\n", elapsed_ms(t1, t2));
    }

    /* BFS */
    if (books.size > 0) {
        size_t out[10];
        t1 = clock();
        graph_bfs_recommend(&graph, 0, 2, out, 10);
        t2 = clock();
        printf("BFS recommend: %.3f ms\n", elapsed_ms(t1, t2));
    }

    continue;
}


        printf("Gecersiz secim.\n");
    }

    graph_free(&graph);


    stack_free(&undoS);
    stack_free(&redoS);

    trie_free(&trie);
    isbnindex_free(&ix);
    bookarray_free(&books);
    return 0;
}
