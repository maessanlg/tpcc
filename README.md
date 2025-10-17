# Compilateur TPC vers NASM

### Projet de Compilation - L3 Informatique, Université Gustave Eiffel (2024-2025)

Ce projet consiste en la réalisation d'un compilateur pour le langage **TPC**, un sous-ensemble du langage C.

## Fonctionnalités principales

* **Analyse complète** : Détection des erreurs lexicales, syntaxiques et sémantiques.
* **Génération de code** : Production d'un code assembleur NASM fonctionnel.
* **Gestion des erreurs** : Affichage de messages d'erreurs et d'avertissements clairs avec le numéro de ligne.
* **Fonctionnalités du langage TPC** :
    * Types `int` et `char`.
    * Variables globales, locales et statiques locales.
    * Fonctions, y compris récursives.
    * Fonctions prédéfinies : `getchar()`, `getint()`, `putchar()`, `putint()`.

## Structure du projet

Le projet doit respecter l'arborescence suivante pour l'évaluation:
```

tpcc
├── makefile
├── src/               \# Fichiers sources (.c, .h, .l, .y)
├── bin/               \# Exécutable du compilateur (nommé tpcc)
├── obj/               \# Fichiers objets intermédiaires (.o)
├── rep/               \# Rapport du projet
├── testeur.sh         \# Script du banc de tests
├── get-put_int.c      \# Source des fonctions qui permettent de tester les entrées/sorties des builtins getint et putint avec `testeur.sh`
├── get-put_int.h      \# En-tête des fonctions qui permettent de tester les entrées/sorties des builtins getint et putint `testeur.sh`
└── test/              \# Jeux de tests
    ├── good/          \# Programmes corrects
    ├── syn-err/       \# Erreurs lexicales/syntaxiques
    ├── sem-err/       \# Erreurs sémantiques
    └── warn/          \# Programmes corrects avec avertissements

````

## Compilation

**Prérequis** : `gcc`, `flex`, `bison`, `make`.

Pour compiler le projet, exécutez la commande suivante à la racine du répertoire :
```bash
make
````

L'exécutable `tpcc` sera généré dans le répertoire `bin/`.

## Utilisation

### Ligne de commande

Le compilateur peut être lancé de deux manières:

1.  **Via redirection (entrée standard)** :

    ```bash
    ./bin/tpcc [OPTIONS] < chemin/vers/fichier.tpc
    ```

    Dans ce cas, le fichier assembleur généré sera `_anonymous.asm`.

2.  **En passant un fichier en argument** :

    ```bash
    ./bin/tpcc [OPTIONS] chemin/vers/fichier.tpc
    ```

    Dans ce cas, le fichier assembleur généré sera `fichier.asm`.

### Options

  * `--tree`, `-t` : Affiche l'arbre de syntaxe abstraite sur la sortie standard.
  * `--symtabs`, `-s` : Affiche toutes les tables des symboles sur la sortie standard.
  * `--help`, `-h` : Affiche un message d'aide et quitte.

### Codes de retour

Le programme se termine avec un code de retour spécifique en fonction du résultat :

  * **0** : Succès, le programme source est correct (même avec des avertissements).
  * **1** : Erreur lexicale ou syntaxique.
  * **2** : Erreur sémantique.
  * **3+** : Autre erreur (ex: option invalide, mémoire insuffisante...).

## Tests

Le répertoire `test/` contient quatre jeux d'essais pour les cas suivants:

1.  Programmes TPC corrects sans avertissements.
2.  Programmes avec des erreurs lexicales ou syntaxiques.
3.  Programmes avec des erreurs sémantiques.
4.  Programmes TPC corrects avec des avertissements.

Un script de déploiement est requis pour automatiser l'exécution de ces tests et générer un rapport de résultats.

