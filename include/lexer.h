// #ifndef PARSER_H
#define PARSER_H

typedef LexerState lexStat_t;

#include "tree/tree.h"
#include "variables.h"
#include "errors.h"
#include "tokens.h"

struct Lexeme {
    const char * name;
    const size_t length;
};

enum LexerState {
    WAIT_ALL,

    READ_NUMBER,
    READ_IDENTIFIER,
    READ_OPERATOR,
    READ_SEPARATOR,

    STATE_END,
    STATE_ERROR,
};

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, varTable_t * table);
err_t TokenizerDtor(Tokenizer * tkn);

err_t FillTokens(Tokenizer * tkn);

err_t SetToken(Tokenizer * tkn, treeNode_t * node);

treeElem_t SetLexemeValue(NODE_LEXEME index);

err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

// #endif // PARSER_H