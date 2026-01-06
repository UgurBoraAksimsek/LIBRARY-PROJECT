#ifndef GRAPH_H
#define GRAPH_H

#include "book.h"
#include <stddef.h>

typedef struct {
    size_t* items;
    size_t size;
    size_t cap;
} AdjList;

typedef struct {
    AdjList* adj;   // her kitap için komşular
    size_t n;       // kitap sayısı
} Graph;

void graph_init(Graph* g, size_t n);
void graph_free(Graph* g);

// kitaplara göre grafı kurar
void graph_build(Graph* g, const BookArray* books);

// BFS ile öneri: start_index'ten başlayıp max_depth kadar yayılır
// bulunan kitap indexlerini out dizisine yazar
size_t graph_bfs_recommend(
    const Graph* g,
    size_t start_index,
    int max_depth,
    size_t* out,
    size_t out_cap
);

#endif
