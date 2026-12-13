#ifndef BACKEND_H
#define BACKEND_H

#include "variables.h"
#include "operations.h"
#include "colors.h"
#include "lexer.h"
#include "parser.h"
#include "tokens.h"

struct NameTable {
    char ** names;

    size_t size;
    size_t capacity;
};

struct Function {

    funcId_t name_id;

    size_t args_count;

    VarTable local_table;

    bool isDefined;
};

struct FunctionTable {
    Function * functions;
    
    size_t size;
    size_t capacity;
};

bool FindIdentifierName(const NameTable * table,
                        const char * name,
                        nameId_t * id);

#endif