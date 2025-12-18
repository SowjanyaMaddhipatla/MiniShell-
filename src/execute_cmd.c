#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <pwd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include "a3_parsing.h"
#include "hop.h"
#include "execute_cmd.h"
#include "log.h"
#include "commands.h"
#include "partd.h"
#include "parte.h"
#define MAX_TOKENS 1024
extern char foreground_command[INPUT_SIZE];
#define HOST_NAME_MAX 255
#define INPUT_SIZE 4100

// Return 1 if the command is a built-in command, 0 otherwise
int is_builtin_command(const char *cmd)
{
    if (cmd == NULL)
        return 0;
    return (strcmp(cmd, "reveal") == 0 || strcmp(cmd, "hop") == 0 || strcmp(cmd, "log") == 0);
}

void Execute_cmd(char *input, char *hd, char *prev_cwd, int from_log, char *log_file_path)
{
    Token tokens[MAX_TOKENS];
    if (strlen(input) == 0)
        return;


    int count = tokenize(input, tokens);

    // for(int i =0; i<count ;i++){
    //     printf("%d : %s\n",i,tokens[i].value);
    // }
    Parser parser = {.tokens = tokens, .token_count = count, .current = 0};

    if (!parse_shell_cmd(&parser))
    {
        printf("Invalid Syntax!\n");
        fflush(stdout);
        return;
    }

    int should_log = 1;

    if (from_log == 0)
    {
        for (int i = 0; i < count; i++)
        {
            if (strcmp(tokens[i].value, "log") == 0)
            {
                should_log = 0;
                break;
            }
        }
        if (should_log)
        {
            append_log(input, log_file_path);
        }
    }

    int has_seq = 0;
    int has_pipe = 0;

    for (int i = 0; i < count; i++)
    {
        if (tokens[i].type == T_SEMI || tokens[i].type == T_AND)
        {
            has_seq = 1;
        }
        else if (tokens[i].type == T_PIPE)
        {
            has_pipe = 1;
        }
    }

    if (has_seq)
    {
        // Handles commands separated by ; or &
        execute_sequential_background(tokens, count, hd, prev_cwd, log_file_path,input);
    }
    else if (has_pipe)
    {
        // Handles pipelines
        execute_pipeline(tokens, count, hd, prev_cwd , log_file_path,input);
    }
    else
    {
        // Handles a single foreground command
        strcpy(foreground_command,input);
        pid_t child_pid;
        int result = run_command(tokens, 0, count - 1, STDIN_FILENO, STDOUT_FILENO, hd, prev_cwd, &child_pid, log_file_path);
        if (result >= 0 && child_pid != -1)
        {
            foreground_pid = child_pid;
            int status;

            // Wait loop to properly handle stopped/continued jobs
            while (1)
            {
                
                pid_t w = waitpid(child_pid, &status, WUNTRACED);
                if (w == -1)
                {
                    perror("waitpid");
                    break;
                }

                if (WIFSTOPPED(status))
                {
                    // Job stopped (Ctrl-Z)
                    // Keep foreground_pid and foreground_command for signal handlers
                    break;
                }
                else if (WIFEXITED(status) || WIFSIGNALED(status))
                {
                    // Job exited normally or killed
                    foreground_pid = -1;
                    foreground_command[0] = '\0';  // Clear the command string
                    break;
                }
                
                // else continue waiting
                
            }
        }
    }
}
