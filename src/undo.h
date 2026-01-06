#ifndef UNDO_H
#define UNDO_H

#include "book.h"
#include <stddef.h>

typedef enum {
    ACT_ADD,    // kitap eklendi
    ACT_DELETE  // kitap silindi
} ActionType;

typedef struct {
    ActionType type;
    Book book;          // eklenen/silinen kitabın kopyası
} Action;

typedef struct {
    Action* items;
    size_t size;
    size_t cap;
} ActionStack;

void stack_init(ActionStack* s);
void stack_free(ActionStack* s);
int  stack_push(ActionStack* s, const Action* a);
int  stack_pop(ActionStack* s, Action* out);
void stack_clear(ActionStack* s);

#endif
