#include <stdlib.h>
#include <stdbool.h>

#include "parsing.h" 
#include "parser.h"
#include "command.h"

static scommand parse_scommand(Parser p) {
    
    parser_skip_blanks(p);        
    
    bool comienza_con_pipe = false;
    parser_op_pipe(p, &comienza_con_pipe);      //Checkeo si empieza con un pipe
    if (comienza_con_pipe)
    {
        printf("Error: El comando no puede empezar con una pipe (|).\n"); //Podriamos tirarlo como warning y sacarselo en vez de cortar el programa
        return NULL; //En caso de tomarlo como Warning habria que sacar esto
    }

    bool comienza_con_ampersan = false;
    parser_op_background(p,&comienza_con_ampersan);
    if (comienza_con_ampersan)
    {
        printf("Error: El comnado no puede empezar con un ampersan (&).\n");
        return NULL;
    }
    

    scommand cmd = scommand_new();
    arg_kind_t type;
    char *arg = NULL;
    
    while (!parser_at_eof(p))
    {
        parser_skip_blanks(p); //No se si el parser_next_blanks te saca los espacios o no, lo pongo por las dudas
        arg = parser_next_argument(p,&type);

        if (arg == NULL)
        {
            break; // encontro un (|) o un (&)
        }

        if (type == ARG_NORMAL)
        {
            scommand_push_back(cmd,arg);
        }else if(type == ARG_OUTPUT)
        {
            if (scommand_get_redir_out(cmd) == NULL)
            {
                scommand_set_redir_out(cmd,arg);
            }else
            {
                cmd = scommand_destroy(cmd);
                break;
            }
        }else if (type == ARG_INPUT)
        {
            if (scommand_get_redir_in(cmd) == NULL)
            {
                scommand_set_redir_in(cmd,arg);
            }else
            {
                cmd = scommand_destroy(cmd);
                break;
            }
        }
    }

    if(scommand_is_empty(cmd)){
        cmd = scommand_destroy(cmd);
        return cmd;
    }
    
    return cmd;
}

pipeline parse_pipeline(Parser p) {
    pipeline result = pipeline_new();
    scommand cmd = NULL;
    bool error = false;
    bool another_pipe = true;

    cmd = parse_scommand(p);
    error = (cmd==NULL);
    
    while (another_pipe && !error) {
        pipeline_push_back(result,cmd);
        parser_op_pipe(p, &another_pipe);
        if (another_pipe)
        {
            cmd = parse_scommand(p);
            error = (cmd==NULL);
        }
    }

    if (error)
    {
        result = pipeline_destroy(result);
        return result;
    }else if (!error) {
        bool is_background = false;
        parser_skip_blanks(p);
        parser_op_background(p, &is_background);
        pipeline_set_wait(result, !is_background);
    }

    parser_skip_blanks(p);

    bool garbage = false;
    parser_garbage(p, &garbage);

    return result;
}
