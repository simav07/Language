#ifndef LANGUAGE_BACKEND_H
#define LANGUAGE_BACKEND_H

#include "../ir/ir.h"

struct Codegen {
    FILE * stream;
    const VariableTable * globals;
    const VariableTable * locals;
    const FunctionTable * funcs;
    const NameTable * names;
    const IRComments * comments;
    size_t * next_label;
};

err_t CodegenCtor(Codegen * codegen, FILE * stream, const NameTable * names,
                  const VariableTable * globals, const FunctionTable * funcs,
                  const IRComments * comments, size_t * next_label);
void CodegenDtor(Codegen * codegen);

err_t EmitProgram(const Codegen * codegen, const binTree * tree);

#endif
