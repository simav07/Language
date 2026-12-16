#ifndef IR_H
#define IR_H

#include "errors.h"
#include "tree/tree.h"

struct Parser;
struct VariableTable;
struct FunctionTable;

err_t PreapareIR(FILE ** stream, const char * ir_name);

err_t WriteProgramIR(FILE * stream, const binTree * tree, const Parser * parser);

err_t ReadProgramIR(const char * filename, binTree * tree, NameTable * names,
                    VariableTable * globals, FunctionTable * funcs);

#endif
