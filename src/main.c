#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <pwd.h>
#include <sys/types.h>
#include <string.h>
#include "a3_parsing.h"
#include "hop.h"
#include "execute_cmd.h"
#include "log.h"
#include "partd.h"
#include "parte.h"

#define MAX_TOKENS 1024

#define HOST_NAME_MAX 255
#define INPUT_SIZE 4100

char log_file_path[PATH_MAX];

void initialize_log_file_path()
{
    char cwd[PATH_MAX];
    const char *home = getenv("HOME");
    snprintf(log_file_path, sizeof(log_file_path), "%s/.my_shell_log", home);
    fflush(stdout);
    
}

// replace home with tilde function starts
char *replace_home_with_tilde(char *path, char *home, int *need_to_free)
{
    size_t home_len = strlen(home);

    
    if (strncmp(path, home, home_len) == 0)

    {

        size_t rest_len = strlen(path + home_len);
        char *result = malloc(rest_len + 2); // 1 for '~', 1 for '\0'
        if (result == NULL)
        {
            perror("malloc failed");
            return NULL;
        }

        result[0] = '~';
        *need_to_free = 1;
        strcpy(result + 1, path + home_len); // Copy rest of path after home
        return result;
    }
    
    else
    {
        // Home is not a prefix
        // printf("%s\n", path);
        *need_to_free = 0;
        return path;
    }
}
// replace home with tilde function ends

// shellprompt display function starts
void shellprompt_A1(char *username, char *hostname, char *final_path)
{
    printf("<%s@%s:%s> ", username, hostname, final_path);
    fflush(stdout);
}

// shellprompt display function ends

int main()
{

    initialize_log_file_path();

    load_log(log_file_path);

    
    // to get information about the user associated with that UID.
    uid_t uid = getuid();
    struct passwd *pw = getpwuid(uid);
   
    // for shell prompt diplay
    char *username = pw->pw_name;
    char hostname[HOST_NAME_MAX + 1];
    gethostname(hostname, sizeof(hostname));
    char hd[PATH_MAX];

    getcwd(hd, sizeof(hd));


    char input[INPUT_SIZE];
    // shell running working directory
    char cwd[PATH_MAX];
    getcwd(cwd, sizeof(cwd));
    char prev_cwd[PATH_MAX] = "";
    install_signal_handlers();
    while (1)

    {
        check_background_jobs();

        // if channge of path is required, then to change in replace with tiled function
        int need_to_free = 0;
        getcwd(cwd, sizeof(cwd));
        char *final_path = replace_home_with_tilde(cwd, hd, &need_to_free);
        shellprompt_A1(username, hostname, final_path);
        if (need_to_free)
        {
            free(final_path);
            // to free the malloc'ed string; if and only if malloced - function will take care.
        }

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            printf("\n");
            fflush(stdout);

            handle_eof(); // handle Ctrl+D
        }
        // Remove newline character
        input[strcspn(input, "\n")] = '\0';

        Execute_cmd(input, hd, prev_cwd, 0, log_file_path);
    }

    return 0;
}

