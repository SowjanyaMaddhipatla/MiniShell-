#ifndef A3_PARSING_H
#define A3_PARSING_H

#include <sys/types.h>

#define MAX_LEN 256
#define INPUT_SIZE 4100

//  globals 
extern pid_t foreground_pid;
extern int global_job_counter;
extern struct BackgroundJob *bg_jobs_head;

// JobState enum
typedef enum {
    RUNNING,
    STOPPED
} JobState;

// BackgroundJob struct
typedef struct BackgroundJob {
    int job_number;
    pid_t pid;
    char command[INPUT_SIZE];
    JobState state;  // Add state
    struct BackgroundJob *next;
} BackgroundJob;

// Token Types enum
typedef enum {
    T_NAME,
    T_PIPE,
    T_AND,
    T_SEMI,
    T_INPUT,
    T_OUTPUT,
    T_APPEND,
    T_END,
    T_INVALID
} TokenType;

// Token struct
typedef struct {
    TokenType type;
    char value[MAX_LEN];
} Token;

// Parser struct
typedef struct {
    Token *tokens;
    int token_count;
    int current;
} Parser;

// Function Declarations

// Tokenizer
int tokenize(const char *input, Token *tokens);

// Parser helpers
Token current_token(Parser *p);
void advance(Parser *p);
int is(Parser *p, TokenType type);
int expect(Parser *p, TokenType type);

// Grammar rules
int parse_input(Parser *p);
int parse_output(Parser *p);
int parse_atomic(Parser *p);
int parse_cmd_group(Parser *p);
int parse_shell_cmd(Parser *p);

#endif // A3_PARSING_H
