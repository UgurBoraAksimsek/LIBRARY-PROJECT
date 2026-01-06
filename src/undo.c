#include "undo.h"
#include <stdlib.h>

void stack_init(ActionStack* s) {
    s->items = NULL;
    s->size = 0;
    s->cap = 0;
}

void stack_free(ActionStack* s) {
    free(s->items);
    s->items = NULL;
    s->size = 0;
    s->cap = 0;
}

void stack_clear(ActionStack* s) {
    s->size = 0;
}

int stack_push(ActionStack* s, const Action* a) {
    if (s->size == s->cap) {
        size_t newcap = (s->cap == 0) ? 16 : s->cap * 2;
        Action* p = (Action*)realloc(s->items, newcap * sizeof(Action));
        if (!p) return 0;
        s->items = p;
        s->cap = newcap;
    }
    s->items[s->size++] = *a;
    return 1;
}

int stack_pop(ActionStack* s, Action* out) {
    if (!s || s->size == 0) return 0;
    *out = s->items[--s->size];
    return 1;
}
