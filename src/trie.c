#include "trie.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ALPHABET 128  // basit ASCII

struct TrieNode {
    struct TrieNode* child[ALPHABET];
    int is_end;
    size_t book_index;
};

static TrieNode* node_new(void) {
    TrieNode* n = (TrieNode*)calloc(1, sizeof(TrieNode));
    return n;
}

static void node_free(TrieNode* n) {
    if (!n) return;
    for (int i = 0; i < ALPHABET; i++) {
        if (n->child[i]) node_free(n->child[i]);
    }
    free(n);
}

void trie_init(Trie* t) {
    t->root = node_new();
}

void trie_free(Trie* t) {
    node_free(t->root);
    t->root = NULL;
}

// karakteri normalize et: lowercase (ASCII)
static unsigned char norm(unsigned char c) {
    if (c < 128) return (unsigned char)tolower(c);
    return c; // ASCII dışını olduğu gibi bırakıyoruz
}

int trie_insert(Trie* t, const char* title, size_t book_index) {
    if (!t || !t->root || !title) return 0;

    TrieNode* cur = t->root;
    for (size_t i = 0; title[i] != '\0'; i++) {
        unsigned char c = norm((unsigned char)title[i]);
        if (c >= ALPHABET) continue; // güvenlik
        if (!cur->child[c]) {
            cur->child[c] = node_new();
            if (!cur->child[c]) return 0;
        }
        cur = cur->child[c];
    }
    cur->is_end = 1;
    cur->book_index = book_index;
    return 1;
}

static void collect_dfs(const TrieNode* n, size_t* out, size_t out_cap, size_t* out_size) {
    if (!n || *out_size >= out_cap) return;

    if (n->is_end) {
        out[(*out_size)++] = n->book_index;
        if (*out_size >= out_cap) return;
    }

    for (int i = 0; i < ALPHABET; i++) {
        if (n->child[i]) collect_dfs(n->child[i], out, out_cap, out_size);
        if (*out_size >= out_cap) return;
    }
}

size_t trie_search_prefix(const Trie* t, const char* prefix, size_t* out, size_t out_cap) {
    if (!t || !t->root || !prefix || !out || out_cap == 0) return 0;

    const TrieNode* cur = t->root;
    for (size_t i = 0; prefix[i] != '\0'; i++) {
        unsigned char c = norm((unsigned char)prefix[i]);
        if (c >= ALPHABET) return 0;
        if (!cur->child[c]) return 0;
        cur = cur->child[c];
    }

    size_t out_size = 0;
    collect_dfs(cur, out, out_cap, &out_size);
    return out_size;
}
