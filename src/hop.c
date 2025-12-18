#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "hop.h"
#include "a3_parsing.h"
#include <dirent.h>
#include <sys/wait.h>

#define MAX_ARGS 100

#define MAX_CMDS 10

int is_valid_flag(const char *str)
{
    if (strlen(str) < 2) // Reject lone '-'
        return 0;

    for (int i = 1; str[i]; i++)
    {
        if (str[i] != 'a' && str[i] != 'l')
            return 0;
    }
    return 1;
}

int split_commands(int count, Token *tokens, int cmd_indices[])
{
    // cmd_indices stores starting index of each command in pipeline
    int cmd_count = 0;
    cmd_indices[cmd_count++] = 0;
    for (int i = 0; i < count; i++)
    {
        if (tokens[i].type == T_PIPE)
        {
            if (i + 1 < count)
                cmd_indices[cmd_count++] = i + 1;
            else
                return -1; // syntax error: pipe at end
        }
    }
    return cmd_count;
}
void handle_reveal_pipeline(int count, Token *tokens, const char *home, char *prev_cwd)
{
    int cmd_starts[MAX_CMDS];
    int cmd_count = split_commands(count, tokens, cmd_starts);
    if (cmd_count <= 0)
    {
        printf("Syntax error: Invalid pipe usage\n");
        fflush(stdout);
        return;
    }

    int pipefds[2 * (cmd_count - 1)]; // pipe fds for n-1 pipes

    // Create all pipes
    for (int i = 0; i < cmd_count - 1; i++)
    {
        if (pipe(pipefds + i * 2) < 0)
        {
            perror("pipe");
            return;
        }
    }

    for (int i = 0; i < cmd_count; i++)
    {
        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
            return;
        }
        
        if (pid == 0)
        {
            // Child process

            // If not first command, replace stdin with read end of previous pipe
            if (i > 0)
            {
                dup2(pipefds[(i - 1) * 2], STDIN_FILENO);
            }

            // If not last command, replace stdout with write end of current pipe
            if (i < cmd_count - 1)
            {
                dup2(pipefds[i * 2 + 1], STDOUT_FILENO);
            }

            // Close all pipe fds in child
            for (int j = 0; j < 2 * (cmd_count - 1); j++)
            {
                close(pipefds[j]);
            }

            // Find start and end of tokens for this command
            int start = cmd_starts[i];
            int end = (i == cmd_count - 1) ? count : cmd_starts[i + 1] - 1;

            // Extract tokens for this command
            Token cmd_tokens[INPUT_SIZE];
            int cmd_token_count = 0;

            for (int k = start; k < end; k++)
            {
                if (tokens[k].type == T_OUTPUT)
                {
                    // Handle output redirection only on last command
                    if (i == cmd_count - 1 && k + 1 < end)
                    {
                        int fd = open(tokens[k + 1].value, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if (fd < 0)
                        {
                            perror("open");
                            exit(1);
                        }
                        dup2(fd, STDOUT_FILENO);
                        close(fd);
                        k++; // skip filename token
                    }
                    else
                    {
                        printf("Invalid redirection usage\n");
                        fflush(stdout);
                        exit(1);
                    }
                }
                else
                {
                    cmd_tokens[cmd_token_count++] = tokens[k];
                }
            }
            // Null terminate token array if you have T_END, or just keep track of count

            // Now running reveal builtin with cmd_tokens
            if (cmd_token_count > 0 && strcmp(cmd_tokens[0].value, "reveal") == 0)
            {
                reveal_from_tokens(cmd_token_count, cmd_tokens, home, prev_cwd);
            }
            else
            {
                //  external cmds in pipeline, exec here
                printf("Unsupported command in pipeline\n");
                fflush(stdout);
            }

            exit(0);
            
        }
    }

    // Parent closes all pipe fds
    for (int i = 0; i < 2 * (cmd_count - 1); i++)
    {
        close(pipefds[i]);
    }

    // Parent waits for all children
    for (int i = 0; i < cmd_count; i++)
    {
        wait(NULL);
    }
}


int cmp(const void *a, const void *b)
{
    return strcmp(*(const char **)a, *(const char **)b); // ASCII-based lexicographic comparison
}

