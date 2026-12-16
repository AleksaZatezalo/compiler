#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

// Recursive-descent parser: each parse_* function below handles one grammar
// rule from parser.h, consuming tokens and returning the AST node it built.

// Global token list and current position (set by parse_program)
Token **tokens;
int current_token = 0;

// ===== PARSER FUNCTIONS =====

// Get current token without consuming it
Token* peek_token() {
    return tokens[current_token];
}

// Get current token and advance to next
Token* next_token() {
    return tokens[current_token++];
}

// Verify current token type and consume it
void expect_token(TokenType type) {
    Token *token = peek_token();
    if (token->type != type) {
        fprintf(stderr, "Parse error: expected token type %d, got %d\n", type, token->type);
        exit(1);
    }
    next_token();
}

// Create a new AST node
ASTNode* create_node(NodeType type) {
    ASTNode *node = malloc(sizeof(ASTNode));
    node->type = type;
    return node;
}

// Binary operators: the token that spells each one, the AST operator it becomes,
// and its precedence (a higher number binds tighter)
typedef struct {
    TokenType token;
    BinaryOperator op;
    int precedence;
} BinaryOpInfo;

static const BinaryOpInfo binary_ops[] = {
    { TOKEN_MULTIPLY,         BINARY_MULTIPLY,         50 },
    { TOKEN_DIVIDE,           BINARY_DIVIDE,           50 },
    { TOKEN_REMAINDER,        BINARY_REMAINDER,        50 },
    { TOKEN_PLUS,             BINARY_ADD,              45 },
    { TOKEN_MINUS,            BINARY_SUBTRACT,         45 },
    { TOKEN_LESS_THAN,        BINARY_LESS_THAN,        35 },
    { TOKEN_LESS_OR_EQUAL,    BINARY_LESS_OR_EQUAL,    35 },
    { TOKEN_GREATER_THAN,     BINARY_GREATER_THAN,     35 },
    { TOKEN_GREATER_OR_EQUAL, BINARY_GREATER_OR_EQUAL, 35 },
    { TOKEN_EQUAL,            BINARY_EQUAL,            30 },
    { TOKEN_NOT_EQUAL,        BINARY_NOT_EQUAL,        30 },
    { TOKEN_LOGICAL_AND,      BINARY_LOGICAL_AND,      10 },
    { TOKEN_LOGICAL_OR,       BINARY_LOGICAL_OR,        5 },
};

// Look up a token in binary_ops. Returns NULL if it is not a binary operator.
static const BinaryOpInfo* find_binary_op(TokenType type) {
    for (size_t i = 0; i < sizeof(binary_ops) / sizeof(binary_ops[0]); i++) {
        if (binary_ops[i].token == type) {
            return &binary_ops[i];
        }
    }
    return NULL;
}

// Defined below; a parenthesized factor contains a whole expression.
ASTNode* parse_expression(int min_precedence);

// Parse factor: an integer literal, a unary operator applied to a factor, or a
// parenthesized expression
//   <factor> ::= <int> | <unop> <factor> | "(" <exp> ")"
// The recursion is what lets unary operators nest, e.g. ~-2 is ~(-(2)). A factor
// contains a binary operator only inside parentheses, which is why unary
// operators bind tighter: -2 * 3 is (-2) * 3. Inside parentheses the expression
// starts over at the lowest precedence, so (1 + 2) * 3 adds first. The
// parentheses leave no node in the tree; they only decide how it is grouped.
ASTNode* parse_factor() {
    Token *token = next_token();
    
    if (token->type == TOKEN_NUMBER) {
        ASTNode *node = create_node(NODE_EXPRESSION_INT);
        node->int_expr.value = atoi(token->value);
        return node;
    }
    
    if (token->type == TOKEN_TILDE || token->type == TOKEN_MINUS || token->type == TOKEN_NOT) {
        ASTNode *node = create_node(NODE_EXPRESSION_UNARY);
        if (token->type == TOKEN_TILDE) {
            node->unary_expr.op = UNARY_COMPLEMENT;
        } else if (token->type == TOKEN_MINUS) {
            node->unary_expr.op = UNARY_NEGATE;
        } else {
            node->unary_expr.op = UNARY_NOT;
        }
        node->unary_expr.operand = parse_factor();
        return node;
    }
    
    if (token->type == TOKEN_LPAREN) {
        ASTNode *inner = parse_expression(0);
        expect_token(TOKEN_RPAREN);
        return inner;
    }

    fprintf(stderr, "Parse error: expected number, unary operator or '(' in expression\n");
    exit(1);
}

// Parse expression, including binary operators, using precedence climbing
//   <exp> ::= <factor> | <exp> <binop> <exp>
// Parse one factor, then keep absorbing binary operators whose precedence is at
// least min_precedence. Each operator's right operand is parsed with a minimum
// one higher than the operator's own. So an operator of the same precedence is
// left for this loop to pick up (left-associative: 1 - 2 - 3 is (1 - 2) - 3),
// while a tighter one is absorbed into the right operand (1 + 2 * 3 is
// 1 + (2 * 3)). Pass 0 to accept every binary operator.
ASTNode* parse_expression(int min_precedence) {
    ASTNode *left = parse_factor();

    const BinaryOpInfo *info = find_binary_op(peek_token()->type);
    while (info && info->precedence >= min_precedence) {
        next_token();
        ASTNode *right = parse_expression(info->precedence + 1);

        ASTNode *node = create_node(NODE_EXPRESSION_BINARY);
        node->binary_expr.op = info->op;
        node->binary_expr.left = left;
        node->binary_expr.right = right;
        left = node;

        info = find_binary_op(peek_token()->type);
    }

    return left;
}

