#include "../include/parser.h"
#include "../include/lexer.h"

int main() {

    const char * expression = NULL;

    binTree tree = {};
    TreeCtor(&tree);

    varTable_t table = {};

    Tokenizer tkn = {};
    TokenizerCtor(&tkn, &expression, &table);

    TokenizerDtor(&tkn);
    TreeDtor(&tree);
}