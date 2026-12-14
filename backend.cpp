#include "include/backend.h"
#include "include/tree/tree_io.h"

int main() {

    const char * expression = "var x = 5;$";

    binTree tree = {};
    IS_ERR_OK(TreeCtor(&tree));

    // varTable_t table = {};

    NameTable table = {};

    Tokenizer tkn = {};
    IS_ERR_OK(TokenizerCtor(&tkn, &expression, &table));

    RunTokenizer(&tkn);

    printf("TOKENS:\n");

    for (size_t i = 0; i < tkn.token_size; i++) {
        printf("%zu) %d\n", i, tkn.tokens[i].node->type);
    }

    Parser parser = {};
    FunctionTable func_table = {};
    VariableTable var_table = {};

    IS_ERR_OK(ParserCtor(&tkn, &parser, &func_table, &var_table));

    IS_ERR_OK(ParseExpression(&parser, &tree));

    PrintTreePrefix(stdout, tree.ficPointer->left, parser.name_table);

    ParserDtor(&parser);
    TokenizerDtor(&tkn);
    TreeDtor(&tree);
}

bool FindIdentifierName(const NameTable * table,
                        const char * name,
                        nameId_t * id) {

    ASSERT(table);
    ASSERT(name);
    ASSERT(id);

    for (size_t i = 0; i < table->size; i++) {
        if (strcmp(name, table->names[i].name) == 0) {
            *id = i;
            return true;
        }
    }

    return false;
}