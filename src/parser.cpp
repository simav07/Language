#include "../include/backend.h"

/*

G      ::= OP+ $

OP     ::= VAR ';'
         | A ';'
         | IF
         | WHILE
         | FUNC
         | RET ';'
         | CALL ';'

VAR    ::= 'var' V '=' E
A      ::= V '=' E

IF     ::= 'if' '(' E ')' BLOCK ['else' BLOCK]
WHILE  ::= 'while' '(' E ')' BLOCK
BLOCK  ::= '{' OP* '}'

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
#include "../include/operations.h"
#include "../include/colors.h"
#include "../include/parser.h"
#include "../include/lexer.h"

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
    parser->cursor     = 0;

    parser->var_table  = var_table;
    parser->func_table = func_table;
    
    ParserVariable * vars = (ParserVariable *)calloc(tokenizer->table->size, sizeof(ParserVariable));
    if (!vars) return ERR_CREATE_TABLE;
    parser->var_table->variables = vars;

    Function * funcs = (Function *)calloc(tokenizer->table->size, sizeof(Function));
    if (!funcs) return ERR_CREATE_TABLE;
    parser->func_table->functions = funcs;

    return ERR_OK;
}

err_t ParseExpression(Parser * parser, binTree * tree) {

    ASSERT(parser);
    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(tree->ficPointer->left == NULL &&
           tree->ficPointer->right == NULL);

    treeNode_t * root = GetG(parser);
    if (!root)
        ASSERT(0);

    IS_ERR_OK(AttachLeft(tree->ficPointer, root));

    return ERR_OK;
}

void ParserDtor(Parser * parser) {

    if (!parser || !parser->var_table
                || !parser->func_table)
        return;

    free(parser->var_table->variables);
    free(parser->func_table->functions);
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

// -----------------------------------------------------
//   NAME TABLE & VARIABLE TABLE & FUNCTION TABLE
// -----------------------------------------------------

err_t RegisterVariable(const treeNode_t * node, Parser * parser) {

    PARSER_ASSERT(parser);
    ASSERT(node);
    ASSERT(node->type == NODE_VAR);

    nameId_t id = node->value.nameId;

    if (IsVarIdExists(id, parser->var_table))
        return ERR_REDECLARATION;

    ParserVariable new_var = { .name_index = node->value.nameId,
                         .memory_offset = parser->var_table->size};
    
    IS_ERR_OK(AddVariable(&new_var, parser->var_table));

    return ERR_OK;
}

err_t AddVariable(const ParserVariable * new_var, VariableTable * table) {

    ASSERT(new_var);
    ASSERT(table);
    if (table->size > table->capacity)
        return ERR_MEMORY;

    table->variables[table->size++] = *new_var;

    return ERR_OK;
}