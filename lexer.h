#ifndef LEXER_H
#define LEXER_H

// Lexer: the first stage of the compiler. It turns the raw source text into a
// flat array of tokens (keywords, punctuation, operators and integer literals)
// that the parser consumes. Whitespace is skipped; any character the lexer
// does not recognize is a fatal error.

// Token types. Note: the numeric values are what print_tokens() shows, so
// reordering this enum changes the debug output.
typedef enum {
    TOKEN_INT,
    TOKEN_MAIN,
    TOKEN_VOID,
    TOKEN_RETURN,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_SEMICOLON,
    TOKEN_TILDE,            // ~
    TOKEN_MINUS,            // -
    TOKEN_DECREMENT,        // -- (lexed so "--2" is rejected rather than read as -(-2))
    TOKEN_PLUS,             // +
    TOKEN_MULTIPLY,         // *
    TOKEN_DIVIDE,           // /
    TOKEN_REMAINDER,        // %
    TOKEN_NOT,              // !
    TOKEN_LOGICAL_AND,      // &&
    TOKEN_LOGICAL_OR,       // ||
    TOKEN_EQUAL,            // ==
    TOKEN_NOT_EQUAL,        // !=
    TOKEN_LESS_THAN,        // <
    TOKEN_GREATER_THAN,     // >
    TOKEN_LESS_OR_EQUAL,    // <=
    TOKEN_GREATER_OR_EQUAL, // >=
    TOKEN_NUMBER,           // integer literal, e.g. 42
    TOKEN_EOF               // end of input; always the last token
} TokenType;

// A single token. `value` is a heap-allocated copy of the token's text
// (e.g. "42", "return", "("), or NULL for TOKEN_EOF.
typedef struct {
    TokenType type;
    char *value;
} Token;

// Read one token starting at *input and advance *input past it. Leading
// whitespace is skipped. Returns a TOKEN_EOF token at the end of the string.
// Exits the program on an unrecognized character.
Token* lex(char **input);

// Tokenize a whole NUL-terminated source string. Returns a heap-allocated
// array of tokens ending with TOKEN_EOF and stores its length (including the
// EOF token) in *token_count. Release it with free_tokens().
Token** tokenize(char *source, int *token_count);

// Print every token's numeric type and text to stdout (for debugging).
void print_tokens(Token **tokens, int count);

// Free each token, its text, and the array itself.
void free_tokens(Token **tokens, int count);

#endif // LEXER_H
