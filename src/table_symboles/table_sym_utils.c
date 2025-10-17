#include <stdint.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>


#include "table_sym_utils.h"
#include "table_symbole.h"


#define K 613
#define N 1008


static int main_flag;


void create_name_param(char name_param[20], int iParam){
    assert (iParam < MAX_PARAM);

    char suffix[3] = {0}; 
    for (int c = 0; iParam >= 1; iParam /= 26, c++){
        suffix[c] = (iParam % 26) + 'a' - 1;
    }


    // printf("%s\n", suffix);
    name_param[0] = 0;
    strcat(name_param, "param");
    strcat(name_param + 5, suffix);
    // printf("%s\n", name_param);

}

/* fonction du cours */
int hashId(const char *const id){
    assert(id);
    
    uint64_t hash = 0;
    for (int i = 0; id[i] ; i++ ){
        hash = K * hash + id[i]; 
    }
    return hash % (2<<30) % MAX_SEAUX;
}

Type_t strToType(const char *const name){
    if (!name)
        return TYPE_VOID;
    if (!strcmp(name, "int"))
        return TYPE_INT;
    if (!strcmp(name, "char"))
        return TYPE_CHAR;
    exit(0); // on ne doit pas arriver ici
}

int have_main(){
    return main_flag;
}

void set_main_flag(){
    main_flag = 1;
}