#!/bin/bash

tpcc=./bin/tpcc
global_good=0
global_wrong=0

fonction_calculpourcent(){
    echo note $(($((100 * $1)) / $(($1 + $2))))%
}

fonction_bilan(){
    repertoir=$1
    good=$2
    wrong=$3
    echo fichiers $repertoir
    echo correct   $good
    echo incorrect $wrong
    fonction_calculpourcent $good $wrong
}

fonction_exec(){

    repertoir=$1
    path_to_tests=tests/$repertoir/*
    files=$(ls $path_to_tests)

    local_good=0
    local_wrong=0

    gcc -c get-put_int.c -o get-put_int.o -include get-put_int.h

    stdin_val=$(seq -10 100)

    for file_wo_path in $files
    do  
        # fichier dans lequel on cherche
        file=$file_wo_path
        # valeur de retour attendu apres l'exec

        cat $file > _test_.c
        gcc -c -o _test_.o _test_.c  -include get-put_int.h                  &> /dev/null
        gcc _test_.o  get-put_int.o
        ./a.out <<< $stdin_val                                               &> /dev/null
        return_wanted=$?
        
        $tpcc < $file                                                        &> /dev/null
        nasm -f elf64   _anonymous.asm                                       
        gcc  _anonymous.o -nostartfiles -no-pie -fwrapv                         
        ./a.out <<< $stdin_val                                               &> /dev/null
        return_got=$?


        if [[ $return_wanted != $return_got ]]
        then 
            echo $file_wo_path
            echo attendu : $return_wanted
            echo obtenu  : $return_got
            echo 
            local_wrong=$(($local_wrong + 1))  
            global_wrong=$(($global_wrong + 1))  
        else
            local_good=$(($local_good + 1))  
            global_good=$(($global_good + 1))
        fi 
    done

    fonction_bilan $repertoir $local_good $local_wrong
}

fonction_err(){

    repertoir=$1
    return_wanted=$2

    local_good=0
    local_wrong=0

    for file in $(ls tests/$repertoir/*)
    do
        $tpcc < $file                                              &> /dev/null
        return_got=$?
        if [ $return_wanted -ne $return_got ]
        then
            echo $file
            local_wrong=$(($local_wrong + 1))  
            global_wrong=$(($global_wrong + 1))  
        else
            local_good=$(($local_good + 1))  
            global_good=$(($global_good + 1))  
        fi
    done
 
    fonction_bilan $repertoir $local_good $local_wrong
}


return_wanted=1
for repertoir in syn-err sem-err
do
    echo -e "\n\n-----------------------"
    fonction_err $repertoir $return_wanted
    return_wanted=$(($return_wanted + 1)) 
done

for repertoir in  warn good
do
    echo -e "\n\n-----------------------"
    fonction_exec $repertoir
done

echo -e "\n\n-----------------------"
fonction_bilan TEST $global_good $global_wrong

rm _test_* _anonymous* a.out get-put_int.o