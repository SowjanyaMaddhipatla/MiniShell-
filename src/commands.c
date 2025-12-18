#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h> // For open()
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <errno.h>

#include "a3_parsing.h"
#include "hop.h"
#include "execute_cmd.h"
#include "log.h"
#include "commands.h"

#define MAX_TOKENS 1024
extern char foreground_command[INPUT_SIZE];

char **tokens_to_argv(Token *tokens, int count)
{
    char **argv = malloc((count + 1) * sizeof(char *));
    for (int i = 0; i < count; i++)
    {
        argv[i] = strdup(tokens[i].value);
        // to duplicate
    }
    argv[count] = NULL;
    // for(int i =0; i<count+1 ;i++){
    //     printf("from tta : %d : %s\n",i,argv[i]);
    // }
    return argv;
}

// =================== NEW FUNCTION: open input file for redirection ===================
int open_input_file(const char *filename)
{
    int fd = open(filename, O_RDONLY);
    if (fd < 0)
    {
        
        // Print prompt immediately after error before returning

        fflush(stdout);
        return -1; // skip execution of this command
    }
    return fd;
}

// =================== NEW FUNCTION: open output file for redirection ===================
int open_output_file(const char *filename, int append)
{
    int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    int fd = open(filename, flags, 0644);
    if (fd < 0)
    {
        
        // Print prompt immediately after error before returning

        fflush(stdout);
        return -1; // skip execution of this command
    }
    return fd;
}
// =================== NEW FUNCTION:
int run_command(Token *tokens, int start, int end, int input_fd, int output_fd, char *hd, char *prev_cwd, pid_t *child_pid_out, char *log_file_path)
{
    if (start > end)
        return -1;
    int count = end - start + 1;
    
    char *cmd = tokens[start].value;

    if (strcmp(tokens[0].value, "hop") == 0)
    {
        hop(tokens, count, hd, prev_cwd);
        
        if (child_pid_out){
            *child_pid_out = -1;
        }
           
        return 0;
    }

    if (strcmp(tokens[0].value, "reveal") == 0)
    {
        handle_reveal_pipeline(count, tokens, hd, prev_cwd);
        if (child_pid_out)
            *child_pid_out = -1;
        return 0;
    }

    if (strcmp(tokens[0].value, "ping") == 0)
    {
        if (count != 4)
        {
            printf("Invalid syntax!\n");
            fflush(stdout);
            if (child_pid_out)
                *child_pid_out = -1;
            return 0;
        }

        char *argv[] = {tokens[0].value, tokens[1].value, tokens[2].value};
        ping_command(3, argv);
        if (child_pid_out)
            *child_pid_out = -1;
        return 0;
    }

    if (strcmp(tokens[0].value, "activity") == 0 || strcmp(tokens[0].value, "activities") == 0)
    {
        print_activities();
        if (child_pid_out)
            *child_pid_out = -1;
        return 0; // success but no process created
    }
    // Handle built-in commands directly:
    if (strcmp(cmd, "log") == 0)
    {
        handle_log_command(count, tokens, hd, prev_cwd, log_file_path);
        if (child_pid_out)
            *child_pid_out = -1;
        return 0; // success but no process created
    }
    else if (strcmp(cmd, "activities") == 0)
    {
        // calling built-in function to print background jobs or similar
        print_activities();
        if (child_pid_out)
            *child_pid_out = -1;
        return 0;
    }
    else if (strcmp(cmd, "fg") == 0)
    {
        // Implement foreground job control function

        int arg_count = end - start ;
        char **argv = tokens_to_argv(tokens + start + 1, arg_count);
       // printf("from fg : %d", arg_count);
        fg_command(arg_count, argv);

        // free after use
        for (int i = 0; i < arg_count; i++)
        {
            free(argv[i]);
        }
        free(argv); // pass args after fg
        if (child_pid_out)
            *child_pid_out = -1;
        return 0;
    }
    else if (strcmp(cmd, "bg") == 0)
    {
        // Implement background job control function
        int arg_count = end - start ;
        char **argv = tokens_to_argv(tokens + start + 1, arg_count);
       // printf("from bg : %d", arg_count);
        //for (int i = 0)
        bg_command(arg_count, argv);

        // free after use
        for (int i = 0; i < arg_count; i++)
        {
            free(argv[i]);
        }
        free(argv);
        if (child_pid_out)
            *child_pid_out = -1;
        return 0;
    }
    // else if ping or other commands, just fall through to execvp.

    // For everything else, call run_single_command 
    return run_single_command(tokens, start, end, input_fd, output_fd, hd, prev_cwd, child_pid_out);
}

