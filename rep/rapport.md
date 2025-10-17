# Rapport Projet de Compilation : TPCC

Siwar BOUHAFA et Maessa KRIFA


## Sommaire
* [Rapport Projet de Compilation : TPCC](#rapport-projet-de-compilation--tpcc)
    * [Sommaire](#sommaire)
    * [Fonctionnalitées](#fonctionnalitées)
        * [L'analyseur syntaxique](#l'analyseur-syntaxique)
        * [L'analyseur sémantique](#l'analyseur-sémantique)
            * [Erreurs](#erreurs)
            * [Avertissement](#avertissement)
            * [Bizarrerie](#bizarrerie)
        * [Le compilateur](#le-compilateur)
    * [Bug](#bug)
        * [Sémantique ](#sémantique-)
        * [Compilation](#compilation)
    * [Difficultés](#difficultés)
        * [Tables des Symboles](#tables-des-symboles)
        * [Sémantiques](#sémantiques)
        * [Compilation](#compilation)

<!-- table of contents created by Adrian Bonnet, see https://Relex12.github.io/Markdown-Table-of-Contents for more -->
## Fonctionnalitées
### L'analyseur syntaxique
L'analyseur est resté le même depuis tpcas.

### L'analyseur sémantique

#### Erreurs

Les cas suivant sont considérés comme des erreurs sémantiques : 

- **Redeclaration** : 

    Deux symboles de même portée ne peuvent pas avoir le même identificateur. En tpc, il n'existe que deux portées différentes, une portée globales, et une portée locale. Dans le cas de portée globale, une fonction et une variable globale ne peuvent pas avoir le même identificateur. Dans le cas de portée locale, un paramêtre et une variable locale ne peuvent pas avoir le même identificateur.


- **Undeclared** : 

    Quand on tente d'utiliser une variable non déclarée.

- **VoidNotIgnored** et **VoidInvalidUse**

    Ces deux erreurs sont très semblables, ils concernent l'utilisation de la valeur de retour d'une fonction `void`. Nous avons voulu copié le comportement de `gcc`, et nous avons constaté deux types de messages différents. Mais lors de nos tests et recherche nous n'avons finalement pas compris la différence entre les deux. Nous les avont quand même laissé. La plus fréquemment utilisée par `gcc` dans nos tests est `VoidNotIgnored`.

- **ToFewArgs** : 

    Une fonction reçoit moins d'argument qu'elle n'a de paramêtres.

- **ToManyArgs** :

    Une fonction reçoit plus d'argument qu'elle n'a de paramêtres.

- **DeclarationImplicite** :

    Appel d'une fonction non déclarée.

- **WrongReturn** :

    Fonction de type `void` qui renvoit une expression non `void` ou inversement. 

- **NotAfunction** :

    Utilisation d'un identificateur de variable pour un appel de fonction. Cela arrive si une variable à une portée locale porte le même nom qu'une fonction. 

- **NoMain** :

    Absence de la fonction `int main`.

- **NoReturn** : 

    Absence totale de l'instruction `return` dans une fonction non `void`.


#### Avertissement

- **Troncature** :

    On tente de stocker une expression de type `int` dans un espcae prévu pour un `char`. Dans ce cas, la compilation a quand même lieu, mais seule l'octet de poid faible est concervé. Si l'espace est suffisant, ie un entier compris entre `127` et `-128`, le comportement reste celui attendu.

- **NonVoidFun** :

    Si une fonction non `void` ne contient pas une instruction `return` dans chaque cas. 
    
    Exemple : 
    ```c
    // Affiche un avertissement 
    int fonction1(void){
        if (1);
        else       return 1;
    }
    // Affiche un avertissement 
    int fonction2(void){
        if (1)  return 1;
    }
    // N'affiche pas d'avertissement 
    int fonction3(void){
        if (1)     return 1;
        else       return 0;
    }
    // N'affiche pas d'avertissement 
    int fonction4(void){
        if (1)     return 1;
        return 0;
    }
    int main(void){return 1;}
    ```

- **Unreachable** :

    Une instruction suit un `return`.


    Exemple : 
    ```c
    int main(void){
        if (1)
            return 1;
        else 
            return 2;
        return 1;     //  cette instruction déclanche un avertissement
    }
    ```

#### Bizarrerie

Lorsqu'une erreur survient dans une instruction, son analyse est imédiatement stoppée. On fait remonter l'erreur jusqu'à la boucle de vérification `verifie_suiteInstr`, et on reprend l'analyse à l'instruction suivante.
Avec cette méthode d'analyse, on peut signaler des erreurs qui n'existent pas, car on a ignoré une fin d'instruction.
Le seul cas sur lequel nous avont observé cela est l'absence de `return` (et nous pensons que c'est le seul cas possible). Ceci est visible sur cet exemple :

```c
void g(char a){}

int main(void){

    if (g('a')){          // <--- erreur "void value not ignored as it ought to be"
        return 0;       
    }
    else {
        return 1;
    }   
}
```
Qui affiche les erreurs suivantes : 
```
ERREUR: VoidNotIgnored|5:14: 
'g' void value not ignored as it ought to be
ERREUR: NoReturn|3:14: 
No return in function 'main'
```

L'analyseur détecte une erreur dans la condition de l'instruction `IfElse`. Il s'arrête de lire le reste de l'instruction.
Notre analyseur considère que l'absence de `return` dans une fonction non `void` est une erreur.
Or en s'arretant après l'analyse de la condition, l'analyseur ignore l'existance de `return`. Il détecte alors une absence de `return`.
Ce problème peut facilement être évité en changeant l'odre des vérifications des enfants des instructions conditionnelle.
Ces noeuds sont de la forme : `instrConditionnelle (enfant1: condition, enfant2: branche1, [enfant3 : branche3])`
Ainsi on vérifierait les branchements `enfant2` et `enfant3`, avant la condition. Nous ne trouvons pas cela cohérent, donc nous choisissons que lorsqu'une erreur est détéctée, celles qui suivent peuvent ne pas être fiables.

### Le compilateur

Le compilateur est complet, mais buggé. 
Le cours était notre principale source pour suivre les conventions. `Compiler Explorer` a aussi été d'une grande aide, il a permis de voir une application propre du cours. Nous avons essayé de copier son code généré notement sur l'allocation automatique et sa gestion des appels de fonctions et des paramêtres/arguments.  

Le programme de génération de code ouvre un fichier _anonymous.asm, puis il traduit : 
- l'allocation statique si nécessaire
- le point d'entrée `start` qui appelle le `main` sans paramêtres (même si la sémantique autorise les paramêtres dans le `main`)
- les fonctions écrites dans le code `tpc`.
puis enfin, il ecrit les fonctions d'entrées/sorties.

Le compilateur utilise principalement la pile pour évaluer les expression. Sauf pour les expressions qui vont directement être stockée, exemple : `a = 1;` est traduit en `mov type_de_a [rsp - adr_de_a], 1` .

La répartitions des adresses est faite lors de la construction des tables de symboles. La structure `TableSymbols` contient un champ `last_adresse_dispo` qui correspond à l'espace nécessaire pour les allocations (automatiques ou statiques). Les variables locale `static` et globale sont allouée statiquement dans la section `.bss`. La mémoire allouée autaumatiquement concerne les variables locales (non `static`) et les paramêtres (qui une fois initialisés, sont traités comme des variables locales).  Les variables locales et les 6 premiers paramêtres sont stockés sur la pile dans des adresses négatives relatives à `rbp`. réserve l'espace necessaire, puis on copie les registres contenant des arguments sur la pile (aux adresses stockées dans les `Symbol`). Les paramêtres suivant sont `push` avant l'appel de la fonction, leur adresse relative à `rbp` est donc positive.  
Cette partie a necessité de modifier les `tables des symboles` et leur constructions car initialement, rien n'était consacré aux adresses. 

Les étiquettes des sauts sont de la forme `et[x]` où `x` est un `unisgned long`, ils n'en existent que 2<sup>64</sup> - 1. Seules les instructions qui nécessitent une évaluation booléenne en génèrent. Pour chaque instruction nécéssitant un `booleen`, on génère trois étiquettes par défaut, puis pour chaque `And|Or` de l'expression, on génère une nouvelle étiquette. 


Les registres principalement utilisés pour évaluer les expressions sont rax et rcx. 

