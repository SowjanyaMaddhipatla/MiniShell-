#include "a3_parsing.h"
#include "hop.h"

#include "log.h"
#include "commands.h"
#include "partd.h"
#include "parte.h"
#ifndef EXECUTE_CMD_H
#define EXECUTE_CMD_H

void Execute_cmd(char *input, char *hd, char *prev_cwd, int from_log, char* log_file_path);


#endif 