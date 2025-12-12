#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#include <fcntl.h>

#include "command.h"
#include "builtin.h"
#include "execute.h"
#include "parsing.h"

#include <sys/types.h>
#include "tests/syscall_mock.h"

#define PIPEFD_READ 0
#define PIPEFD_WRITE 1

static void exec_command(scommand cmd){ //EJECUTA COMANDOS
    char* command_master = strdup(scommand_front(cmd)); //ORDEN DE COMANDOS SIN ARGUMENTOS

    char * file_in = scommand_get_redir_in(cmd);//REDIR
    char * file_out = scommand_get_redir_out(cmd);//REDOUT

    size_t n = scommand_length(cmd);   //TAMANO COMANDO
    
    char **arg = calloc(n+1,sizeof(char *));//GUARDO LOS ARGUMENTOS

    for (size_t i = 0; i < n; i++)
    {
        arg[i] = strdup(scommand_front(cmd));//GUARDO MEMORIA CADA UNO
        scommand_pop_front(cmd);//SACO EL ARGUMENTO YA TOMADO
    }

    if (file_in != NULL){ //SI EN EFECTO HAY UN ARCHIVO REDIR
        int redir_in = open(file_in, O_RDONLY,S_IRWXU);
        dup2(redir_in,STDIN_FILENO);//PASO EL STDIN A REDIR
        close(redir_in);
    }

    if (file_out != NULL){//EN EFECTO HAY UN ARCHIVO REDOUT
        int redir_out = open(file_out, O_CREAT|O_WRONLY, S_IRWXU);
        dup2(redir_out,STDOUT_FILENO);//PASO EL STDOUT A REDOUT
        close(redir_out);
    }

    execvp(command_master,arg);//EJECUTO EL COMMAND MASTER CON SUS ARGUMENTOS
    //NOTA, LOS ARGUMENTOS TIENE COMO PRIMER ELEMENTO EL COMMAND MASTER

}


static void exe_comp_pipe(pipeline apipe,size_t size,int* children_pids){
    assert(size > 1);
    
    scommand command;

    int pipefd[2];//PIPE 
    int temporalfd[2];//PIPE TEMPORAL
    
    for (size_t i = 0; i < size; i++)
    {
        command = pipeline_front(apipe);

        if (i != 0){//No es el primero guarda la pipe vieja en la temporal
                temporalfd[PIPEFD_READ] = pipefd[PIPEFD_READ];
                temporalfd[PIPEFD_WRITE] = pipefd[PIPEFD_WRITE];  
        }

        if (i != size -1 )//no es el ultimo crea la pipe
        {
            int respipe = pipe(pipefd);
            if (respipe == -1)
            {
                perror("PIPE ERROR");
                exit(EXIT_FAILURE);
            }
        }

        int fork_result = fork();

        if (fork_result == -1)
        {
            printf("FORK ERROR");
            exit(EXIT_FAILURE);
        }else if (fork_result == 0)//hijo
        {
            if (i != size - 1)//No es el ultimo comando
            {
                close(pipefd[PIPEFD_READ]);//CIERRO LA LECTURA NO SE USA
                dup2(pipefd[PIPEFD_WRITE],STDOUT_FILENO); //REDIRIJO LA SALIDA A STDOUT
                close(pipefd[PIPEFD_WRITE]);//CIERRO LA ESCRITURA
            }
            if (i != 0)
            {
                close(temporalfd[PIPEFD_WRITE]);//CIERRO ESCRITURA
                dup2(temporalfd[PIPEFD_READ],STDIN_FILENO);//REDIRIGIR ENTRADA DESDE LA PIPE ANTERIOR
                close(temporalfd[PIPEFD_READ]); //CIERRA LA LECTURA
            }
            
            exec_command(command);
            perror("Error executing command");
            exit(EXIT_FAILURE);
        }else{
            if (i != 0){//PADRE
                //CIERRO LAS PIPES TEMPORALES
                close(temporalfd[PIPEFD_READ]);
                close(temporalfd[PIPEFD_WRITE]);
            }
            children_pids[i] = fork_result;//guarda el pid del hijo
            pipeline_pop_front(apipe);//comando ejecutado
        }

    }
    if (pipeline_get_wait(apipe)) {
        for (unsigned int i = 0; i < size; ++i) {
            waitpid(children_pids[i], NULL, 0);//ESPERO QUE TERMINEN TODOS LOS HIJOS
        }
    }
}

void execute_pipeline(pipeline apipe){
    assert(apipe != NULL);

    if (pipeline_is_empty(apipe)){//PIPE VACIA
        return;

    }
    if (builtin_alone(apipe)){//PIPE CON BULTIN
    {
        builtin_run(pipeline_front(apipe));
        return;

    }

    if (!pipeline_get_wait(apipe)) //NO ZOMBIES
        // Para evitar procesos zombies
        signal(SIGCHLD, SIG_IGN);
    }

    unsigned int len = pipeline_length(apipe);//TAMANO PIPE
    int* children_pids = malloc(len * sizeof(int)); //RESERVO MEMORIA PARA LOS ID DE LOS HIJOS

    if (pipeline_length(apipe) == 1){//JUEGO POR SEPARADO CON LOS COMANDOS SIMPLES
        int fork_result = fork();
        if (fork_result == 0){//HIJO
            exec_command(pipeline_front(apipe));
            return;

        }else{//PADRE, ESPERA O NO DEPENDIENDO
            if(pipeline_get_wait(apipe)){//SIMPLES SIN &
                wait(NULL);

            }//SIMPLES CON & FOREGROUND
        }
    }else{
        exe_comp_pipe(apipe,len,children_pids);//EJECUTA COMANDOS COMPUESTOS
        return;
    }

    free(children_pids);//LIBERA A LOS HIJOS
    
}