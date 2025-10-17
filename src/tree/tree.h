/* tree.h */
#ifndef TREE_H
#define TREE_H

#include <stdio.h>

#include "label.h"

typedef enum{
    NUMBER = 1,
    STRING,
    BYTE,
    LABEL,
    NODE
} value;

typedef struct Node {

/* ces 3 champs pourraient correspondre à une union */
  struct Node *firstChild, *nextSibling;
  char* string;
  size_t charno, lexemeno;
  int number;
  label_t label;
  value val;
  int lineno;
  char byte;
  
} Node;


/**
 * @brief ajoute les noeuds compris entre tree[1] et tree[nb_noeud-1] à la racine tree[0]
 * 
 * @param tree tableau qui sera transformé en arbre
 * @param nb_noeud 
 * @return Node* renvoie tree[0]
 */
Node *makeTree(Node* tree[], size_t nb_noeud) ;

/**
 * @brief remplie le tableau de noeuds tree avec strlen(values) noeuds crées. 
 *   le noeud est de la forme : tree[n] = { .val = values[n], label_t, autre } 
 *       si values[n] == LABEL, un argument : le label
 *       sinon si values[n] == NOEUD, un argument : le noeud
 *       sinon 2 arguments, le label, puis l'autre info de type values[n]
 * @param tree 
 * @param values 
 * @param nb_args 
 * @param ...  
 * @return int 
 */
int fillArrayNode(Node* tree[], char* values, size_t nb_args,  ...);

/**
 * @brief ajoute un nouvel enfant à parent, qui contient les mêmes informations que node, si node n'était pas  
 * 
 * @param parent 
 * @param node 
 * @return Node* noeud enfant de parent qui contient les mêmes informations que celle de node
 */
Node* addChildIfAbs(Node* parent, Node node);

// debug
void print_label(label_t label);

void freeNodes(void);

Node *makeNodeString(label_t, char*);
Node *makeNodeByte(label_t, char);
Node *makeNodeNumber(label_t, int);
Node *makeNodeLabel(label_t);

void addSibling(Node *node, Node *sibling);
void addChild(Node *parent, Node *child);
void deleteTree(Node*node);
void printTree(FILE*, Node *node);
void printNode(FILE* out, Node* node);

#define FIRSTCHILD(node) node->firstChild
#define SECONDCHILD(node) node->firstChild->nextSibling
#define THIRDCHILD(node) node->firstChild->nextSibling->nextSibling

#endif
