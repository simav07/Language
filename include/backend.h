#ifndef BACKEND_H
#define BACKEND_H

typedef FunctionTable funcTable_t;

#include "variables.h"
#include "operations.h"
#include "colors.h"
#include "lexer.h"
#include "parser.h"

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