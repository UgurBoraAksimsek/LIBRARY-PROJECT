#include "graph.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int adj_push(AdjList* a, size_t v) {
    if (a->size == a->cap) {
        size_t newcap = (a->cap == 0) ? 8 : a->cap * 2;
        size_t* p = (size_t*)realloc(a->items, newcap * sizeof(size_t));
        if (!p) return 0;
        a->items = p;
        a->cap = newcap;
    }
    a->items[a->size++] = v;
    return 1;
}

void graph_init(Graph* g, size_t n) {
    g->n = n;
    g->adj = (AdjList*)calloc(n, sizeof(AdjList));
}

void graph_free(Graph* g) {
    if (!g || !g->adj) return;
    for (size_t i = 0; i < g->n; i++) {
        free(g->adj[i].items);
    }
    free(g->adj);
    g->adj = NULL;
    g->n = 0;
}

// basit ortak tag kontrolü
static int share_tag(const char* a, const char* b) {
    // tagler "fantasy;magic" formatında
    char ta[128], tb[128];
    strncpy(ta, a, sizeof(ta)-1);
    strncpy(tb, b, sizeof(tb)-1);
    ta[sizeof(ta)-1] = '\0';
    tb[sizeof(tb)-1] = '\0';

    char* savea = NULL;
    for (char* pa = strtok_r(ta, ";", &savea); pa; pa = strtok_r(NULL, ";", &savea)) {
        char* saveb = NULL;
        for (char* pb = strtok_r(tb, ";", &saveb); pb; pb = strtok_r(NULL, ";", &saveb)) {
            if (strcmp(pa, pb) == 0) return 1;
        }
    }
    return 0;
}

void graph_build(Graph* g, const BookArray* books) {
    graph_free(g);
    graph_init(g, books->size);

    for (size_t i = 0; i < books->size; i++) {
        for (size_t j = i + 1; j < books->size; j++) {

            int same_author = strcmp(books->items[i].author,
                                     books->items[j].author) == 0;

            int common_tag = share_tag(books->items[i].tags,
                                       books->items[j].tags);

            if (same_author || common_tag) {
                adj_push(&g->adj[i], j);
                adj_push(&g->adj[j], i);
            }
        }
    }
}

size_t graph_bfs_recommend(
    const Graph* g,
    size_t start,
    int max_depth,
    size_t* out,
    size_t out_cap
) {
    if (!g || start >= g->n) return 0;

    int* visited = (int*)calloc(g->n, sizeof(int));
    int* depth   = (int*)calloc(g->n, sizeof(int));
    size_t* q    = (size_t*)malloc(g->n * sizeof(size_t));

    size_t qh = 0, qt = 0;
    q[qt++] = start;
    visited[start] = 1;
    depth[start] = 0;

    size_t out_sz = 0;

    while (qh < qt) {
        size_t u = q[qh++];

        if (depth[u] > 0 && depth[u] <= max_depth) {
            if (out_sz < out_cap) out[out_sz++] = u;
        }

        if (depth[u] == max_depth) continue;

        for (size_t i = 0; i < g->adj[u].size; i++) {
            size_t v = g->adj[u].items[i];
            if (!visited[v]) {
                visited[v] = 1;
                depth[v] = depth[u] + 1;
                q[qt++] = v;
            }
        }
    }

    free(visited);
    free(depth);
    free(q);
    return out_sz;
}
