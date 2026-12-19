#include "../../include/frontend/frontend.h"
#include "../../include/ir/ir.h"
#include "../../include/middle_end/optimizer.h"

int main() {

    binTree tree = {};
    NameTable names = {};
    VariableTable globals = {};
    FunctionTable funcs = {};
    IRComments comments = {};

    err_t readStat = ReadProgramIR("build/ir/test_ir.txt", &tree, &names, &globals, &funcs, &comments);
    IS_ERR_OK(readStat);

    Parser parser = {};
    parser.name_table   = &names;
    parser.var_table    = &globals;
    parser.func_table   = &funcs;
    parser.comments     = comments.items;
    parser.comment_size = comments.size;

    FILE * ir_file = NULL;
    err_t stat = OptimizeProgram(&tree);
    if (stat == ERR_OK)
        stat = PreapareIR(&ir_file, "test_ir_opt.txt");
    if (stat == ERR_OK) {
        stat = WriteProgramIR(ir_file, &tree, &parser);
        if (ferror(ir_file)) stat = ERR_FILEWRITE;
        if (fclose(ir_file) != 0) stat = ERR_FILEWRITE;
    }

    FreeIRComments(&comments);
    TreeDtor(&tree);
    ClearIRTables(&names, &globals, &funcs);

    IS_ERR_OK(stat);
    return 0;
}
