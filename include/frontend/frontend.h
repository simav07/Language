#ifndef BACKEND_H
#define BACKEND_H

#include "../operations.h"
#include "../colors.h"
#include "lexer.h"
#include "parser.h"
#include "tokens.h"

/*

===============================================================================
                                ГРАММАТИКА
===============================================================================

G ::= GLOBAL_STATEMENT+ ['$']

GLOBAL_STATEMENT ::= VAR '!'
                  |  FUNC_DECLARATION '!'
                  |  FUNC_DEFINITION

STATEMENT        ::= VAR '!'
                  |  IF
                  |  WHILE
                  |  A '!'
                  |  CALL '!'
                  |  RET '!'
                  |  INPUT '!'
                  |  'sonorus' '(' E ')' '!'

VAR    ::= 'accio' V 'imperio' E
A      ::=  V 'imperio' E

IF     ::= 'revelio' '(' E ')' BLOCK ['confundo' BLOCK]
WHILE  ::= 'timeturner' '(' E ')' BLOCK
BLOCK  ::= 'alohomora' STATEMENT* 'colloportus'

FUNC   ::= 'spell' V '(' PARAMS ')' ('!' | BLOCK)
PARAMS ::= [V {',' V}*]
CALL   ::= V '(' ARGS ')'
ARGS   ::= [E {',' E}*]
RET    ::= 'portus' E
INPUT  ::= 'Imputus' '(' ')'

E      ::= SUM {('>' | '<') SUM}*
SUM    ::= T {('+' | '-') T}*
T      ::= D {('*' | '/') D}*
D      ::= '-' D | P ['^' D]

P      ::= '(' E ')'
         | MATH '(' E ')'
         | INPUT
         | CALL
         | V
         | N

V      ::= [A-Za-z][A-Za-z_0-9]*
N      ::= '-'?[0-9]+

ARITHMETICS

GetE()
  │
GetSum()
  │
GetT()
  │
GetD()
  │
GetP()
  │
  | ── GetE()
  | ── GetF()
  | ── GetInput()
  | ── GetCall()
  | ── GetV()
  | ── GetN()

*/

#define CHECK_ERR_OK(status, return_value) \
            if (status != ERR_OK) \
                return (return_value)

#define PARSER_ASSERT(parser) ASSERT(parser);             \
                              ASSERT(parser->name_table); \
                              // ASSERT(parser->cursor <= parser->max_size)

const size_t MIN_TABLE_CAPACITY = 10;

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

struct Parser {

    Token * tokens;
    size_t cursor;
    size_t max_size;

    NameTable * name_table;

    VariableTable * var_table;
    FunctionTable * func_table;

    bool is_function;
    Function * current_func;

    Comment * comments;
    size_t comment_size;
    const char * source;
};

bool FindIdentifierName(const NameTable * table,
                        const char * name,
                        nameId_t * id);

// HELPERS
treeNode_t * GetCurrentNode(Parser * parser);
treeNode_t * GetNextNode(Parser * parser);

bool IsOperator(Parser * parser, operValue_t operation);
bool IsSeparator(Parser * parser, SeparatorTypes type);
bool IsKeyword(Parser * parser, KeyTypes type);


bool IsNodeType(Parser * parser, NODE_TYPES type);

err_t ParserCtor(Tokenizer * tokenizer, Parser * parser,
                 FunctionTable * func_table, VariableTable * var_table);
void  ParserDtor(Parser * parser);

void PrintSyntaxError(const Parser * parser, const char * expected);

// FUNCTIONS
err_t ParseExpression(Parser * parser, binTree * tree);
treeNode_t * GetG(Parser * parser);

err_t RegisterName(NameTable * table, const char * name, nameId_t * id);

size_t CountArgs(const treeNode_t * node);

Function * GetFunctionStruct(Parser * parser, treeNode_t * func_node);
err_t SetFunctionEnter(Parser * parser, treeNode_t * function);
void  SetFunctionOut(Parser * parser);

VariableTable * CreateVariableTable(size_t capacity);
Function * CreateFunction (nameId_t id, 
                           size_t args,
                           VariableTable * table, 
                           bool isDefined);

err_t RegisterVariable(Parser * parser, const treeNode_t * node);
err_t RegisterParams(Parser * parser, const treeNode_t * params);
err_t RegisterFunction(Parser * parser, const treeNode_t * name, const treeNode_t * params);

err_t AddVariable(const ParserVariable * new_var, VariableTable * table);
err_t AddFunction(const Function * function, FunctionTable * table);

bool IsVarIdExists(nameId_t id, VariableTable * table);
bool IsFuncExists(nameId_t id, FunctionTable * funcs);

#endif
