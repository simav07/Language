#include <ctype.h>

#include "../../include/frontend/frontend.h"

// TODO: добавить указание строки с ошибкой и фиксить вывод ошибки
/*

G ::= GLOBAL_STATEMENT+ '$'

GLOBAL_STATEMENT ::= VAR ';'
                  |  FUNC_DECLARATION ';'
                  |  FUNC_DEFINITION

STATEMENT        ::= VAR ';'
                  |  IF
                  |  WHILE
                  |  A ';'
                  |  CALL
                  |  RET

VAR    ::= 'var' V '=' E
A      ::=  V '=' E

IF     ::= 'if' '(' E ')' BLOCK ['else' BLOCK]
WHILE  ::= 'while' '(' E ')' BLOCK
BLOCK  ::= '{' STATEMENT* '}'

FUNC   ::= 'func' V '(' PARAMS ')' (';' | BLOCK)
PARAMS ::= [V {',' V}*]
CALL   ::= V '(' ARGS ')'
ARGS   ::= [E {',' E}*]
RET    ::= 'return' E

E      ::= T {('+' | '-') T}*
T      ::= D {('*' | '/') D}*
D      ::= P ['^' D]

P      ::= '(' E ')'
         | MATH '(' E ')'
         | CALL
         | V
         | N

MATH   ::= 'sin' | 'cos' | 'tg' | 'ctg'
         | 'exp' | 'ln'
         | 'arcsin' | 'arccos' | 'arctg'

V      ::= [A-Za-z_][A-Za-z_0-9]*
N      ::= '-'?[0-9]+

ARITHMETICS

GetE()
  │
GetT()
  │
GetD()
  │
GetP()
  │
  | ── GetE()
  | ── GetMath()
  | ── GetCall()
  | ── GetV()
  | ── GetN()

*/

#include <ctype.h>
#include "../../include/operations.h"
#include "../../include/colors.h"
#include "../../include/frontend/parser.h"
#include "../../include/frontend/lexer.h"

struct OperParams {
    const char * name;
    size_t length;
};

const char FIN_SYM = '$';

static const OperParams MATH_OPERATIONS[OP_COUNT] = {
                                            {"ln", 2}, {"+", 1}, {"-", 1}, {"*", 1}, {"/", 1}, 
                                            {"^", 1}, {"sin", 3}, {"cos", 3}, {"tg", 2}, {"ctg", 3},
                                            {"arcsin", 6}, {"arccos", 6}, {"arctg", 5}, {"exp", 3}
                                        };

#define RETURN_ERROR(tkn) ReturnSyntaxError(tkn, __FILE__, __PRETTY_FUNCTION__, __LINE__)

#define CHECK_NODE(tkn, node)  if (!(node)) \
                                    RETURN_ERROR(tkn)

const size_t MAX_EXPR_LENGTH = 128;

treeNode_t * GetG(Parser * parser);

treeNode_t * GetE(Parser * tkn);
treeNode_t * GetT(Parser * tkn);
treeNode_t * GetD(Parser * tkn);
treeNode_t * GetP(Parser * tkn);
treeNode_t * GetV(Parser * tkn);
treeNode_t * GetF(Parser * tkn);
treeNode_t * GetN(Parser * tkn);

void ReturnSyntaxError(Parser * tkn, const char * file,
                          const char * function, int line);

err_t ParserCtor(Tokenizer * tokenizer, Parser * parser,
                 FunctionTable * func_table, VariableTable * var_table) {

    ASSERT(tokenizer);
    ASSERT(parser);
    ASSERT(var_table);
    ASSERT(func_table);

    parser->name_table = tokenizer->table;
    parser->max_size   = tokenizer->token_size;
    parser->tokens     = tokenizer->tokens;
    parser->comments   = tokenizer->comments;
    parser->comment_size = tokenizer->comment_size;
    parser->source     = *tokenizer->buffer - tokenizer->cursor;
    parser->cursor     = 0;

    parser->current_func = NULL;
    parser->is_function  = false;

    parser->var_table  = var_table;
    parser->func_table = func_table;
    
    ParserVariable * vars = (ParserVariable *)calloc( tokenizer->table->size,
                                                      sizeof(ParserVariable) );
    if (!vars) return ERR_CREATE_TABLE;
    parser->var_table->variables = vars;
    parser->var_table->capacity = tokenizer->table->size;

    Function * funcs = (Function *)calloc(tokenizer->table->size, sizeof(Function));
    if (!funcs) return ERR_CREATE_TABLE;
    parser->func_table->functions = funcs;
    parser->func_table->capacity = tokenizer->table->size;

    return ERR_OK;
}

