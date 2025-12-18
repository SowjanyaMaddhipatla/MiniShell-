#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <pwd.h>
#include <sys/types.h>
#include <string.h>
#include "log.h"
#include <ctype.h>
#include "a3_parsing.h"
#include "execute_cmd.h"

#define MAX_LOG_SIZE 15
#define MAX_CMD_LEN 4096





static char *log_list[INPUT_SIZE];
static int log_count = 0;



char *normalize_command(const char *input) {
    if (!input) return NULL;
     char *result = malloc(strlen(input) + 1); // same size or smaller
    if (!result) return NULL;

    int i = 0, j = 0;
    int in_space = 1;

    // Skip leading spaces
    while (isspace(input[i])) i++;

    for (; input[i] != '\0'; i++) {
        if (isspace(input[i])) {
            if (!in_space) {
                result[j++] = ' ';
                in_space = 1;
            }
        } else {
            result[j++] = input[i];
            in_space = 0;
        }
    }

    // Remove trailing space
    if (j > 0 && result[j - 1] == ' ')
        j--;

    result[j] = '\0';
    return result;
}



void load_log(char* log_file_path) {
    // Free previously loaded logs first
    for (int i = 0; i < log_count; i++) {
        free(log_list[i]);
        log_list[i] = NULL;
    }
    log_count = 0;
    

    FILE *fp = fopen(log_file_path, "r");
    if (!fp) return;

    char line[INPUT_SIZE];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0'; // Remove newline
        if (log_count < MAX_LOG_SIZE) {
            log_list[log_count++] = strdup(line);
        }
    }
    fclose(fp);
}
void append_log(const char *cmd, char* log_file_path) {
    if (!cmd) return;

    char *normalized_new = normalize_command(cmd);
    if (!normalized_new) return;

    if (log_count > 0) {
        char *normalized_last = normalize_command(log_list[log_count - 1]);
        if (!normalized_last) {
            free(normalized_new);
            return;
        }

        // Check if exact strings are equal OR normalized strings are equal
        if (strcmp(log_list[log_count - 1], cmd) == 0 || strcmp(normalized_last, normalized_new) == 0) {
            free(normalized_new);
            free(normalized_last);
            return;  // duplicate command, skip storing
        }

        free(normalized_last);
    }

    // Remove oldest if full
    if (log_count == MAX_LOG_SIZE) {
        free(log_list[0]);
        for (int i = 1; i < MAX_LOG_SIZE; i++) {
            log_list[i - 1] = log_list[i];
        }
        log_list[MAX_LOG_SIZE - 1] = NULL;
        log_count--;
    }

    // Store the original command exactly as is
    log_list[log_count++] = strdup(cmd);

    free(normalized_new);

    // Write all logs to file
    FILE *fp = fopen(log_file_path, "w");
    if (!fp) {
        perror("append_log: fopen");
        return;
    }
    for (int i = 0; i < log_count; i++) {
        fprintf(fp, "%s\n", log_list[i]);
        fflush(stdout);

    }
    fclose(fp);
}


void log_print() {
    if (log_count == 0) {
        printf("Log is empty.\n");
        fflush(stdout);

        return;
    }
    for (int i = 0; i < log_count; i++) {
        if (log_list[i]) {
            printf("%s\n",log_list[i]);
            fflush(stdout);

        }
    }
}

void log_purge(char* log_file_path) {
    for (int i = 0; i < log_count; i++)
        free(log_list[i]);
    log_count = 0;
 
    FILE *fp = fopen(log_file_path, "w");
    if (fp) fclose(fp);  // just truncate
}

void log_execute(int index, char* hd, char* prev_cwd, char* log_file_path) {
    if (index < 1 || index > log_count) {
        printf("Invalid index!\n");
        fflush(stdout);

        return;
    }

    char *cmd = log_list[log_count - index];
    
    Execute_cmd(cmd, hd, prev_cwd, 1,log_file_path);
}

void handle_log_command(int token_count, Token *tokens,char* hd,char* prev_cwd,char* log_file_path) {
    if (token_count == 2) {
        // Just "log"
        log_print();
    } 
    else if (token_count == 3 && strcmp(tokens[1].value, "purge") == 0) {
        log_purge(log_file_path);
    } 
    else if (token_count == 4 && strcmp(tokens[1].value, "execute") == 0) {
        int idx = atoi(tokens[2].value);
        log_execute(idx,hd,prev_cwd,log_file_path);
    } 
    else {
        printf("Command not found!\n");
        fflush(stdout);

    }
}