#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "a3_parsing.h"  

#define MAX_TOKENS 1024


void skip_whitespace(const char *str, int *i) {
    while (isspace(str[*i])) (*i)++;
}

int is_special(char c) {
    return c == '<' || c == '>' || c == '|' || c == ';' || c == '&';
}

// parsing functions

Token current_token(Parser *p) {
    return p->tokens[p->current];
}

void advance(Parser *p) {
    if (p->current < p->token_count) p->current++;
}

int is(Parser *p, TokenType type) {
    return current_token(p).type == type;
}

int expect(Parser *p, TokenType type) {
    if (is(p, type)) {
        advance(p);
        return 1;
    }
    return 0;
}



int parse_input(Parser *p) {
    if (!expect(p, T_INPUT)) return 0;
    if (!expect(p, T_NAME)) return 0;
    return 1;
}

int parse_output(Parser *p) {
    if (is(p, T_OUTPUT) || is(p, T_APPEND)) {
        advance(p);
        if (!expect(p, T_NAME)) return 0;
        return 1;
    }
    return 0;
}

int parse_atomic(Parser *p) {
    if (!expect(p, T_NAME)) return 0;

    while (1) {
        if (is(p, T_NAME)) {
            advance(p);
        } else if (is(p, T_INPUT)) {
            advance(p);
            if (!expect(p, T_NAME)) return 0;
        } else if (is(p, T_OUTPUT) || is(p, T_APPEND)) {
            advance(p);
            if (!expect(p, T_NAME)) return 0;
        } else {
            break;
        }
    }

    return 1;
}

int parse_cmd_group(Parser *p) {
    if (!parse_atomic(p)) return 0;

    while (is(p, T_PIPE)) {
        advance(p);
        if (!parse_atomic(p)) return 0;
    }

    return 1;
}

int parse_shell_cmd(Parser *p) {
    if (!parse_cmd_group(p)) return 0;

    while (is(p, T_AND) || is(p, T_SEMI)) {
        TokenType sep = current_token(p).type;
        advance(p);

        if (is(p, T_END) && sep == T_AND) {
            return 1;
        }

        if (!parse_cmd_group(p)) return 0;
    }

    if (is(p, T_AND)) {
        advance(p);
    }

    return is(p, T_END);
}


