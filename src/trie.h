#ifndef TRIE_H
#define TRIE_H

#include <stddef.h>

typedef struct TrieNode TrieNode;

typedef struct {
    TrieNode* root;
} Trie;

void trie_init(Trie* t);
void trie_free(Trie* t);

// title -> kitap index ekler (books.items içindeki index)
// return 1 ok, 0 hata (malloc vs.)
int  trie_insert(Trie* t, const char* title, size_t book_index);

// prefix ile arama: bulunan kitap indexlerini out dizisine yazar.
// out_cap kadar yazar, kaç tane yazdığını döner.
size_t trie_search_prefix(const Trie* t, const char* prefix, size_t* out, size_t out_cap);

#endif
