#include "stack.h"

void initStack(Stack *s) {
    s->top = -1;
}

bool isEmpty(Stack *s) {
    return s->top == -1;
}

bool isFull(Stack *s) {
    return s->top >= MAX_STACK - 1;
}

bool push(Stack *s, Point p) {
    if (isFull(s)) return false;
    s->items[++(s->top)] = p;
    return true;
}

bool pop(Stack *s, Point *popped) {
    if (isEmpty(s)) return false;
    if (popped != NULL) {
        *popped = s->items[s->top];
    }
    s->top--;
    return true;
}

Point peek(Stack *s) {
    if (isEmpty(s)) {
        Point invalid = {-1, -1};
        return invalid;
    }
    return s->items[s->top];
}