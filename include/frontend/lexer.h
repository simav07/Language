#ifndef LEXER_H
#define LEXER_H

#include "../tree/tree.h"
// #include "variables.h"
#include "../common/errors.h"
#include "tokens.h"

struct Lexeme {
    const char * name;
    const size_t length;
};

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, NameTable * table);
err_t TokenizerDtor(Tokenizer * tkn);

err_t RunTokenizer(Tokenizer * tkn);

err_t FillTokens(Tokenizer * tkn);

err_t SetToken(Tokenizer * tkn, treeNode_t * node);

treeElem_t SetLexemeValue(NODE_LEXEME index);

// err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

#endif // LEXER_H