static void BindComments(Parser * parser) {

    for (size_t i = 0; i < parser->comment_size; i++) {
        Comment * comment = &parser->comments[i];

        const char * line = parser->source + comment->position;
        while (line > parser->source && line[-1] != '\n' && isspace((unsigned char)line[-1]))
            line--;

        size_t next = comment->next_token;
        if (line == parser->source || line[-1] == '\n') {
            if (next < parser->max_size)
                comment->node = parser->tokens[next].statement;
        }
        else if (next > 0) {
            comment->node = parser->tokens[next - 1].statement_end;
        }
    }
}

err_t ParseExpression(Parser * parser, binTree * tree) {

    ASSERT(parser);
    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(!tree->ficPointer->left &&
           !tree->ficPointer->right);

    treeNode_t * root = GetG(parser);
    if (!root) {
        PrintSyntaxError(parser);
        return ERR_GET_G;
    }

    IS_ERR_OK(AttachLeft(tree->ficPointer, root));

    BindComments(parser);

    return ERR_OK;
}

void ParserDtor(Parser * parser) {

    if (!parser || !parser->var_table
                || !parser->func_table)
        return;

    free(parser->var_table->variables);
    free(parser->func_table->functions);
}

void PrintSyntaxError(const Parser * parser) {

    ASSERT(parser);

    fprintf(stderr, BOLD_RED);
    fprintf(stderr, "Syntax error: \n");
    fprintf(stderr, "%s\n", parser->source);

    for (size_t i = 0; i < parser->tokens[parser->cursor].position; i++)
        fprintf(stderr, "~");

    fprintf(stderr, "^~~~~~~~~~~~\n");
    fprintf(stderr, RESET);
}

// -----------------------------------------------------------------------
// HELPERS
// -----------------------------------------------------------------------

treeNode_t * GetCurrentNode(Parser * parser) {
    
    PARSER_ASSERT(parser);

    return parser->tokens[parser->cursor].node;
}

treeNode_t * GetNextNode(Parser * parser) {
    
    PARSER_ASSERT(parser);

    return parser->tokens[parser->cursor++].node;
}

bool IsOperator(Parser * parser, operValue_t operation) {
    
    PARSER_ASSERT(parser);

    treeNode_t * node = GetCurrentNode(parser);

    return node->type == NODE_OP &&
           node->value.opVal == operation;
}

bool IsKeyword(Parser * parser, KeyTypes type) {
    
    PARSER_ASSERT(parser);

    treeNode_t * node = GetCurrentNode(parser);

    return node->type == NODE_KEYWORD &&
           node->value.keyVal == type;
}

bool IsSeparator(Parser * parser, SeparatorTypes type) {
    
    PARSER_ASSERT(parser);

    treeNode_t * node = GetCurrentNode(parser);

    return node->type == NODE_SEPARATOR &&
           node->value.sepVal == type;
}

bool IsNodeType(Parser * parser, NODE_TYPES type) {

    PARSER_ASSERT(parser);

    treeNode_t * node = GetCurrentNode(parser);

    return node->type == type;
}

bool IsVarIdExists(nameId_t id, VariableTable * table) {

    ASSERT(table);
    ASSERT(table->size <= table->capacity);

    for (size_t i = 0; i < table->size; i++) {
        if (id == table->variables[i].name_index)
            return true;
    }

    return false;
}

bool IsFuncExists(nameId_t id, FunctionTable * funcs) {

    ASSERT(funcs);
    ASSERT(funcs->size <= funcs->capacity);

    for (size_t i = 0; i < funcs->size; i++) {
        if (id == funcs->functions[i].name_id)
            return true;
    }

    return false;
}

// -----------------------------------------------------
//   NAME TABLE & VARIABLE TABLE & FUNCTION TABLE
// -----------------------------------------------------

Function * GetFunctionStruct(Parser * parser, treeNode_t * func_node) {

    PARSER_ASSERT(parser);
    ASSERT(func_node);
    if (func_node->type != NODE_FUNCTION)
        return NULL;

    nameId_t func_id = func_node->value.nameId;
    FunctionTable * table = parser->func_table;

    for (size_t i = 0; i < table->size; i++) {
        if (table->functions[i].name_id == func_id)
            return &table->functions[i];
    }
    
    return NULL;
}