void reveal_from_tokens(int token_count, Token *tokens, const char *home, char *prev_cwd)
{
    int show_all = 0;
    int line_by_line = 0;
    char *dir_path = NULL;
    int non_flag_count = 0;

    for (int i = 1; i < token_count && tokens[i].type != T_END; i++)
    {
        char *val = tokens[i].value;

        if (val[0] == '-')
        {
            if (is_valid_flag(val))
            {
                // Set flags like show_all or line_by_line
                for (int j = 1; val[j]; j++)
                {
                    if (val[j] == 'a')
                        show_all = 1;
                    if (val[j] == 'l')
                        line_by_line = 1;
                }
            }
            else
            {
                // This means val is NOT a valid flag (like "-")
                if (non_flag_count == 0)
                {
                    dir_path = val; // assign '-' here!
                    non_flag_count++;
                }
                else
                {
                    printf("reveal: Invalid Syntax!\n");
                    fflush(stdout);
                    return;
                }
            }
        }
        else
        {
            // Positional argument (like ~, ., .., or directory name)
            if (non_flag_count == 0)
            {
                dir_path = val;
                non_flag_count++;
            }
            else
            {
                printf("reveal: Invalid Syntax!\n");
                fflush(stdout);
                return;
            }
        }
    }

    // Determine actual directory to reveal
    char actual_path[PATH_MAX];
    if (dir_path == NULL)
    {
        // Default to current directory
        getcwd(actual_path, sizeof(actual_path));
    }
    else if (strcmp(dir_path, "~") == 0)
    {
        strncpy(actual_path, home, sizeof(actual_path));
    }
    else if (strcmp(dir_path, ".") == 0)
    {

        getcwd(actual_path, sizeof(actual_path));
    }
    else if (strcmp(dir_path, "..") == 0)
    {
        getcwd(actual_path, sizeof(actual_path));
        strncat(actual_path, "/..", sizeof(actual_path) - strlen(actual_path) - 1);
    }
    else if (strcmp(dir_path, "-") == 0)
    {
        if (strlen(prev_cwd) == 0)
        {
            printf("No such directory!\n");
            fflush(stdout);
            return;
        }
        strncpy(actual_path, prev_cwd, sizeof(actual_path));
    }
    else
    {
        strncpy(actual_path, dir_path, sizeof(actual_path));
    }

    // Try to open the directory
    DIR *dir = opendir(actual_path);
    if (!dir)
    {
        printf("No such directory!\n");
        fflush(stdout);
        return;
    }

    // Collect entries
    struct dirent *entry;
    char **names = malloc(sizeof(char *) * 1024); // arbitrary max limit
    int count = 0;

    while ((entry = readdir(dir)) != NULL)
    {
        if (!show_all && entry->d_name[0] == '.')
            continue;

        names[count++] = strdup(entry->d_name);
    }
    closedir(dir);

    // Sort entries
    qsort(names, count, sizeof(char *), cmp);

    // Print
    for (int i = 0; i < count; i++)
    {
        printf("%s", names[i]);
        fflush(stdout);
        if (line_by_line)
        {
            printf("\n");
            fflush(stdout);
        }

        else
        {
            printf(" ");
            fflush(stdout);
        }

        free(names[i]);
    }

    if (!line_by_line && count > 0)
    {
        printf("\n");
        fflush(stdout);
    }

    free(names);
    
}

void handle_reveal_single(int count, Token *tokens, const char *home, char *prev_cwd)
{
    char *outfile = NULL;
    for (int i = 0; i < count; i++)
    {
        if (tokens[i].type == T_OUTPUT && i + 1 < count)
        {
            outfile = tokens[i + 1].value;
            break;
        }
    }

    pid_t pid = fork();
    if (pid == 0)
    {
        if (outfile)
        {
            int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0)
            {
                perror("open");
                exit(1);
            }
            dup2(fd, STDOUT_FILENO);
            close(fd);
        }
        reveal_from_tokens(count, tokens, home, prev_cwd);
        exit(0);
    }
    else
    {
        waitpid(pid, NULL, 0);
    }
}


// hd = home dir, prev_cwd = previous working dir
int hop(Token *tokens, int count, char *hd, char *prev_cwd)
{
    if (count < 2)
    {
        // Just 'hop' -> go to home
        if (chdir(hd) != 0)
        {
            perror("hop");
            return 1;
        }
        return 0;
    }

    char cwd[PATH_MAX];
    getcwd(cwd, sizeof(cwd)); // save current working dir as base
    char new_path[PATH_MAX];
    strcpy(new_path, cwd); // start from current dir

    for (int i = 1; i < count; i++)
    {
        char *comp = tokens[i].value;

        if (strcmp(comp, "~") == 0)
        {
            // Reset to home
            strcpy(new_path, hd);
        }
        else if (strcmp(comp, ".") == 0)
        {
            // No change
            continue;
        }
        
        else if (strcmp(comp, "..") == 0)
        {
            // Go up one dir
            char *last_slash = strrchr(new_path, '/');
            if (last_slash && last_slash != new_path)
            {
                *last_slash = '\0';
            }
            else
            {
                strcpy(new_path, "/");
            }
        }
        else if (strcmp(comp, "-") == 0)
        {
            if (prev_cwd[0] == '\0')
            {
                printf("hop: no previous directory\n");
                fflush(stdout);

                return 1;
            }
            strcpy(new_path, prev_cwd);
        }
        else
        {
            // Normal folder: append to current path
            strcat(new_path, "/");
            strcat(new_path, comp);
        }
        
    }

    // Attempt to cd into final path
    if (chdir(new_path) != 0)
    {
        fprintf(stderr, "No such directory!");
        fflush(stdout);

        return 1;
    }

    // Update prev_cwd
    strcpy(prev_cwd, cwd);
    return 0;
}
