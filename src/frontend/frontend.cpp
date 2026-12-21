#include "../../include/frontend/frontend.h"
#include "../../include/tree/tree_io.h"
#include "../../include/tree/tree_dump.h"
#include "../../include/common/file_io.h"
#include "../../include/ir/ir.h"

#include <getopt.h>

static err_t ArgvParser(int argc, char * argv[], const char ** filename, bool * graph);

int main(int argc, char * argv[]) {

    FileStat source = {};

    const char * filename = "examples/draw.wand";
    bool graph = false;
    err_t argv_stat = ArgvParser(argc, argv, &filename, &graph);
    if (argv_stat != ERR_OK) {
        fprintf(stderr, "Usage: %s [--source <file>] [--graph]\n", argv[0]);
        return argv_stat;
    }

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

    IS_ERR_OK(RunTokenizer(&tkn));

    Parser parser = {};
    FunctionTable func_table = {};
    VariableTable var_table = {};

    IS_ERR_OK(ParserCtor(&tkn, &parser, &func_table, &var_table));

    IS_ERR_OK(ParseExpression(&parser, &tree));

    if (graph) {
        FILE * stream = NULL;
        IS_ERR_OK(PrepareHTML(&stream));
        TreeDump(stream, tree.ficPointer, parser.name_table);
    }

    FILE * ir_file = NULL;
    IS_ERR_OK(PreapareIR(&ir_file, "test_ir.txt"));

    IS_ERR_OK(WriteProgramIR(ir_file, &tree, &parser));

    ParserDtor(&parser);
    TokenizerDtor(&tkn);
    TreeDtor(&tree);
}

static err_t ArgvParser(int argc, char * argv[], const char ** filename, bool * graph) {

    ASSERT(argv);
    ASSERT(*argv);
    ASSERT(filename);
    ASSERT(graph);

    struct option longOptions[] = {
        {"source", required_argument, 0, 's'},
        {"graph",  no_argument,       0, 'g'},
        {0, 0, 0, 0}
    };

    int flag = 0;
    int optIndex = 0;

    while ((flag = getopt_long(argc, argv, "s:g", longOptions, &optIndex)) != -1) {
        switch (flag) {
            case ('s'): *filename = optarg; break;
            case ('g'): *graph = true; break;
            default: return ERR_INPUT;
        }
    }

    if (optind != argc || !*filename || !**filename) return ERR_INPUT;

    return ERR_OK;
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
