// command.h additions

#ifndef COMMAND_H
#define COMMAND_H

#include "execute_cmd.h"
#include "a3_parsing.h"
#include "hop.h"

int run_single_command(Token *tokens, int start, int end, int input_fd, int output_fd, char *hd, char *prev_cwd, pid_t *child_pid_out) ;
int execute_pipeline(Token *tokens, int token_count, char *hd, char *prev_cwd,char* log_file_path,char *input);
int run_command(Token *tokens, int start, int end, int input_fd, int output_fd, char *hd, char *prev_cwd, pid_t *child_pid_out,char* log_file_path) ;
 int open_input_file(const char *filename);
 int open_output_file(const char *filename, int append);

#endif
