#include <direct.h>
#include <errno.h>
#include "../include/ir.h"
#include "../include/tree/tree_io.h"

const char * IR_FOLDER = "IR";

const char * IR_AST_TITLE   = "#AST:";
const char * IR_NAMES_TITLE = "#NAMES:";
const char * IR_VARS_TITLE  = "#VARS:";
const char * IR_FUNCS_TITLE = "#FUNCTIONS:";

const char * IR_NODE_IDENT   = "IDENT";
const char * IR_NODE_KEYWORD = "KEYWORD";
const char * IR_NODE_CONST   = "CONST";
const char * IR_NODE_OP      = "OP";

/*

AST: (#AST)

node:  ("IDENT:<nameId_t>"##)
    |  ("OP:<opVal_t>"##)
    |  ("KEYWORD:<keyVal_t>"##)
    |  ("CALL:<nameId_t>"##)
    |  ("FUNC:<nameId_t>"##)
    |  ("CONST"<double>##)

NameTable: (#NAMES)
<nameId_t>:<name (const char *)>;

Variables format: (#VARS)
<nameId_t>:<global | local>:<'-1' | funcId_t>;  

Functions format: (#FUNCTIONS)
<nameId_t>:<args>:<locals_count>;

*/

err_t PreapareIR(FILE ** stream, const char * ir_name) {

    ASSERT(stream);
    ASSERT(ir_name);

    int create_folder = _mkdir(IR_FOLDER);
    if (create_folder != 0 && errno != EEXIST)
        return ERR_FOLD;

    size_t str_length = strlen(IR_FOLDER) + strlen(ir_name) + 2;
    char source_path[str_length] = "";
    int sn_stat = snprintf(source_path, str_length, 
                           "%s\\%s", IR_FOLDER, ir_name);
    if (sn_stat > str_length || sn_stat < 0)
        return ERR_FILEOPEN;

    FILE * file = fopen(source_path, "w");
    if (!file)
        return ERR_FILEOPEN;

    *stream = file;

    return ERR_OK;
}

err_t WriteProgramIR(FILE * stream, const binTree * tree, const Parser * parser) {

    ASSERT(tree);
    PARSER_ASSERT(parser);

    fprintf(stream, "%s\n", IR_AST_TITLE);

    PrintTreePrefix(stream, tree->ficPointer->left, parser->name_table);

    fprintf(stream, "\n%s\n", IR_NAMES_TITLE);

    // PrintNamesIR(parser->name_table);

    fprintf(stream, "\n%s\n", IR_VARS_TITLE);

    // PrintVariablesIR();

    fprintf(stream, "\n%s\n", IR_FUNCS_TITLE);

    // PrintFuncsIR();

    return ERR_OK;
}

void PrintNamesIR(FILE * stream, NameTable * table) {

    ASSERT(stream);
    ASSERT(table);

    size_t size = table->size;

    for (size_t i = 0; i < size; i++) {
        fprintf(stream, "%zu:<%s>\n", i, table->names[i].name);
    }
}
