#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <glib.h>
#include <assert.h>

#include "strextra.h"
#include "command.h"

/*------------------Scommand--------------------------*/

struct scommand_s {
  GQueue* command_queue;
  char* red_in;
  char* red_out;
};
 
scommand scommand_new(void){
    scommand new_com = malloc(sizeof(struct scommand_s)); 
    new_com->red_in = NULL;
    new_com->red_out = NULL;
    new_com->command_queue = g_queue_new();

    assert(new_com != NULL && scommand_is_empty(new_com) && scommand_get_redir_in(new_com) == NULL && scommand_get_redir_out(new_com) == NULL);

    return new_com;
} 

scommand scommand_destroy(scommand self){
    assert(self != NULL);
 
    while (!scommand_is_empty(self)) {
        char *elem = g_queue_pop_head(self->command_queue);
        g_queue_remove(self->command_queue,elem);
        free(elem);
    }
    
    g_queue_free(self->command_queue);
    if (self->red_in!=NULL)
    {
        free(self->red_in);
    }
    if (self->red_out!=NULL)
    {
        free(self->red_out);
    }
    self->red_in = NULL;
    self->red_out = NULL;
    free(self);
    self = NULL;
    assert(self == NULL);
    
    return self;
}

void scommand_push_back(scommand self, char * argument){
    assert(self != NULL && argument != NULL);

    g_queue_push_tail(self->command_queue,argument);

    assert(!scommand_is_empty(self));
}

void scommand_pop_front(scommand self){
    assert(self != NULL && !scommand_is_empty(self));
    gpointer kill = g_queue_pop_head(self->command_queue);
    g_queue_remove(self->command_queue,kill);
    free(kill);

}

void scommand_set_redir_in(scommand self, char * filename){
    assert(self != NULL);
    free(self->red_in);
    self->red_in =  filename;
}

void scommand_set_redir_out(scommand self, char * filename){
    assert(self != NULL);
    free(self->red_out);
    self->red_out = filename;
}

bool scommand_is_empty(const scommand self){
    assert(self != NULL);

    return g_queue_is_empty(self->command_queue);
}

unsigned int scommand_length(const scommand self){
    assert(self != NULL);

    unsigned int res = g_queue_get_length(self->command_queue); // var result for assert verify

    assert((res == 0) == scommand_is_empty(self));

    return res;

}

char * scommand_front(const scommand self){
    assert(self != NULL && !scommand_is_empty(self));

    char* res = g_queue_peek_head(self->command_queue);// var result for assert verify

    assert(res != NULL);

    return res;

}

char * scommand_get_redir_in(const scommand self){
    assert(self != NULL);

    return self->red_in;
}
char * scommand_get_redir_out(const scommand self){
    assert(self != NULL);
    
    return self->red_out;
}

char * scommand_to_string(const scommand self){
    assert(self != NULL);

    char* comand_line = strmerge("","");

    if (!scommand_is_empty(self))
    {
        free(comand_line);
        unsigned int length = g_queue_get_length(self->command_queue);
        comand_line = strmerge("","");
        for (unsigned int i = 0; i < length; i++)
        {
            char* temp = comand_line;
            comand_line = strmerge(temp, g_queue_peek_nth(self->command_queue,i));
            free(temp);
            temp = NULL;
        }

        if(self->red_in != NULL){
            char * temp = strmerge(comand_line, " < ");
            free(comand_line);
            comand_line = strmerge(temp, self->red_in);
            free(temp);
            temp = NULL;
        }//Case #2.b) with redir in

        if(self->red_out != NULL){
            char * temp = strmerge(comand_line, " > ");
            free(comand_line);
            comand_line = strmerge(temp, self->red_out);
            free(temp);
            temp = NULL;
        }//Case #2.c) with redir out
    }
    
    assert(scommand_is_empty(self) || scommand_get_redir_in(self) == NULL || scommand_get_redir_out(self) == NULL || strlen(comand_line) > 0);
    return comand_line;
}

/*-------------------Pipeline---------------------------*/
struct pipeline_s{
    GQueue *command_pipe;  
    bool wait;
};

pipeline pipeline_new(void){
    pipeline new_pipe = malloc(sizeof(struct pipeline_s));

    new_pipe->command_pipe = g_queue_new();
    new_pipe->wait = true;
    assert(new_pipe != NULL && pipeline_is_empty(new_pipe) && pipeline_get_wait(new_pipe));
    
    return new_pipe;
}

pipeline pipeline_destroy(pipeline self){
    assert(self != NULL);

    while (!pipeline_is_empty(self)) {
        scommand sc = g_queue_pop_head(self->command_pipe);
        g_queue_remove(self->command_pipe,sc);
        scommand_destroy(sc); // Destruye cada scommand de la cola
    }
    
    free(self); // Libera la estructura pipeline
    self = NULL;

    assert(self == NULL);
    return self;
}

void pipeline_push_back(pipeline self, scommand sc){
    assert(self != NULL && sc != NULL);

    g_queue_push_tail(self->command_pipe,sc);

    assert(!pipeline_is_empty(self));
}

void pipeline_pop_front(pipeline self){//posible perdida
    assert(self != NULL && !pipeline_is_empty(self));

    scommand kill = g_queue_pop_head(self->command_pipe);
    g_queue_remove(self->command_pipe,kill);
    scommand_destroy(kill);
    
}

void pipeline_set_wait(pipeline self, const bool w){
    assert(self != NULL);

    self->wait = w;
}

bool pipeline_is_empty(const pipeline self){
    assert(self != NULL);

    return g_queue_is_empty(self->command_pipe);
}

unsigned int pipeline_length(const pipeline self){
    assert(self != NULL);

    unsigned int res = g_queue_get_length(self->command_pipe);

    assert((res == 0) == pipeline_is_empty(self));

    return res;
}

scommand pipeline_front(const pipeline self){
    assert(self != NULL && !pipeline_is_empty(self));

    scommand res = g_queue_peek_head(self->command_pipe);

    assert(res != NULL);

    return res;
}

bool pipeline_get_wait(const pipeline self){
    assert(self != NULL);

    return self->wait;
}

char * pipeline_to_string(const pipeline self){
    assert(self != NULL);

    char* comand_line = strmerge("","");

    if (!pipeline_is_empty(self))
    {   
        free(comand_line);
        unsigned int length = g_queue_get_length(self->command_pipe);
        scommand sc = g_queue_peek_nth(self->command_pipe,0);
        comand_line = scommand_to_string(sc);
        for (unsigned int i = 1; i < length; i++)
        {
            char* temp = comand_line;
            comand_line = strmerge(temp, " | ");
            free(temp);
            temp = comand_line;
            sc = g_queue_peek_nth(self->command_pipe,i);
            char* scmd_to_str = scommand_to_string(sc);
            comand_line = strmerge(temp, scmd_to_str);
            free(scmd_to_str);
            free(temp);
        }
        
        if(!self->wait){
            char * temp = strmerge(comand_line, " & ");
            free(comand_line);
            comand_line = temp;
        }//Case #2.b) with background
    }

    assert(pipeline_is_empty(self) || pipeline_get_wait(self) || strlen(comand_line) > 0);
    
    return comand_line;
}