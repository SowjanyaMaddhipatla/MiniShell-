#ifndef PARTE_H
#define PARTE_H
#include <stdio.h>
#include "partd.h" 
#include "a3_parsing.h"
#include <sys/types.h>



// Declare functions, no definitions
void install_signal_handlers();
void sigint_handler(int sig);
void sigtstp_handler(int sig);
void handle_eof();
void add_background_job(int job_number, pid_t pid, const char *command, JobState state);
void remove_background_job(pid_t pid);
void check_background_jobs();
void print_activities();

void fg_command(int argc, char **argv);
void bg_command(int argc, char **argv);
void ping_command(int argc, char **argv);

#endif
