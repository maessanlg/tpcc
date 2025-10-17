#include <stdlib.h>
#include <assert.h>

#include "alloc_nodes.h"
#include "tree.h"

#define MAX_SIZE_ALLOC_NODE 100
/*
Cette manière d'allouer ne permet pas de liberer la mémore au cours du programme, on ne peut libérer qu'en fin, quand on a plus besoins des noeuds. 
Ce n'est pas un pb étant donné qu'il n'y a qu'une imfime partie des noeuds qui sont jetés en cours de construction 
(les noeuds instrVide sont tout le temps crées, s'ils sont dans une suite d'instruction, ils ne sont pas utilisés. Ils ne sont utilisés que s'ils sont directement l'enfant d'un if/else/while)
*/
static struct node_memory {    
  Node* tab;
  int imax;
  int max;
  struct node_memory* next; 
} *my_mem;


static int alloc_mem_(struct node_memory** mem){
  // printf("on alloue de la mémoire \n");
  *mem = malloc(sizeof(struct node_memory));
  if (!*mem)          {return 0;}
  (*mem)->tab = malloc(sizeof(Node) * MAX_SIZE_ALLOC_NODE);
  if (!(*mem)->tab)     {return 0;}
  (*mem)->max = MAX_SIZE_ALLOC_NODE;
  (*mem)->imax = 0;
  (*mem)->next = NULL;
  return 1;
}

Node* getNewNode(void){
  
  if (!my_mem){
      if (!alloc_mem_(&my_mem))
        return NULL;
  }
  if (my_mem->imax + 1 == my_mem->max){ // MAX_SIZE_ALLOC_NODE
      struct node_memory* tmp;
      alloc_mem_(&tmp);
      tmp->next = my_mem;
      my_mem = tmp;
  }
  my_mem->imax ++;
  return my_mem->tab+(my_mem->imax-1);
  return malloc (sizeof(Node));
}


void alloc_str(char** str, size_t length){
  *str = malloc (length * sizeof(char) + 1);
}   



static void free_strings(struct node_memory *mem){
    assert(mem);
    for (int i = 0; i < mem->imax; i++){
        if (!mem->tab[i].string)
          continue;
        free(mem->tab[i].string);
        mem->tab[i].string = NULL;
    }
}

void freeNodes(void){
  while (my_mem){
      void *tmp = my_mem->next;
      free_strings(my_mem);
      free(my_mem->tab);
      my_mem->tab = NULL;
      free(my_mem);
      my_mem = tmp;
  }
  my_mem = NULL;
}
