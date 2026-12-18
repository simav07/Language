#ifndef TOKENS_H
#define TOKENS_H

#include "../tree/tree.h"

struct NameTable;

enum LexerState {
    WAIT_ALL,

    READ_NUMBER,
    READ_IDENTIFIER,
    READ_OPERATOR,
    READ_SEPARATOR,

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
    // struct buffer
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
    {"if",     KW_IF},
    {"while",  KW_WHILE},
    {"for",    KW_FOR},
    {"var",    KW_VAR},
    {"else",   KW_ELSE},
    {"func",   KW_FUNC},
    {"return", KW_RETURN},
    {"print",  KW_PRINT},
};

const size_t KEYWORDS_SIZE = sizeof(KEYWORDS) / sizeof(Keyword);

// ----------------------------------------------------------------------------
// SEPARATORS
// ----------------------------------------------------------------------------

struct Separator {
    const char symbol;
    SeparatorTypes type;
};

const Separator SEPARATORS[] = {
    {'(', SEP_LPAREN},
    {')', SEP_RPAREN},
    {';', SEP_SEMICOLON},
    {'{', SEP_LBRACE},
    {'}', SEP_RBRACE},
    {',', SEP_COMMA},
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
    {"=",      OP_ASSIGN},
    {"ln",     OP_LN},
    {"+",      OP_ADD},
    {"-",      OP_SUB},
    {"*",      OP_MUL},  
    {"/",      OP_DIV},
    {"^",      OP_DEG},
    // TODO:its not operator
    {"sin",    OP_SIN},
    {"cos",    OP_COS},
    {"tg",     OP_TG},
    {"ctg",    OP_CTG},
    {"arcsin", OP_ARCSIN},
    {"arccos", OP_ARCCOS}, 
    {"arctg",  OP_ARCTG},
    {"exp",    OP_EXP},
    {">",      OP_GT},
    {"<",      OP_LT},
};

const size_t OPERATORS_SIZE = sizeof(OPERATORS) / sizeof(Operator);

#endif
