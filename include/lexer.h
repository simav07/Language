// #ifndef PARSER_H
#define PARSER_H

#include "tree/tree.h"
#include "variables.h"
#include "errors.h"

struct Token {
    treeNode_t * node;
    size_t position;
};

struct Tokenizer {
    const char ** buffer;
    size_t cursor;
    size_t max_size;

    varTable_t * table;
    
    Token * tokens;
    size_t token_size;
    size_t token_capacity;
};

struct Lexeme {
    const char * name;
    const size_t length;
};

const Lexeme LEXEMES[] = {
    {"(", 1},  {")", 1},   {"if", 2},     {"while", 5},
    {"ln", 2}, {"+", 1},   {"-", 1},      {"*", 1},  
    {"/", 1},  {"^", 1},   {"sin", 3},    {"cos", 3}, 
    {"tg", 2}, {"ctg", 3}, {"arcsin", 6}, {"arccos", 6}, 
    {"arctg", 5}, {"exp", 3}
};

enum LEX_INDEXES {

    LEX_LBRACKET,
    LEX_RBRACKET,
    LEX_IF,
    LEX_WHILE,
    LEX_LN,
    LEX_ADD,
    LEX_SUB,
    LEX_MUL,
    LEX_DIV,
    LEX_POW,
    LEX_SIN,
    LEX_COS,
    LEX_TG,
    LEX_CTG,
    LEX_ARCSIN,
    LEX_ARCCOS,
    LEX_ARCTG,
    LEX_EXP,

    LEX_NONE,
};

const size_t LEXEME_SIZE = sizeof(LEXEMES) / sizeof(LEXEMES[0]);

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, varTable_t * table);
err_t TokenizerDtor(Tokenizer * tkn);

err_t FillTokens(Tokenizer * tkn);

err_t SetToken(Tokenizer * tkn, treeNode_t * node);

treeElem_t MakeLexemeValue(LEX_INDEXES index);

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

// #endif // PARSER_H