#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

// Lexer implementation. lex() reads one token at a time by looking at the
// current character; tokenize() calls it repeatedly to build the token array.

// Read one token and advance *input past it (see lexer.h)
Token* lex(char **input) {
    // Skip whitespace
    while (**input && isspace(**input)) {
        (*input)++;
    }
    
    // Check for end of input
    if (**input == '\0') {
        Token *token = malloc(sizeof(Token));
        token->type = TOKEN_EOF;
        token->value = NULL;
        return token;
    }
    
    Token *token = malloc(sizeof(Token));
    
    // Single character tokens
    if (**input == '(') {
        token->type = TOKEN_LPAREN;
        token->value = strdup("(");
        (*input)++;
        return token;
    }
    if (**input == ')') {
        token->type = TOKEN_RPAREN;
        token->value = strdup(")");
        (*input)++;
        return token;
    }
    if (**input == '{') {
        token->type = TOKEN_LBRACE;
        token->value = strdup("{");
        (*input)++;
        return token;
    }
    if (**input == '}') {
        token->type = TOKEN_RBRACE;
        token->value = strdup("}");
        (*input)++;
        return token;
    }
    if (**input == ';') {
        token->type = TOKEN_SEMICOLON;
        token->value = strdup(";");
        (*input)++;
        return token;
    }
    if (**input == '~') {
        token->type = TOKEN_TILDE;
        token->value = strdup("~");
        (*input)++;
        return token;
    }
    if (**input == '-') {
        // "--" is a single decrement token (as in C), never two '-' tokens
        if ((*input)[1] == '-') {
            token->type = TOKEN_DECREMENT;
            token->value = strdup("--");
            (*input) += 2;
            return token;
        }
        token->type = TOKEN_MINUS;
        token->value = strdup("-");
        (*input)++;
        return token;
    }
    if (**input == '+') {
        token->type = TOKEN_PLUS;
        token->value = strdup("+");
        (*input)++;
        return token;
    }
    if (**input == '*') {
        token->type = TOKEN_MULTIPLY;
        token->value = strdup("*");
        (*input)++;
        return token;
    }
    if (**input == '/') {
        token->type = TOKEN_DIVIDE;
        token->value = strdup("/");
        (*input)++;
        return token;
    }
    if (**input == '%') {
        token->type = TOKEN_REMAINDER;
        token->value = strdup("%");
        (*input)++;
        return token;
    }

    // Logical and relational operators. The longest match wins ("!=" is one
    // token, not '!' then '='). '&', '|' and '=' only count in pairs; a lone
    // one (bitwise and/or, assignment) is not supported yet and falls through
    // to the unrecognized-character error below.
    if (**input == '!') {
        if ((*input)[1] == '=') {
            token->type = TOKEN_NOT_EQUAL;
            token->value = strdup("!=");
            (*input) += 2;
            return token;
        }
        token->type = TOKEN_NOT;
        token->value = strdup("!");
        (*input)++;
        return token;
    }
    if (**input == '&' && (*input)[1] == '&') {
        token->type = TOKEN_LOGICAL_AND;
        token->value = strdup("&&");
        (*input) += 2;
        return token;
    }
    if (**input == '|' && (*input)[1] == '|') {
        token->type = TOKEN_LOGICAL_OR;
        token->value = strdup("||");
        (*input) += 2;
        return token;
    }
    if (**input == '=' && (*input)[1] == '=') {
        token->type = TOKEN_EQUAL;
        token->value = strdup("==");
        (*input) += 2;
        return token;
    }
    if (**input == '<') {
        if ((*input)[1] == '=') {
            token->type = TOKEN_LESS_OR_EQUAL;
            token->value = strdup("<=");
            (*input) += 2;
            return token;
        }
        token->type = TOKEN_LESS_THAN;
        token->value = strdup("<");
        (*input)++;
        return token;
    }
    if (**input == '>') {
        if ((*input)[1] == '=') {
            token->type = TOKEN_GREATER_OR_EQUAL;
            token->value = strdup(">=");
            (*input) += 2;
            return token;
        }
        token->type = TOKEN_GREATER_THAN;
        token->value = strdup(">");
        (*input)++;
        return token;
    }
    
    // Numbers: a run of decimal digits
    // NOTE: literals longer than 255 digits overflow `buffer`.
    if (isdigit(**input)) {
        int start = 0;
        char buffer[256];
        while (isdigit(**input)) {
            buffer[start++] = **input;
            (*input)++;
        }
        buffer[start] = '\0';
        token->type = TOKEN_NUMBER;
        token->value = strdup(buffer);
        return token;
    }
    
    // Keywords: a run of letters, matched against the known keywords
    // NOTE: a word that is not a keyword (an identifier) leaves token->type
    // unset, because identifiers are not supported yet.
    if (isalpha(**input)) {
        int start = 0;
        char buffer[256];
        while (isalpha(**input)) {
            buffer[start++] = **input;
            (*input)++;
        }
        buffer[start] = '\0';
        
        // Check keywords
        if (strcmp(buffer, "int") == 0) {
            token->type = TOKEN_INT;
        } else if (strcmp(buffer, "main") == 0) {
            token->type = TOKEN_MAIN;
        } else if (strcmp(buffer, "void") == 0) {
            token->type = TOKEN_VOID;
        } else if (strcmp(buffer, "return") == 0) {
            token->type = TOKEN_RETURN;
        }
        token->value = strdup(buffer);
        return token;
    }
    
    // If we get here, unrecognized character
    fprintf(stderr, "Error: unrecognized character '%c'\n", **input);
    exit(1);
}

// Tokenize the entire source into a growable array ending with TOKEN_EOF
Token** tokenize(char *source, int *token_count) {
    char *input = source;
    Token *token;
    int count = 0;
    int capacity = 100;
    Token **tokens = malloc(sizeof(Token*) * capacity);
    
    while (1) {
        token = lex(&input);
        tokens[count++] = token;
        
        if (token->type == TOKEN_EOF) {
            break;
        }
        
        // Grow the array before the next lex() call needs a free slot
        if (count >= capacity) {
            capacity *= 2;
            tokens = realloc(tokens, sizeof(Token*) * capacity);
        }
    }
    
    *token_count = count;
    return tokens;
}

// Helper function to print tokens (for debugging)
void print_tokens(Token **tokens, int count) {
    printf("=== Tokens ===\n");
    for (int i = 0; i < count; i++) {
        printf("Token: type=%d, value='%s'\n", 
               tokens[i]->type, 
               tokens[i]->value ? tokens[i]->value : "NULL");
    }
}

// Helper function to free tokens
void free_tokens(Token **tokens, int count) {
    for (int i = 0; i < count; i++) {
        if (tokens[i]->value) {
            free(tokens[i]->value);
        }
        free(tokens[i]);
    }
    free(tokens);
}
