#include "include/frontend/frontend.h"
#include "include/tree/tree_io.h"
#include "include/tree/tree_dump.h"
#include "include/file_io.h"
#include "include/ir.h"

int main() {

    // const char * expression = "var x = 5;"
    //                           "var y = 9;"
    //                           "var z = x y;$";
// 
    FileStat source = {};

    const char * filename = "pro.txt";
    IS_ERR_OK(ReadTxtFile(filename, "r", &source));
    
    const char * expression = (const char *)source.text_ptr;
    if (!expression) {
        printf("File <%s> was'n read\n", filename);
        return 1;
    }

    binTree tree = {};
    IS_ERR_OK(TreeCtor(&tree));

    // varTable_t table = {};

    NameTable table = {};

    Tokenizer tkn = {};
    IS_ERR_OK(TokenizerCtor(&tkn, &expression, &table));

    RunTokenizer(&tkn);

    Parser parser = {};
    FunctionTable func_table = {};
    VariableTable var_table = {};

    IS_ERR_OK(ParserCtor(&tkn, &parser, &func_table, &var_table));

    IS_ERR_OK(ParseExpression(&parser, &tree));

    PrintTreePrefix(stdout, tree.ficPointer->left, parser.name_table);

    FILE * stream = NULL;

    IS_ERR_OK(PrepareHTML(&stream));

    TreeDump(stream, tree.ficPointer, parser.name_table);

    FILE * ir_file = NULL;
    IS_ERR_OK(PreapareIR(&ir_file, "test_ir.txt"));

    IS_ERR_OK(WriteProgramIR(ir_file, &tree, &parser));

    ParserDtor(&parser);
    TokenizerDtor(&tkn);
    TreeDtor(&tree);
}

// ssize_t 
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