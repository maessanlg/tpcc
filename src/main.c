#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <getopt.h>
#include <assert.h>

#include "tree.h"
#include "semantique.h"
#include "erreur.h"
#include "table_symbole.h"
#include "tpcas.tab.h"
#include "exit_status.h"
#include "to_asm.h"


#define CLOSEFILES  if (in_file)               fclose(yyin); \
                    if (output_tree != stdout) fclose(output_tree);

int yylex_destroy(void);
extern FILE *yyin;


static int is_tpc(char *file){
    assert (file);
    size_t lengh = strlen(file) - strlen(".tpc");
    return (lengh > 0 && !strcmp(file+lengh, ".tpc"));
}


static void help(char* exe) {
  printf("tpcas est un outil destiné à vérifier la formation correcte d'un programme TCP.\n"   
         "Il retourne 0 si aucune erreur syntaxique n'est trouvée, et 1 dans le cas contraire.\n"
         "En cas d'erreur, la ligne, le lexème et la colonne où l'erreur s'est produite seront affichés.\n\n"    
         "%s [OPTIONS]\n\n", exe);
  printf("\t-i fileinput --in=fileinput\n\t\tanalyse le fichier fileinput, par défaut l'analyse est faite sur stdin\n\n"
         "\t-t --tree\n\t\ten cas de succès de l'analyse, affiche sur stdout l'arbre abstrait correspondant au code analysé\n\n"
         "\t-tfileout --tree=fileout\n\t\tcomme -t et --tree, mais la sortie n'est pas stdout mais fileout\n\n"
         "\t-s, --symtabs\n\t\taffiche toutes les tables des symboles sur la sortie standard\n\n"
         "\t-h --help\n\t\taffiche cette aide\n\n");
  printf("Exemple d'utilisation :\n\n");
  printf("%s -t -i fichier.tpc\n", exe);                                            
  printf("%s --tree=arbre.txt -i fichier.tpc -h\n", exe);                                           
  printf("%s --help\n", exe);                                           
  printf("%s -t\n", exe);                                           
  printf("%s --in=fichier.tpc \n", exe);                                            
}


int main(int argc, char* argv[]){

    Node* racine = NULL;
    int res = 0;
    int opt;
    opterr = 0; 
    int flag_tree = 0;
    int in_file = 0;
    int option_index = 0;
    int affiche_symtabs=0;
    FILE* output_tree = stdout;

    static struct option long_options[] =
        {
          {"help", no_argument, NULL, 'h'},
          {"tree", optional_argument, NULL, 't'},
          {"symtabs", no_argument, NULL, 's'},
          {"in", required_argument, NULL, 'i'},
        };

    while ((opt = getopt_long(argc, argv, "hst::i:", long_options, &option_index)) != -1) { 
        switch (opt) {

        case 'h':
            help(argv[0]);
            CLOSEFILES;
            return EXIT_GOOD;
        
        case 's':
            affiche_symtabs = 1;
            break;

        case 't':
            flag_tree = 1;
            if (optarg){
                output_tree = fopen(optarg, "w");
                if (!output_tree) {
                    CLOSEFILES;
                    return EXIT_CMD_LINE_ERR;
                }
            }
            break;

        case 'i':
            if (!is_tpc(optarg)){
                fprintf(stderr, "'%s' n'est pas au format tpc \n", optarg); 
                CLOSEFILES;
                return EXIT_CMD_LINE_ERR;
            }
            yyin = fopen(optarg, "r");
            if ( !yyin ){
                fprintf(stderr, "Fichier '%s' inexistant\n", optarg);
                CLOSEFILES;
                return EXIT_CMD_LINE_ERR;
            }
            in_file = 1;
            break;

        case '?':
            fprintf(stdout, "unknown option %s\n", (optind<argc)?argv[optind]: argv[optind-1]);
            CLOSEFILES;
            return EXIT_CMD_LINE_ERR;
        }
    }

    if (optind < argc) {
        printf("Arguments ne constituant pas des options : ");
        while (optind < argc)
        printf("%s ", argv[optind++]);
        printf("\n");
        CLOSEFILES;
        return EXIT_CMD_LINE_ERR;
    }
    
    res = yyparse(&racine);

    if (res == EXIT_GOOD){

        if (flag_tree){
            printTree(output_tree, racine);
        }
        
        res = construitTables(racine);
        if (res == EXIT_GOOD){

            if (affiche_symtabs){
                affiche_tabs();
            }

            if (STATUS_ERR == verifie_semantique(racine)){ // jsp 
                res = EXIT_SEM_ERR;
            }
            else {
               compile(racine);
            }
        }
    }

    freeNodes();
    freeTables();
    CLOSEFILES;
    yylex_destroy();
    return res ;
}
