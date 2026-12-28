#ifndef NODES_H
#define NODES_H
typedef __UINT32_TYPE__ U32;
typedef struct Node {
    struct Node *next;
    U32 value;
} Node;
typedef struct {
    U32 next;
    U32 value;
} Indexed;
#endif
