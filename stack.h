#ifndef STACK_H
#define STACK_H

#include <stdbool.h>

#define MAX_STACK 64

typedef struct {
    int r; // row (0 = bottom, 5 = top, matching your mockup coordinates)
    int c; // col (0 = left, 5 = right)
} Point;

typedef struct {
    Point items[MAX_STACK];
    int top;
} Stack;

void initStack(Stack *s);
bool isEmpty(Stack *s);
bool isFull(Stack *s);
bool push(Stack *s, Point p);
bool pop(Stack *s, Point *popped);
Point peek(Stack *s);

#endif