// Parse statement: currently just return statements
//   <statement> ::= "return" <exp> ";"
ASTNode* parse_statement() {
    expect_token(TOKEN_RETURN);
    
    ASTNode *node = create_node(NODE_STATEMENT_RETURN);
    node->return_stmt.expression = parse_expression(0);
    
    expect_token(TOKEN_SEMICOLON);
    
    return node;
}

// Parse function: int main(void) { statement }
ASTNode* parse_function() {
    expect_token(TOKEN_INT);
    expect_token(TOKEN_MAIN);
    expect_token(TOKEN_LPAREN);
    expect_token(TOKEN_VOID);
    expect_token(TOKEN_RPAREN);
    expect_token(TOKEN_LBRACE);
    
    ASTNode *node = create_node(NODE_FUNCTION);
    node->function.name = strdup("main");
    node->function.body = parse_statement();
    
    expect_token(TOKEN_RBRACE);
    
    return node;
}

// Parse program: currently just one function, followed by end of input
//   <program> ::= <function> EOF
ASTNode* parse_program(Token **token_array) {
    tokens = token_array;
    current_token = 0;
    
    ASTNode *node = create_node(NODE_PROGRAM);
    node->program.function = parse_function();
    
    expect_token(TOKEN_EOF);
    
    return node;
}

// ===== AST MEMORY MANAGEMENT =====

// Free children first, then the node itself (post-order)
void free_ast(ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case NODE_PROGRAM:
            free_ast(node->program.function);
            break;
            
        case NODE_FUNCTION:
            if (node->function.name) {
                free(node->function.name);
            }
            free_ast(node->function.body);
            break;
            
        case NODE_STATEMENT_RETURN:
            free_ast(node->return_stmt.expression);
            break;
            
        case NODE_EXPRESSION_INT:
            // No dynamic memory to free
            break;
            
        case NODE_EXPRESSION_UNARY:
            free_ast(node->unary_expr.operand);
            break;

        case NODE_EXPRESSION_BINARY:
            free_ast(node->binary_expr.left);
            free_ast(node->binary_expr.right);
            break;
    }
    
    free(node);
}

// ===== AST PRINTING (for debugging) =====

// The name and symbol of a binary operator, as print_ast shows it
static const char* binary_operator_label(BinaryOperator op) {
    switch (op) {
        case BINARY_ADD:              return "Add (+)";
        case BINARY_SUBTRACT:         return "Subtract (-)";
        case BINARY_MULTIPLY:         return "Multiply (*)";
        case BINARY_DIVIDE:           return "Divide (/)";
        case BINARY_REMAINDER:        return "Remainder (%)";
        case BINARY_LESS_THAN:        return "Less Than (<)";
        case BINARY_LESS_OR_EQUAL:    return "Less Or Equal (<=)";
        case BINARY_GREATER_THAN:     return "Greater Than (>)";
        case BINARY_GREATER_OR_EQUAL: return "Greater Or Equal (>=)";
        case BINARY_EQUAL:            return "Equal (==)";
        case BINARY_NOT_EQUAL:        return "Not Equal (!=)";
        case BINARY_LOGICAL_AND:      return "Logical And (&&)";
        case BINARY_LOGICAL_OR:       return "Logical Or (||)";
    }

    return "?";
}

// Print this node on its own line, then its children one level deeper
void print_ast(ASTNode *node, int indent) {
    if (!node) return;
    
    for (int i = 0; i < indent; i++) printf("  ");
    
    switch (node->type) {
        case NODE_PROGRAM:
            printf("Program\n");
            print_ast(node->program.function, indent + 1);
            break;
            
        case NODE_FUNCTION:
            printf("Function: %s\n", node->function.name);
            print_ast(node->function.body, indent + 1);
            break;
            
        case NODE_STATEMENT_RETURN:
            printf("Return Statement\n");
            print_ast(node->return_stmt.expression, indent + 1);
            break;
            
        case NODE_EXPRESSION_INT:
            printf("Int Literal: %d\n", node->int_expr.value);
            break;
            
        case NODE_EXPRESSION_UNARY:
            switch (node->unary_expr.op) {
                case UNARY_COMPLEMENT:
                    printf("Unary Operator: Complement (~)\n");
                    break;
                case UNARY_NEGATE:
                    printf("Unary Operator: Negate (-)\n");
                    break;
                case UNARY_NOT:
                    printf("Unary Operator: Not (!)\n");
                    break;
            }
            print_ast(node->unary_expr.operand, indent + 1);
            break;

        case NODE_EXPRESSION_BINARY:
            printf("Binary Operator: %s\n", binary_operator_label(node->binary_expr.op));
            print_ast(node->binary_expr.left, indent + 1);
            print_ast(node->binary_expr.right, indent + 1);
            break;
    }
}

// ===== MAIN (for testing parser standalone) =====
// Built only by `make parser` (which defines PARSER_STANDALONE). Prints the
// tokens and the AST for a source file without generating any code.

#ifdef PARSER_STANDALONE
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source.c>\n", argv[0]);
        return 1;
    }
    
    // Read the source file
    FILE *file = fopen(argv[1], "r");
    if (!file) {
        fprintf(stderr, "Error: cannot open file %s\n", argv[1]);
        return 1;
    }
    
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *source = malloc(length + 1);
    fread(source, 1, length, file);
    source[length] = '\0';
    fclose(file);
    
    // Tokenize the source
    int token_count = 0;
    Token **tokens = tokenize(source, &token_count);
    
    // Print tokens (for debugging)
    print_tokens(tokens, token_count);
    
    // Parse the tokens
    printf("\n=== AST ===\n");
    ASTNode *ast = parse_program(tokens);
    print_ast(ast, 0);
    
    // Cleanup
    free_ast(ast);
    free_tokens(tokens, token_count);
    free(source);
    
    return 0;
}
#endif
