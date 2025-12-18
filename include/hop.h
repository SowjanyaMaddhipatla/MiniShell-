#include "a3_parsing.h"
#ifndef HOP_H
#define HOP_H


int hop(Token *tokens, int token_count, char *actual_hd, char *prev) ;
int cmp(const void *a, const void *b);
void reveal_from_tokens(int token_count, Token *tokens, const char *home, char *prev_cwd);
void handle_reveal_pipeline(int count, Token *tokens, const char *home,char *prev_cwd);

#endif // HOP_H