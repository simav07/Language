#ifndef IR_TABLES_H
#define IR_TABLES_H

#include "../tree/tree.h"

struct Name {
    char * name;
};
struct Function;

struct NameTable {
    Name * names;

    size_t size;
    size_t capacity;
};

struct ParserVariable {
    size_t name_index;
    size_t memory_offset;
    bool is_global;
    Function * owner;
};

struct VariableTable {

    ParserVariable * variables;
    size_t size;
    size_t capacity;
};

struct Function {

    funcId_t name_id;

    size_t args_count;

    VariableTable * local_table;

    bool isDefined;
};

struct FunctionTable {
    Function * functions;
    
    size_t size;
    size_t capacity;
};

struct Comment {
    char * text;
    size_t position;
    size_t next_token;
    const treeNode_t * node;
};

#endif
