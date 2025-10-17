#ifndef TAB_SYM_UTILS_H
#define TAB_SYM_UTILS_H




typedef enum {
    GLOBAL,
    LOCAL
  } Scope_t;
  

typedef enum {
    NONE      =-1,
    TYPE_VOID = 0,
    TYPE_CHAR = 1,
    TYPE_INT  = 4
} Type_t;

typedef enum {
  AUTOMATIQUE,
  STATIQUE
} Alloc_type;
  
typedef int itab_t;



/* fonction du cours */
int hashId(const char *const id);
Type_t strToType(const char *const name);

int have_main();
void set_main_flag();


#endif