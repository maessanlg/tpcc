# Makefile TP Flex

# $@ : the current target
# $^ : the current prerequisites
# $< : the first current prerequisite

CC=gcc

INC = src/
BIN = bin/
OBJ = obj/
SRC = src/

# sous-dossier de source 
TREE=tree/
AS=as/
SEM=semantique/
SYM=table_symboles/
ASM=asm/


CFLAGS=-Wall -std=c17 -pedantic -g  # -g -fsanitize=address,undifined  -Wfatal-errors
LDFLAGS=-Wall
AS_Files=tpcas
EXEC=tpcc

objects=$(addprefix $(OBJ), 				  \
			$(AS_Files).tab.o lex.yy.o tree.o \
			main.o	table_symbole.o table_sym_utils.o symbole.o \
			erreur.o semantique.o alloc_nodes.o 				\
			asm_expr.o to_asm_utils.o to_asm.o 					\
			eval_utils.o asm_appelFun.o  asm_builtin.o )   

# all: $(AS) clean

$(BIN)$(EXEC): $(objects)
	$(CC) -o $@ $^ $(LDFLAGS)






# ANALYSE SYNTAXIQUE 
$(OBJ)lex.yy.c: $(SRC)$(AS)$(AS_Files).lex $(OBJ)$(AS_Files).tab.h
	  flex -o $@ $< 

$(OBJ)$(AS_Files).tab.c $(OBJ)$(AS_Files).tab.h : $(SRC)$(AS)$(AS_Files).y
	bison -d $< -o $@ 

truc:
	ls $(SRC)$(TREE)

# fichiers dans src/tree   (ne dépendent que d'eux-mêmes)
# PB : NE FONCTIONNE PAS : 
# make: ***  Aucune règle pour fabriquer la cible « obj/alloc_nodes.o », nécessaire pour « bin/tpcc ». Arrêt.
# idem pour obj/tree.o
$(OBJ)%.o: $(SRC)$(TREE)%.c
	$(CC) -o $@ -c 	-I$(INC)$(TREE) $< $(CFLAGS)   

# #############################################
# $(OBJ)tree.o: src/tree/tree.c
# 	$(CC) -o $@ -c -I$(INC)$(TREE) $< $(CFLAGS)    

# $(OBJ)alloc_nodes.o: src/tree/alloc_nodes.c
# 	$(CC) -o $@ -c -I$(INC)$(TREE) $< $(CFLAGS)
# #############################################


# pb selon gpt
# Ces règles entrent en conflit entre elles. make ne sait pas laquelle choisir quand il voit obj/alloc_nodes.o, d'où l'erreur
# solution gpt 
# vpath %.c $(SRC)$(TREE) $(SRC)$(SEM) $(SRC)$(SYM) $(SRC)$(ASM) $(SRC)
# $(OBJ)%.o: %.c
# 	$(CC) -o $@ -c -I$(INC) -I$(INC)$(TREE) -I$(INC)$(SEM) -I$(INC)$(SYM) -I$(INC)$(ASM) $< $(CFLAGS)
# fonctionne mais je ne comprends pas pq je n'ai cette errer que sur les fichiers contenus dans src/tree/



# fichiers dans src/semantique (dépendent d'eux-mêmes, de tree et des tables des symboles)
$(OBJ)%.o: $(SRC)$(SEM)%.c
	$(CC) -o $@ -c -I$(INC) -I$(INC)$(TREE) -I$(INC)$(SEM) -I$(INC)$(SYM) -I$(OBJ) $< $(CFLAGS) 


# fichiers dans src/table_symboles (dépendent d'eux-mêmes, de tree, de semantique, et de src/exit_satus)
$(OBJ)%.o: $(SRC)$(SYM)%.c
	$(CC) -o $@ -c -I$(INC) -I$(INC)$(TREE) -I$(INC)$(SEM) -I$(INC)$(SYM) $< $(CFLAGS)


# fichiers dans src/asm (dépendent d'eux-mêmes, de tree et des tables des symboles)
$(OBJ)%.o: $(SRC)$(ASM)%.c
	$(CC) -o $@ -c -I$(INC) -I$(INC)$(ASM) -I$(INC)$(TREE) -I$(INC)$(SYM) $< $(CFLAGS) 


# le main dépend de la sémantique, tree, les tables de symboles, asm, objet/tpcas.h et src qui contient exit_status
$(OBJ)main.o: $(SRC)main.c
	$(CC) -o $@ -c -I$(INC) -I$(OBJ) -I$(INC)$(ASM) -I$(INC)$(TREE) -I$(INC)$(SYM) -I$(INC)$(SEM) $< $(CFLAGS)



$(OBJ)%.o: $(OBJ)%.c
	$(CC) -o $@ -c -I$(INC) -I$(INC)$(TREE) $< $(CFLAGS)


test: $(BIN)$(EXEC)
	./testeur.sh



clean:
	rm -f $(OBJ)* 

cleanall:clean
	rm -f $(BIN)* 


ARCHIVE_bac=projet_bac
ARCHIVE= ProjetASL3_BOUHAFA_KRIFA

zip_bac:cleanall
	rm -f ../$(ARCHIVE_bac).zip
	zip -r ../$(ARCHIVE_bac) src/ makefile 

tar:cleanall
	mkdir -p $(ARCHIVE)
	cp testeur.sh -R makefile test src bin obj rep 
	# tar -czf $(ARCHIVE).tar.gz $(ARCHIVE)
	# rm -rf $(ARCHIVE)

