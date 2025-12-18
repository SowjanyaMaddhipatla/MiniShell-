#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "a3_parsing.h"




static void skip_whitespace(const char *str, int *i)
{
    while (isspace(str[*i]))
        (*i)++;
}

static int is_special(char c)
{
    return c == '<' || c == '>' || c == '|' || c == ';' || c == '&';
}

int tokenize(const char *input, Token *tokens)
{
    int i = 0;
    int count = 0;

    while (input[i] != '\0')
    {
        skip_whitespace(input, &i);
        if (input[i] == '\0')
            break;

        Token token;
        
       
        // Because your NAME regex disallows spaces

        // Handle >>
        if (input[i] == '>' && input[i + 1] == '>')
        {
            token.type = T_APPEND;
            strcpy(token.value, ">>");
            i += 2;
        }
        // Handle >
        else if (input[i] == '>')
        {
            token.type = T_OUTPUT;
            strcpy(token.value, ">");
            i++;
        }
        // Handle <
        else if (input[i] == '<')
        {
            token.type = T_INPUT;
            strcpy(token.value, "<");
            i++;
        }
        // Handle |
        else if (input[i] == '|')
        {
            token.type = T_PIPE;
            strcpy(token.value, "|");
            i++;
        }
        // Handle &
        else if (input[i] == '&')
        {
            token.type = T_AND;
            strcpy(token.value, "&");
            i++;
        }
        // Handle ;
        else if (input[i] == ';')
        {
            token.type = T_SEMI;
            strcpy(token.value, ";");
            i++;
        }
        // Handle normal word (strictly no spaces allowed inside)
        else if (!is_special(input[i]))
        {
            int j = 0;
            char name[MAX_LEN];
            while (input[i] != '\0' && !isspace(input[i]) && !is_special(input[i]) && j < MAX_LEN - 1)
            {
                name[j++] = input[i++];
            }
            name[j] = '\0';
            token.type = T_NAME;
            strcpy(token.value, name);
        }
        // Handle unknown character
        else
        {
            token.type = T_INVALID;
            token.value[0] = input[i];
            token.value[1] = '\0';
            i++;
        }

        tokens[count++] = token;
    }

    tokens[count++] = (Token){T_END, ""}; // End-of-input marker

    return count;
}
