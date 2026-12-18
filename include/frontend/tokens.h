#ifndef TOKENS_H
#define TOKENS_H

#include "../tree/tree.h"

struct NameTable;

enum LexerState {
    WAIT_ALL,

    READ_NUMBER,
    READ_IDENTIFIER,

    STATE_END,
    STATE_ERROR,
};

struct Token {
    treeNode_t * node;
    size_t position;
    const treeNode_t * statement;
    const treeNode_t * statement_end;
};

struct Comment {
    char * text;
    size_t position;
    size_t next_token;
    const treeNode_t * node;
};

struct Tokenizer {

    const char ** buffer;
    size_t cursor;
    size_t max_size;
    
    NameTable * table;
    
    LexerState state;
    
    Token * tokens;
    size_t token_size;
    size_t token_capacity;

    Comment * comments;
    size_t comment_size;
    size_t comment_capacity;
};

// ----------------------------------------------------------------------------
// KEYWORDS
// ----------------------------------------------------------------------------

struct Keyword {
    const char * name;
    KeyTypes type;
};

const Keyword KEYWORDS[] = {
    {"revelio",    KW_IF},
    {"timeturner", KW_WHILE},
    {"priori",     KW_FOR},
    {"accio",      KW_VAR},
    {"confundo",   KW_ELSE},
    {"spell",      KW_FUNC},
    {"portus",     KW_RETURN},
    {"sonorus",    KW_PRINT},
    {"Imputus",    KW_INPUT},
};

const size_t KEYWORDS_SIZE = sizeof(KEYWORDS) / sizeof(Keyword);

// ----------------------------------------------------------------------------
// SEPARATORS
// ----------------------------------------------------------------------------

struct Separator {
    const char * name;
    const char symbol;
    SeparatorTypes type;
};

const Separator SEPARATORS[] = {
    {"(",           '(', SEP_LPAREN},
    {")",           ')', SEP_RPAREN},
    {"!",           ';', SEP_SEMICOLON},
    {"alohomora",   '{', SEP_LBRACE},
    {"colloportus", '}', SEP_RBRACE},
    {",",           ',', SEP_COMMA},
};

const size_t SEPARATORS_SIZE = sizeof(SEPARATORS) / sizeof(Separator);

// ----------------------------------------------------------------------------
// Operators
// ----------------------------------------------------------------------------

struct Operator {
    const char * name;
    operValue_t operation;
};

const Operator OPERATORS[] = {
    {"imperio", OP_ASSIGN},
    {"Radix",   OP_SQRT},
    {"ln",     OP_LN},
    {"+",      OP_ADD},
    {"-",      OP_SUB},
    {"*",      OP_MUL},  
    {"/",      OP_DIV},
    {"^",      OP_DEG},
    {">",      OP_GT},
    {"<",      OP_LT},
};

const size_t OPERATORS_SIZE = sizeof(OPERATORS) / sizeof(Operator);

#endif
