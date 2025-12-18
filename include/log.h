#ifndef LOG_H
#define LOG_H
#include "a3_parsing.h"

char *normalize_command(const char *input);
void load_log(char* log_file_path);
void append_log(const char *cmd, char* log_file_path);
void handle_log_command(int token_count, Token *tokens,char* hd,char* prev_cwd,char* log_file_path);
void log_execute(int index,char* hd,char* prev_cwd,char* log_file_path);


#endif
