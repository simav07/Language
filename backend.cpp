#include "include/backend.h"

int main() {

    const char * expression = "sin(x) + 3$";

    binTree tree = {};
    IS_ERR_OK(TreeCtor(&tree));

    varTable_t table = {};

    Tokenizer tkn = {};
    IS_ERR_OK(TokenizerCtor(&tkn, &expression, &table));

    IS_ERR_OK(FillTokens(&tkn));

    printf("TOKENS:\n");

    for (size_t i = 0; i < tkn.token_size; i++) {

        // printf("%p\n", tkn.tokens[i].node);
        treeNode_t * node = tkn.tokens[i].node;
        const char * curr_name = LEXEMES[node->value.opVal].name;

        printf("%zu) %s\n", i + 1, curr_name);
    }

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
        if (strcmp(name, table->names[i]) == 0) {
            *id = i;
            return true;
        }
    }

    return false;
}