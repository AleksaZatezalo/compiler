#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

// Parser: the second stage of the compiler. It checks that the tokens form a
// valid program and builds an Abstract Syntax Tree (AST) from them, using
// recursive descent (one function per grammar rule) and, for binary operators,
// precedence climbing. Grammar supported so far:
//
//   <program>    ::= <function> EOF
//   <function>   ::= "int" "main" "(" "void" ")" "{" <statement> "}"
//   <statement>  ::= "return" <exp> ";"
//   <exp>        ::= <factor> | <exp> <binop> <exp>
//   <factor>     ::= <int> | <unop> <factor> | "(" <exp> ")"
//   <unop>       ::= "~" | "-" | "!"
//   <binop>      ::= "*" | "/" | "%" | "+" | "-" | "<" | "<=" | ">" | ">="
//                  | "==" | "!=" | "&&" | "||"
//
// <exp> is ambiguous on its own. These precedences resolve it (a higher number
// binds tighter), and every binary operator is left-associative, so 1 - 2 - 3
// is (1 - 2) - 3 and 1 + 2 * 3 is 1 + (2 * 3):
//
//   50   *  /  %
//   45   +  -
//   35   <  <=  >  >=
//   30   ==  !=
//   10   &&
//    5   ||
//
// Unary operators are part of <factor>, so they bind tighter than every binary
// operator: -2 * 3 is (-2) * 3. Parentheses are part of <factor> too: inside
// them an expression starts over at the lowest precedence, so (1 + 2) * 3 adds
// first. They leave no node in the tree, only the grouping they force.
//
// Any syntax error prints a message and exits the program.

// AST Node Types
typedef enum {
    NODE_PROGRAM,
    NODE_FUNCTION,
    NODE_STATEMENT_RETURN,
    NODE_EXPRESSION_INT,
    NODE_EXPRESSION_UNARY,
    NODE_EXPRESSION_BINARY
} NodeType;

// Unary operators
typedef enum {
    UNARY_COMPLEMENT,   // ~
    UNARY_NEGATE,       // -
    UNARY_NOT           // !
} UnaryOperator;

// Binary operators
typedef enum {
    BINARY_ADD,                 // +
    BINARY_SUBTRACT,            // -
    BINARY_MULTIPLY,            // *
    BINARY_DIVIDE,              // /
    BINARY_REMAINDER,           // %
    BINARY_LESS_THAN,           // <
    BINARY_LESS_OR_EQUAL,       // <=
    BINARY_GREATER_THAN,        // >
    BINARY_GREATER_OR_EQUAL,    // >=
    BINARY_EQUAL,               // ==
    BINARY_NOT_EQUAL,           // !=
    BINARY_LOGICAL_AND,         // &&
    BINARY_LOGICAL_OR           // ||
} BinaryOperator;

// Forward declaration
typedef struct ASTNode ASTNode;

// AST node. `type` says which member of the union is in use; for example a
// NODE_EXPRESSION_UNARY node uses `unary_expr`. Child nodes are owned by their
// parent, so free_ast() on the root frees the whole tree.
struct ASTNode {
    NodeType type;
    union {
        // Program node
        struct {
            ASTNode *function;
        } program;
        
        // Function node
        struct {
            char *name;
            ASTNode *body;
        } function;
        
        // Return statement node
        struct {
            ASTNode *expression;
        } return_stmt;
        
        // Integer expression node
        struct {
            int value;
        } int_expr;
        
        // Unary expression node (e.g. ~2)
        struct {
            UnaryOperator op;
            ASTNode *operand;
        } unary_expr;

        // Binary expression node (e.g. 1 + 2). `left` and `right` are the
        // operands in source order.
        struct {
            BinaryOperator op;
            ASTNode *left;
            ASTNode *right;
        } binary_expr;
    };
};

// Parse a TOKEN_EOF-terminated token array (from tokenize()) into an AST
// rooted at a NODE_PROGRAM node. The tokens are not modified or freed.
// Exits the program on a syntax error.
ASTNode* parse_program(Token **tokens);

// Print the tree to stdout, two spaces of indentation per level (for debugging).
void print_ast(ASTNode *node, int indent);

// Recursively free a node and all of its children. Accepts NULL.
void free_ast(ASTNode *node);

#endif // PARSER_H
