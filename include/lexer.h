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

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, varTable_t * table);
err_t TokenizerDtor(Tokenizer * tkn);

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

// #endif // PARSER_H