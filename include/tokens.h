#ifndef TOKENS_H
#define TOKENS_H

struct Token {
    treeNode_t * node;
    size_t position;
};

struct Tokenizer {
    const char ** buffer;
    size_t cursor;
    size_t max_size;

    varTable_t * table; // TODO: it is name table
    
    lexStat_t state;
    
    Token * tokens;
    size_t token_size;
    size_t token_capacity;
};

// ---------------------------
// KEYWORDS
// ---------------------------

enum KeyTypes {
    KW_IF,
    KW_WHILE,
    KW_FOR,
    KW_VAR,
    KW_ELSE,
    KW_RETURN,
    KW_FUNC,

    KW_UNKNOWN,
};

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
};

const size_t KEYWORDS_SIZE = sizeof(KEYWORDS) / sizeof(Keyword);

// -------------------------------------
// SEPARATORS
// -------------------------------------

enum SeparatorTypes {
    SEP_LPAREN,
    SEP_RPAREN,
    SEP_SEMICOLON,
    
    SEP_UNKNOWN,
};

struct Separator {
    const char symbol;
    SeparatorTypes type;
};

const Separator SEPARATORS[] = {
    {'(', SEP_LPAREN},
    {')', SEP_RPAREN},
    {';', SEP_SEMICOLON},
};

const size_t SEPARATORS_SIZE = sizeof(SEPARATORS) / sizeof(Separator);

// --------------------------------------
// Operators
// --------------------------------------

struct Operator {
    const char * name;
    operValue_t operation;
};

const Operator OPERATORS[] = {
    {"ln",     OP_LN},
    {"+",      OP_ADD},
    {"-",      OP_SUB},
    {"*",      OP_MUL},  
    {"/",      OP_DIV},
    {"^",      OP_DEG},
    {"sin",    OP_SIN},
    {"cos",    OP_COS},
    {"tg",     OP_TG},
    {"ctg",    OP_CTG},
    {"arcsin", OP_ARCSIN},
    {"arccos", OP_ARCCOS}, 
    {"arctg",  OP_ARCTG},
    {"exp",    OP_EXP},
};

const size_t OPERATORS_SIZE = sizeof(OPERATORS) / sizeof(Operator);

#endif