#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <glib.h>
#include <assert.h>
#include <string.h>
#include <unistd.h>
#include "command.h"
#include "builtin.h"
#include "tests/syscall_mock.h"
//#include "b_internal_run.h"

static void cd(char* path){
    if (path == NULL){
        chdir(getenv("HOME"));
    }else{
        if (chdir(path) == -1){
            perror(path);
        }
    }
    return;
}//queda liberar memoria en el builtin, por como se implemento

static void help(void){
    printf ("-----MYBASH-----\n");
    printf("Autores: Tula Luciano, Sandoval Matias, Andy Galvan, Videla Ignacio\n");
    printf("Comandos implementados: \n");
    printf("                       cd: Utilizado para moverse entre directorios\n                       cd [path].\n");
    printf("                       help: Imprime la informacion de la consola MyBash.\n");
    printf("                       exit: Cierra la consola.\n");
    return;
}

static void exit_com(void){
    printf("Gracias vuelva prontos :D \n"); // :D, :), B), :S, :P, 
    exit(EXIT_SUCCESS); 
    return;
}

//pd tengo copia del builtin is internal anterior por las dudas :D
static bool is_cd (scommand cmd){
    return (strcmp(scommand_front(cmd), "cd") == 0);
}

//func aux que comprueba si el comando es exit 
static bool is_exit (scommand cmd){
    return (strcmp(scommand_front (cmd), "exit") == 0);
}

//func aux que comprueba si el comando es help
static bool is_help (scommand cmd){
    return (strcmp(scommand_front (cmd), "help") == 0);
}

bool builtin_is_internal(scommand cmd){
    assert(cmd != NULL); //verifica q el comando no sea nulo
    return is_cd(cmd) || is_exit(cmd) || is_help(cmd);
}

bool builtin_alone(pipeline p){

    assert(p != NULL);

    bool res = (pipeline_length(p) == 1) && builtin_is_internal(pipeline_front(p));

    return res;

}

void builtin_run(scommand cmd){

    assert(builtin_is_internal(cmd));
    if (is_cd(cmd))
    {
        if (scommand_length(cmd) == 1)
        {
            cd(NULL);
        }else{
            scommand_pop_front(cmd);
            cd(scommand_front(cmd));
        }
    }
    if (is_help(cmd))
    {
        help();
        return;
    }
    if (is_exit(cmd))
    {
        exit_com();
        return;
    }
}