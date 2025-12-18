#ifndef PARTD_H
#define PARTD_H

#include "a3_parsing.h"
#include "parte.h"



void execute_sequential_background(Token *tokens, int token_count, char *hd, char *prev_cwd, char *log_file_path,char* input);

void init_background_jobs();

void check_background_jobs();
#endif
