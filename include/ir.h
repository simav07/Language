#ifndef IR_H
#define IR_H

#include "errors.h"
#include "tree/tree.h"

struct Parser;
struct VariableTable;
struct FunctionTable;
struct Comment;

struct IRComments {
    Comment * items;
    size_t size;
};

err_t PreapareIR(FILE ** stream, const char * ir_name);

err_t WriteProgramIR(FILE * stream, const binTree * tree, const Parser * parser);

err_t ReadProgramIR(const char * filename, binTree * tree, NameTable * names,
                    VariableTable * globals, FunctionTable * funcs, IRComments * comments);
void FreeIRComments(IRComments * comments);

#endif