VariableTable * CreateVariableTable(size_t capacity) {

    ASSERT(capacity > 0);

    VariableTable * new_table = (VariableTable *)calloc(1, sizeof(VariableTable));
    if (!new_table)
        return NULL;

    ParserVariable * vars = (ParserVariable *)calloc(capacity, sizeof(ParserVariable));
    if (!vars)
        return NULL;
    
    new_table->capacity  = capacity;
    new_table->size      = 0;
    new_table->variables = vars;

    return new_table;
}

Function * CreateFunction(nameId_t id, size_t args, VariableTable * table, bool isDefined) {

    ASSERT(table);

    Function * function = (Function *)calloc(MIN_TABLE_CAPACITY, sizeof(Function));
    if (!function)
        return NULL;

    function->name_id     = id;
    function->local_table = table;
    function->args_count  = args;
    function->isDefined   = isDefined;

    return function;
}

err_t RegisterVariable(Parser * parser, const treeNode_t * node) {

    PARSER_ASSERT(parser);
    ASSERT(node);
    ASSERT(node->type == NODE_IDENTIFIER);

    nameId_t id = node->value.nameId;

    VariableTable * table = (parser->is_function) ?
                                parser->current_func->local_table :
                                    parser->var_table;

    ParserVariable new_var = {};

    if (parser->is_function) {
        new_var.is_global  = false;
        new_var.owner      = parser->current_func;
    }

    else {
        new_var.is_global  = true;
        new_var.owner      = NULL;
    }

    new_var.name_index = id;
    new_var.memory_offset = table->size;

    if (IsVarIdExists(id, table))
        return ERR_REDECLARATION;

    IS_ERR_OK(AddVariable(&new_var, table));

    return ERR_OK;
}

err_t RegisterParams(Parser * parser, const treeNode_t * params) {

    for (const treeNode_t * param = params; param; param = param->right) {
        const err_t status = RegisterVariable(parser, param);
        if (status != ERR_OK) return status;
    }

    return ERR_OK;
}

err_t AddVariable(const ParserVariable * new_var, VariableTable * table) {

    ASSERT(new_var);
    ASSERT(table);
    if (table->size >= table->capacity)
        return ERR_MEMORY;

    table->variables[table->size++] = *new_var;

    return ERR_OK;
}

err_t AddFunction(const Function * function, FunctionTable * table) {

    ASSERT(function);
    ASSERT(table);
    if (table->size >= table->capacity)
        return ERR_MEMORY;

    table->functions[table->size++] = *function;

    return ERR_OK;
}

err_t RegisterFunction(Parser * parser, const treeNode_t * name, const treeNode_t * params) {

    ASSERT(name);
    // ASSERT(params);
    PARSER_ASSERT(parser);
    if (name->type != NODE_IDENTIFIER)
        return ERR_NOT_NAME;

    nameId_t id = name->value.nameId;

    if (IsFuncExists(id, parser->func_table))
        return ERR_REDECLARATION;

    size_t args = CountArgs(params);

    VariableTable * table = CreateVariableTable(MIN_TABLE_CAPACITY);
    if (!table)
        return ERR_CREATE_TABLE;

    Function * function = CreateFunction(id, args, table, false);
    if (!function)
        return ERR_FUNC_CREATE;

    IS_ERR_OK(AddFunction(function, parser->func_table));

    return ERR_OK;
}

size_t CountArgs(const treeNode_t * node) {

    if (node == NULL)
        return 0;

    if (node->right == NULL)
        return 1;

    return 1 + CountArgs(node->right);
}

err_t SetFunctionEnter(Parser * parser, treeNode_t * function) {

    ASSERT(function);
    PARSER_ASSERT(parser);
    if (function->type != NODE_FUNCTION)
        return ERR_FUNCTION_SET;
    if (parser->is_function || parser->current_func)
        return ERR_FUNCTION_SET;

    Function * current_function = GetFunctionStruct(parser, function);
    if (!current_function)
        return ERR_FIND_OBJECT;
    
    parser->is_function  = true;
    parser->current_func = current_function;

    return ERR_OK;
}

void SetFunctionOut(Parser * parser) {

    PARSER_ASSERT(parser);

    parser->is_function  = false;
    parser->current_func = NULL;
}
