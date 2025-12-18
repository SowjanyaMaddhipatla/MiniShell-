#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include "partd.h"
#include "parte.h"
#include "execute_cmd.h"
#include "a3_parsing.h"
#define MAX_TOKENS 1024
extern char foreground_command[INPUT_SIZE];
#define T_SEMI 3
#define T_AND 2
#define T_END 7 

static void execute_in_background(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path, int job_number);
static void execute_in_foreground(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path);

// Add a background job to list


void add_background_job(int job_number, pid_t pid, const char *command, JobState state)
{
    BackgroundJob *new_job = malloc(sizeof(BackgroundJob));
    if (!new_job)
    {
        perror("malloc");
        return;
    }
    new_job->job_number = job_number;
    new_job->pid = pid;
    strncpy(new_job->command, command, INPUT_SIZE - 1);
    new_job->command[INPUT_SIZE - 1] = '\0';
    new_job->state = state; // Store state
    new_job->next = bg_jobs_head;
    bg_jobs_head = new_job;
}


// Remove a background job by pid
void remove_background_job(pid_t pid)
{
    BackgroundJob **curr = &bg_jobs_head;
    while (*curr)
    {
        if ((*curr)->pid == pid)
        {
            BackgroundJob *to_free = *curr;
            *curr = (*curr)->next;
            free(to_free);
            return;
        }
        curr = &((*curr)->next);
    }
}
void check_background_jobs()
{
    int status;
    pid_t pid;
    BackgroundJob **curr = &bg_jobs_head;


    while (*curr)
    {
        pid = waitpid((*curr)->pid, &status, WNOHANG | WUNTRACED);  // Fix: added WUNTRACED

        if (pid == 0)
        {
            // Not exited or stopped
            curr = &((*curr)->next);
        }
        else if (pid == -1)
        {
            // Error: remove from list
            BackgroundJob *to_free = *curr;
            *curr = (*curr)->next;
            free(to_free);
        }
        else
        {
            if (WIFSTOPPED(status))
            {
                (*curr)->state = STOPPED;
                curr = &((*curr)->next);
            }
            else
            {
                // Process finished: print and remove
                char command_copy[INPUT_SIZE];
                strncpy(command_copy, (*curr)->command, INPUT_SIZE - 1);
                command_copy[INPUT_SIZE - 1] = '\0';

                if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
                {
                    printf("%s with pid %d exited normally\n", command_copy, pid);
                    fflush(stdout);

                }
                else
                {
                    printf("%s with pid %d exited abnormally\n", command_copy, pid);
                    fflush(stdout);

                }

                BackgroundJob *to_free = *curr;
                *curr = (*curr)->next;
                free(to_free);
            }
        }
    }
} 


// Forward declarations of helper functions (implemented below)

void execute_sequential_background(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path,char* input)
{
    int start = 0;

    for (int i = 0; i <= token_count; i++)
    {
        if (i == token_count || tokens[i].type == T_SEMI || tokens[i].type == T_AND)
        {
            int end = i - 1;

            Token cmd_tokens[MAX_TOKENS];
            int cmd_count = 0;

            for (int j = start; j <= end; j++)
            {
                cmd_tokens[cmd_count++] = tokens[j];
            }
            // Append end token
            cmd_tokens[cmd_count++] = (Token){T_END, ""};

            int background = (i < token_count && tokens[i].type == T_AND);

            if (background)
            {
                execute_in_background(cmd_tokens, cmd_count, hd, prev_cwd, log_file_path, global_job_counter++);
            }
            else
            {
                strcpy(foreground_command,input);
                execute_in_foreground(cmd_tokens, cmd_count, hd, prev_cwd, log_file_path);
            }

            start = i + 1;
        }
    }
}

static void execute_in_foreground(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path)
{
    char input[INPUT_SIZE] = "";

    for (int i = 0; i < token_count - 1; i++)  // exclude T_END token
    {
        strcat(input, tokens[i].value);
        if (i < token_count - 2)
            strcat(input, " ");
    }

    

    
    Execute_cmd(input, hd, prev_cwd, 1, log_file_path);
    //printf("DEBUG from execute: foreground_command set to: '%s'\n", foreground_command);

}



static void execute_in_background(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path, int job_number)
{ 

    char input[INPUT_SIZE] = "";
    for (int i = 0; i < token_count - 1; i++)
    { // exclude T_END
        strcat(input, tokens[i].value);
        strcat(input, " ");
    }

    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return;
    }

    if (pid == 0)
    {
        // Child: redirect stdin from /dev/null to detach terminal input
        int devnull = open("/dev/null", O_RDONLY);
        if (devnull >= 0)
        {
            dup2(devnull, STDIN_FILENO);
            close(devnull);
        }

        Execute_cmd(input, hd, prev_cwd, 1, log_file_path);
        exit(0);
    }
    else
    {
        // Parent
        printf("[%d] %d\n", job_number, pid);
        fflush(stdout);

        
        add_background_job(job_number, pid, input, RUNNING);
    }
}

