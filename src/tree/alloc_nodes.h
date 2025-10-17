#ifndef ALLOC_NODE_H
#define ALLOC_NODE_H

#include <stdlib.h>

#include "alloc_nodes.h"
#include "tree.h"

void alloc_str(char** str, size_t length);

Node* getNewNode(void);

void freeNodes(void);

#endif