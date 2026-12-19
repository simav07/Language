#include "../../include/frontend/frontend.h"
#include "../../include/backend/backend.h"

int main(int argc, char * argv[]) {

    if (argc > 2) return ERR_INPUT;
    const char * filename = (argc == 2) ? argv[1] : "build/ir/test_ir.txt";

    binTree tree = {};
    NameTable names = {};
    VariableTable globals = {};
    FunctionTable funcs = {};
    IRComments comments = {};

    err_t readStat = ReadProgramIR(filename, &tree, &names, &globals, &funcs, &comments);
    IS_ERR_OK(readStat);

    err_t emitStat = ERR_FILEOPEN;
    FILE * asm_file = fopen("build/ir/test_ir.asm", "w");
    if (asm_file) {
        Codegen codegen = {};
        size_t next_label = 0;
        emitStat = CodegenCtor(&codegen, asm_file, &names, &globals, &funcs, &comments, &next_label);
        if (emitStat == ERR_OK) {
            emitStat = EmitProgram(&codegen, &tree);
            CodegenDtor(&codegen);
        }

        if (fclose(asm_file) != 0 && emitStat == ERR_OK)
            emitStat = ERR_FILEWRITE;
    }

    FreeIRComments(&comments);
    TreeDtor(&tree);
    ClearIRTables(&names, &globals, &funcs);

    IS_ERR_OK(emitStat);
    return 0;
}