// =================== NEW FUNCTION: run a single command segment with redirections ================
int run_single_command(Token *tokens, int start, int end, int input_fd, int output_fd, char *hd, char *prev_cwd, pid_t *child_pid_out)
{
    char *argv[MAX_TOKENS];
    int argc = 0;

    int in_redir_fd = -1;
    int out_redir_fd = -1;

    // Parse redirections and build argv
    for (int i = start; i <= end; i++)
    {
        if (tokens[i].type == T_INPUT)
        {
            if (i + 1 <= end && tokens[i + 1].type == T_NAME)
            {
                if (in_redir_fd >= 0)
                    close(in_redir_fd);
                in_redir_fd = open_input_file(tokens[i + 1].value);
                if (in_redir_fd < 0)
                {
                    fprintf(stderr, "No such file or directory\n");
                    fflush(stdout);
                    return -1;
                }

                i++;
            }
            else
            {
                fprintf(stderr, "Syntax error near input redirection\n");
                fflush(stdout);
                return -1;
            }
        }
        else if (tokens[i].type == T_OUTPUT)
        {
            if (i + 1 <= end && tokens[i + 1].type == T_NAME)
            {
                if (out_redir_fd >= 0)
                    close(out_redir_fd);
                out_redir_fd = open_output_file(tokens[i + 1].value, 0);
                if (out_redir_fd < 0)
                {
                    fprintf(stderr, "Unable to create file for writing\n");
                    fflush(stdout);
                    return -1;
                }
                i++;
            }
            else
            {
                fprintf(stderr, "Syntax error near output redirection\n");
                fflush(stdout);
                return -1;
            }
        }
        else if (tokens[i].type == T_APPEND)
        {
            if (i + 1 <= end && tokens[i + 1].type == T_NAME)
            {
                if (out_redir_fd >= 0)
                    close(out_redir_fd);
                out_redir_fd = open_output_file(tokens[i + 1].value, 1);
                if (out_redir_fd < 0)
                {
                    fprintf(stderr, "Unable to create file for writing\n");
                    fflush(stdout);
                    return -1;
                }
                i++;
            }
            else
            {
                fprintf(stderr, "Syntax error near append redirection\n");
                fflush(stdout);
                return -1;
            }
        }
        else if (tokens[i].type == T_NAME)
        {
            argv[argc++] = tokens[i].value;
        }
    }

    argv[argc] = NULL;

    if (argc == 0)
    {
        fprintf(stderr, "Empty command\n");
        fflush(stdout);
        if (in_redir_fd >= 0)
            close(in_redir_fd);
        if (out_redir_fd >= 0)
            close(out_redir_fd);
        return -1;
    }

    if (in_redir_fd < 0)
        in_redir_fd = input_fd;
    else if (input_fd != STDIN_FILENO)
        close(input_fd);

    if (out_redir_fd < 0)
        out_redir_fd = output_fd;
    else if (output_fd != STDOUT_FILENO)
        close(output_fd);

    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return -1;
    }
    else if (pid == 0)
    {
        // Child process
        setpgid(0, 0); // Create new process group for job control

        if (in_redir_fd != STDIN_FILENO)
        {
            dup2(in_redir_fd, STDIN_FILENO);
            close(in_redir_fd);
        }

        if (out_redir_fd != STDOUT_FILENO)
        {
            dup2(out_redir_fd, STDOUT_FILENO);
            close(out_redir_fd);
        }

        execvp(argv[0], argv);
        if (errno == ENOENT)
        {
            fprintf(stderr, "Command not found!\n");
            fflush(stdout);
        }
        else
        {
            perror("execvp");
        }
        exit(EXIT_FAILURE);
    }
    else
    {
        // Parent
        setpgid(pid, pid); // Put child in its own process group

        if (in_redir_fd != STDIN_FILENO)
            close(in_redir_fd);
        if (out_redir_fd != STDOUT_FILENO)
            close(out_redir_fd);

        if (child_pid_out)
            *child_pid_out = pid;

        return pid;
    }
   
}

// =================== NEW FUNCTION: Execute pipeline of commands separated by pipes ===============

int execute_pipeline(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path, char *input)
{
    int pipefds[2], in_fd = STDIN_FILENO;
    pid_t last_pid = -1;
    char full_command[INPUT_SIZE] = "";
    int start = 0;

    for (int i = 0; i <= token_count; i++)
    {
        if (i == token_count || tokens[i].type == T_PIPE)
        {
            int end = i - 1;

            Token cmd_tokens[MAX_TOKENS];
            int cmd_count = 0;

            for (int j = start; j <= end; j++)
            {
                cmd_tokens[cmd_count++] = tokens[j];
            }
            cmd_tokens[cmd_count++] = (Token){T_END, ""};

            if (i < token_count)
            {
                if (pipe(pipefds) == -1)
                {
                    perror("pipe");
                    return -1;
                }
            }

            pid_t pid;
            int out_fd = (i < token_count) ? pipefds[1] : STDOUT_FILENO;

            int result = run_command(cmd_tokens, 0, cmd_count - 1, in_fd, out_fd, hd, prev_cwd, &pid, log_file_path);

            if (in_fd != STDIN_FILENO)
                close(in_fd);
            if (i < token_count)
            {
                close(pipefds[1]);
                in_fd = pipefds[0];
            }

            // Accumulate command string
            for (int j = 0; j < cmd_count - 1; j++)
            {
                strcat(full_command, cmd_tokens[j].value);
                if (j < cmd_count - 2)
                    strcat(full_command, " ");
            }
            if (i < token_count)
                strcat(full_command, " | ");

            last_pid = pid;
            start = i + 1;
        }
    }

    if (last_pid != -1)
    {
        // Set foreground tracking variables
        foreground_pid = last_pid;
        strncpy(foreground_command, full_command, INPUT_SIZE - 1);
        foreground_command[INPUT_SIZE - 1] = '\0';

        //printf("DEBUG: foreground_command set to: '%s'\n", foreground_command);

        int status;
        waitpid(last_pid, &status, WUNTRACED);
        if (!WIFSTOPPED(status))
        {
            foreground_pid = -1;
        }
    }

    return 0;  // Return success
}
