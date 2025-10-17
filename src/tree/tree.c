/* tree.c */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdarg.h>
#include <string.h>


#include "tree.h"
#include "label.h"
#include "alloc_nodes.h"

extern int lineno; 
extern int charno; 
extern int lexemeno; 

static const char *StringFromLabel[] = {
    FOREACH_LABEL(GENERATE_STRING)
  /* list all other node labels, if any */
  /* The list must coincide with the label_t enum in tree.h */
  /* To avoid listing them twice, see https://stackoverflow.com/a/10966395 */
};



static int cmpNode(Node n1, Node n2){

  if (n1.val == n2.val && n1.label == n2.label){
    if (n1.val==LABEL )
      return 1;
    if (n1.val==STRING && !strcmp(n1.string, n2.string))
      return 1;
    if (n1.val==BYTE && n1.byte == n2.byte)
      return 1;
    if (n1.val==NUMBER && n1.number == n2.number)
      return 1;
  }
  return 0;
}

int nodeCpy(Node *dest, Node src){
  assert (dest);

  if (src.val == STRING){
    alloc_str(&dest->string, strlen(src.string));
    // dest->string = malloc(sizeof(char) * strlen(src.string) + 1);
    if (!dest->string){
      fprintf(stderr, "out of mem\n");
      return 0;
    }
    strcpy(dest->string, src.string);
  }
  dest->val = src.val; dest->byte = src.byte; dest->number = src.number;
  return 1;
}

Node* addChildIfAbs(Node* parent, Node node){
  assert(parent);

  for (Node* twin = parent->firstChild; twin ; twin = twin->nextSibling)
    if (cmpNode(*twin, node))
      return twin;
  
  Node *new = makeNodeLabel(node.label);
  if (!new || !nodeCpy(new, node))
    return NULL;
  
  addChild(parent, new);
  return new;
}


static Node *makeNode(label_t label) {
  Node *node = getNewNode();// malloc(sizeof(Node)); // 
  if (!node) {
    return NULL;
  }
  node->val = LABEL;
  node->label = label ;
  node->string = NULL;
  node->number = node->byte = 0;
  node-> firstChild = node->nextSibling = NULL;
  node->lineno=lineno;
  node->charno = charno;
  node->lexemeno = lexemeno;
  return node;
}

Node *makeNodeString(label_t label, char* string){
  Node* n = makeNode(label);
  if (!n)
    return NULL;
  n->val = STRING;
  alloc_str(&n->string, strlen(string));
    // n->string = malloc(sizeof(char) * strlen(string) + 1);
  if (!n->string){
    fprintf(stderr, "out of mem\n");
    return NULL;
  }
  strcpy(n->string, string);
  return n;
}
Node *makeNodeByte(label_t label, char byte){
  Node* n = makeNode(label);
  if (!n)
    return NULL;
  n->val = BYTE;
  n->byte = byte;
  return n;
}
Node *makeNodeNumber(label_t label, int number){
  Node* n = makeNode(label);
  if (!n)
    return NULL;
  n->val = NUMBER;
  n->number = number;
  return n;
}
Node *makeNodeLabel(label_t label){
  Node* n = makeNode(label);
  return n;
}

Node *makeTree(Node* tree[], size_t nb_noeud){
  assert(tree);
  if (!nb_noeud) return NULL;
  for (Node** child = tree+1; nb_noeud > 1 ; child++, nb_noeud--){
    addChild(*tree, *child);
  }
  return *tree;
}

int fillArrayNode(Node* tree[], char* values, size_t nb_args,...){
  va_list ap;
  label_t label;
  va_start(ap, nb_args); 
  for (;*values; values++, tree++){
    switch (*values){
      case LABEL:              
          *tree = makeNodeLabel(va_arg (ap, label_t)); break;
      case STRING:  
          label = va_arg (ap, label_t);
          *tree = makeNodeString(label, va_arg (ap, char *)); break;
      case NUMBER:      
          label = va_arg (ap, label_t);
          *tree = makeNodeNumber(label, va_arg (ap, int)); break;
      case BYTE:
          label = va_arg (ap, label_t);
          *tree = makeNodeByte(label, (char)va_arg(ap, int)); break;
      case NODE:
          *tree = va_arg(ap, Node*); break;
      default:
        exit(1);
      }
    if (!(*tree))
      return 0;
    }
  va_end(ap);
  return 1;
}


void addSibling(Node *node, Node *sibling) {
  assert(node);
  // assert(sibling);

  Node *curr = node;
  while (curr->nextSibling != NULL) {
    curr = curr->nextSibling;
  }
  curr->nextSibling = sibling;
}

void addChild(Node *parent, Node *child) {

  if (parent->firstChild == NULL) {
    parent->firstChild = child;
  }
  else {
    addSibling(parent->firstChild, child);
  }
}

void deleteTree(Node *node) {

  if (node->firstChild) {
    deleteTree(node->firstChild);
  }
  if (node->nextSibling) {
    deleteTree(node->nextSibling);
  }
  if (node->val == STRING){
    free(node->string);
  }
  free(node);
}

void print_label(label_t label){
  fprintf(stdout, "%s\n", StringFromLabel[label]);
}

static void printValue(FILE* out, Node* node){
  if (node->val != LABEL){
    fprintf(out, "%s : ", StringFromLabel[node->label]);
  }
  switch(node->val){
    case NUMBER : fprintf(out, "%d", node->number); break;
    case STRING : fprintf(out, "%s", node->string); break;
    case BYTE :   fprintf(out, "%c", node->byte); break;
    case LABEL :  fprintf(out, "%s", StringFromLabel[node->label]); break;
    case NODE: ; // on ne devrait jamais arriver dans ce cas.
  } 
}

void printNode(FILE* out, Node* node){
  printValue(out, node);
  fprintf(out, "\n");
}

void printTree(FILE* out, Node *node) {
  static bool rightmost[128]; // tells if node is rightmost sibling
  static int depth = 0;       // depth of current node
  for (int i = 1; i < depth; i++) { // 2502 = vertical line
    fprintf(out, rightmost[i] ? "    " : "\u2502   ");
  }
  if (depth > 0) { // 2514 = L form; 2500 = horizontal line; 251c = vertical line and right horiz 
    fprintf(out, rightmost[depth] ? "\u2514\u2500\u2500 " : "\u251c\u2500\u2500 ");
  }
  printNode(out, node);
  depth++;
  for (Node *child = node->firstChild; child != NULL; child = child->nextSibling) {
    rightmost[depth] = (child->nextSibling) ? false : true;
    printTree(out, child);
  }
  depth--;
}


