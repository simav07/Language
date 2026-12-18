#include "include/frontend/frontend.h"
#include "include/ir.h"

err_t EmitProgram(FILE * stream, const binTree * tree, const NameTable * names,
                  const VariableTable * globals, const FunctionTable * funcs, const IRComments * comments);

int main() {

    binTree tree = {};
    NameTable names = {};
    VariableTable globals = {};
    FunctionTable funcs = {};
    IRComments comments = {};

    err_t readStat = ReadProgramIR("IR/test_ir.txt", &tree, &names, &globals, &funcs, &comments);
    IS_ERR_OK(readStat);

    err_t emitStat = ERR_FILEOPEN;
    FILE * asm_file = fopen("IR/test_ir.asm", "w");
    if (asm_file) {
        emitStat = EmitProgram(asm_file, &tree, &names, &globals, &funcs, &comments);
        if (fclose(asm_file) != 0 && emitStat == ERR_OK)
            emitStat = ERR_FILEWRITE;
    }

    FreeIRComments(&comments);
    TreeDtor(&tree);
    for (size_t i = 0; i < names.size; i++)
        free(names.names[i].name);

    free(names.names);
    free(globals.variables);

    for (size_t i = 0; i < funcs.size; i++) {
        VariableTable * locals = funcs.functions[i].local_table;
        free(locals->variables);
        free(locals);
    }
    free(funcs.functions);

    IS_ERR_OK(emitStat);
    return 0;
}
