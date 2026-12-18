#ifndef IR_H
#define IR_H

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
void ClearIRTables(NameTable * names, VariableTable * globals, FunctionTable * funcs);

#endif
