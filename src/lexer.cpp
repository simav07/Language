/*
{16 + 3 * 2}

G ::= E$
E ::= T{[+ -]T}*
T ::= D{[* /]D}*
D ::= P{^P}?
P ::= '('E')' | [sin, cos, tg, ctg, exp, ln, arcsin, arccos, arctg] | V | N
V ::= [A-Za-z_][A-Za-z_0-9]*
N ::= [-]?['0' - '9']+

G ::= OP+$
OP = {IF | WHILE | A}';'
A ::= V '=' E
E ::= T{[+ -]T}*
T ::= D{[* /]D}*
D ::= P{^P}?
P ::= '('E')' | [sin, cos, tg, ctg, exp, ln, arcsin, arccos, arctg] | V | N
V ::= [A-Za-z_][A-Za-z_0-9]*
N ::= [-]?['0' - '9']+

Эзотерические языки программирования (Шекспир)
*/

#include <ctype.h>
#include "../include/diff.h"
#include "../include/variables.h"
#include "../include/operations.h"
#include "../include/colors.h"
#include "../include/lexer.h"
#include "../include/tree/tree.h"

struct OperParams {
    const char * name;
    size_t length;
};

const char FIN_SYM = '$';

const size_t MIN_TOKENS_QUANTITY = 20;

static const OperParams MATH_OPERATIONS[OP_COUNT] = {
                                            {"ln", 2}, {"+", 1}, {"-", 1}, {"*", 1}, {"/", 1}, 
                                            {"^", 1}, {"sin", 3}, {"cos", 3}, {"tg", 2}, {"ctg", 3},
                                            {"arcsin", 6}, {"arccos", 6}, {"arctg", 5}, {"exp", 3}
                                        };

#define RETURN_ERROR(tkn) ReturnSyntaxError(tkn, __FILE__, __PRETTY_FUNCTION__, __LINE__)

#define CHECK_NODE(tkn, node)  if (!(node)) \
                                    RETURN_ERROR(tkn)
#define SS(tkn) SkipSpaces(tkn)

const size_t MAX_EXPR_LENGTH = 128;

static Token * CreateToken(treeNode_t * node, const size_t pos);

// err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

void SkipSpaces(Tokenizer * tkn);

// Get lexemes
static err_t GetNumber(Tokenizer * tkn);
static err_t GetLexeme(Tokenizer * tkn);
static err_t GetVariable(Tokenizer * tkn);

static err_t PushToken(Tokenizer * tkn, const Token * token);

err_t FindOperationId(operValue_t * id, const Tokenizer * tkn);

bool IsOperation(const Tokenizer * tkn);

/*
err_t GetG(Tokenizer * tkn);

err_t GetE(Tokenizer * tkn);
err_t GetT(Tokenizer * tkn);
err_t GetD(Tokenizer * tkn);
err_t GetP(Tokenizer * tkn);
err_t GetV(Tokenizer * tkn);

err_t GetMathF(Tokenizer * tkn);
err_t GetN(Tokenizer * tkn);
*/
void ReturnSyntaxError(Tokenizer * tkn, const char * file,
                          const char * function, int line);

err_t FillTokens(Tokenizer * tkn) {

    ASSERT(tokens);
    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT((tkn->token_size == 0));

    while (**tkn->buffer != FIN_SYM) {

        SS(tkn);

        const char symbol = **tkn->buffer;
        const char next_symbol = (tkn->cursor + 1 != tkn->max_size) 
                                 ? *(*tkn->buffer + 1) : '\0';

        if (isdigit(symbol) || (symbol == '-' && isdigit(next_symbol))) {
            IS_ERR_OK( GetNumber(tkn) );
            // ++(*tkn->buffer);
            // ++tkn->cursor;
        }

        else {
            IS_ERR_OK( GetLexeme(tkn) );
            // ++(*tkn->buffer);
            // ++tkn->cursor;
        }
    }
    
    return ERR_OK;
}

static err_t GetNumber(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);
    ASSERT(number);

    int offset = 0;
    constValue_t value = 0;

    int count = sscanf(*tkn->buffer, "" CONST_TYPE " %n", &value, &offset);
    if (count != 1)
        return ERR_GET_CONST;

    (*tkn->buffer) += offset;
    tkn->cursor += offset;

    treeNode_t * new_node = CreateNode(NODE_CONST, MakeConstValue(value));
    if (!new_node) return ERR_CREATE_NODE;

    return SetToken(tkn, new_node);
}

static err_t GetLexeme(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);

    const char * source_name = *tkn->buffer;

    for (size_t i = 0; i < LEXEME_SIZE; i++) {

        size_t curr_len = LEXEMES[i].length;
        const char * curr_name = LEXEMES[i].name;
        ASSERT(curr_name);

        if (strncmp(source_name, curr_name, curr_len) == 0) {

            treeElem_t value  = MakeLexemeValue((LEX_INDEXES)i);
            treeNode_t * node = CreateNode(NODE_OP, value);
            if (!node) return ERR_GET_OPER;

            (*tkn->buffer) += curr_len;
            tkn->cursor  += curr_len;

            return SetToken(tkn, node);
        }
    }

    err_t var_stat = GetVariable(tkn);
    if (var_stat == ERR_OK)
        return ERR_OK;

    return ERR_GET_VARIABLE;
}

treeElem_t MakeLexemeValue(LEX_INDEXES index) {

    ASSERT((index > LEX_NONE));

    treeElem_t newValue = {};
    newValue.opVal = (operValue_t)index;
    return newValue;

}

static err_t GetVariable(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);

    char * var_name = NULL;
    int offset = 0;

    int count = sscanf(*tkn->buffer, "%m[A-Za-z_0-9] %n", &var_name, &offset);
    if (count != 1)
        RETURN_ERROR(tkn);

    *tkn->buffer += offset;
    tkn->cursor  += offset;

    varId_t newId = 0;
    if (RegisterVariable(tkn->table, var_name, &newId) != ERR_OK)
        RETURN_ERROR(tkn);

    treeNode_t * new_node = CreateNode(NODE_VAR, MakeVariableValue(newId));

    return SetToken(tkn, new_node);
}

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, varTable_t * table) {

    ASSERT(tkn);
    ASSERT(source);
    ASSERT(*source);
    ASSERT(table);

    tkn->buffer = source;
    tkn->cursor = 0;
    tkn->max_size = strlen(*source);
    tkn->table = table;

    Token * tokens = (Token *)calloc(MIN_TOKENS_QUANTITY, sizeof(Token));
    if (!tokens) return ERR_TOK_CTOR;

    tkn->token_capacity = MIN_TOKENS_QUANTITY;
    tkn->token_size = 0;

    tkn->tokens = tokens;

    return ERR_OK;
}

err_t TokenizerDtor(Tokenizer * tkn) {

    ASSERT(tkn);

    free((void *)tkn->tokens);

    return ERR_OK;
}

static Token * CreateToken(treeNode_t * node, const size_t pos) {

    ASSERT(node);

    Token * new_token = (Token *)calloc(1, sizeof(Token));
    if (!new_token) return NULL;

    new_token->node = node;
    new_token->position = pos;

    return new_token;
}

err_t SetToken(Tokenizer * tkn, treeNode_t * node) {

    ASSERT(tkn);
    ASSERT(node);

    Token * new_token = CreateToken(node, tkn->cursor);
    if (!new_token) return ERR_CREATE_TOKEN;

    return PushToken(tkn, new_token);
}

static err_t PushToken(Tokenizer * tkn, const Token * token) {

    ASSERT(tkn);
    if (tkn->token_size > tkn->token_capacity) return ERR_PUSH_TOKEN;

    if (tkn->token_size >= tkn->token_capacity - 1) {

        Token * new_tokens = (Token *)realloc(tkn->tokens, tkn->token_capacity * 2);
        if (!new_tokens)
            return ERR_PUSH_TOKEN;
        
        tkn->tokens = new_tokens;
        tkn->token_capacity *= 2;
    }

    tkn->tokens[tkn->token_size] = *token;
    tkn->token_size++;

    return ERR_OK;
}

// err_t PopToken()

void SkipSpaces(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    while (isspace(**tkn->buffer)) {
        if (tkn->cursor > tkn->max_size)
            RETURN_ERROR(tkn);

        ++(*tkn->buffer);
        ++tkn->cursor;
    }
}

void ReturnSyntaxError(Tokenizer * tkn, const char * file,
                      const char * function, int line) {

    ASSERT(tkn);

    fprintf(stderr, BOLD_RED);
    fprintf(stderr, "In %s:%d (%s): \nSyntax error!!!\n", file, line, function);
    fprintf(stderr, "%s\n", *tkn->buffer - tkn->cursor);

    for (size_t i = 0; i < tkn->cursor; i++)
        fprintf(stderr, "~");

    fprintf(stderr, "^~~~~~~~~~~~\n");
    fprintf(stderr, RESET);
    abort();
}

// -------------------------------------------------------------
// PARSER
// -------------------------------------------------------------
/*
err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table) {

    ASSERT(buffer);
    ASSERT(*buffer);
    ASSERT(newTree);
    ASSERT(table);

    Tokenizer tkn = {.buffer = buffer, .cursor = 0, .max_size = strlen(*buffer), .table = table};

    treeNode_t * result = GetG(&tkn);
    SS(&tkn);
    CHECK_NODE(&tkn, result);

    *newTree = result;

    return ERR_OK;
}

err_t GetG(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    treeNode_t * result = GetE(tkn);
    CHECK_NODE(tkn, result);

    if (**tkn->buffer != FIN_SYM) {
        RETURN_ERROR(tkn);
    }

    ++(*tkn->buffer);
    ++tkn->cursor;
    return result;
}

err_t GetE(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    treeNode_t * val = GetT(tkn);

    while (**tkn->buffer == '+' ||
           **tkn->buffer == '-') {

        int op = **tkn->buffer;
        ++(*tkn->buffer);
        ++tkn->cursor;

        treeNode_t * val2 = GetT(tkn);

        if (op == '+')
            val = CREATE_ADD(val, val2);
        else
            val = CREATE_SUB(val, val2);
    }

    CHECK_NODE(tkn, val);

    return val;
}

err_t GetN(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    constValue_t val = 0;
    bool negative = false;

    if (**tkn->buffer == '-') {
        negative = true;
        ++(*tkn->buffer);
        ++tkn->cursor;
    }

    while ('0' <= **tkn->buffer && **tkn->buffer <= '9') {

        val = val * 10 + **tkn->buffer - '0';
        ++(*tkn->buffer);
        ++tkn->cursor;
    }

    if (negative)
        val *= -1;

    
    treeNode_t * new_node = CreateNode(NODE_CONST, MakeConstValue(val));
    if (!new_node) return ERR_CREATE_NODE;

    return SetToken(tkn, new_node);
}

err_t GetP(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    if (**tkn->buffer == '(') {

        ++(*tkn->buffer);
        ++tkn->cursor;
        treeNode_t * val = GetE(tkn);
        if (!val)
            RETURN_ERROR(tkn);

        if (**tkn->buffer != ')')
            RETURN_ERROR(tkn);

        ++(*tkn->buffer);
        ++tkn->cursor;
        return val;
    }

    if (isdigit(**tkn->buffer))
        return GetN(tkn);

    if (IsOperation(tkn))
        return GetMathF(tkn);

    return GetV(tkn);
}

err_t GetMathF(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    operValue_t id  = OP_NONE;
    size_t oper_len = 0;

    if (FindOperationId(&id, tkn) != ERR_OK)
        RETURN_ERROR(tkn);

    if (id == OP_NONE)
        RETURN_ERROR(tkn);

    oper_len = MATH_OPERATIONS[id].length;

    const Operation * oper = GetOperationInfo(id);
    if (!oper) return NULL;
    if (oper->nArgs != 1)
        // Maths functions with 2 args not supported
        RETURN_ERROR(tkn);

    (*tkn->buffer) += oper_len;
    tkn->cursor    += oper_len;

    if (**tkn->buffer != '(')
        RETURN_ERROR(tkn);

    ++(*tkn->buffer);
    ++(tkn->cursor);

    treeNode_t * argument = GetE(tkn);
    CHECK_NODE(tkn, argument);

    treeNode_t * func = CreateNode(NODE_OP, MakeOperValue(id));
    CHECK_NODE(tkn, func);
    if (AttachLeft(func, argument) != ERR_OK)
        return NULL;

    if (**tkn->buffer != ')')
        RETURN_ERROR(tkn);

    ++(*tkn->buffer);
    return func;
}

err_t GetV(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);

    char * var_name = NULL;
    int offset = 0;

    int count = sscanf(*tkn->buffer, "%m[A-Za-z_0-9] %n", &var_name, &offset);
    if (count != 1)
        RETURN_ERROR(tkn);

    *tkn->buffer += offset;
    tkn->cursor  += offset;

    varId_t newId = 0;
    if (RegisterVariable(tkn->table, var_name, &newId) != ERR_OK)
        RETURN_ERROR(tkn);

    return CreateNode(NODE_VAR, MakeVariableValue(newId));
}

err_t GetD(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);

    treeNode_t * val = GetP(tkn);

    if (**tkn->buffer == '^') {

        ++(*tkn->buffer);
        ++tkn->cursor;
        treeNode_t * exponent = GetP(tkn);
        if (!exponent) RETURN_ERROR(tkn);

        val = CREATE_DEG(val, exponent);
    }

    return val;
}

err_t GetT(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(*tkn->buffer);

    SS(tkn);
    treeNode_t * val = GetD(tkn);
    SS(tkn);

    while (**tkn->buffer == '*' ||
           **tkn->buffer == '/') {

        int op = **tkn->buffer;
        ++(*tkn->buffer);
        ++tkn->cursor;

        SS(tkn);
        treeNode_t * val2 = GetD(tkn);
        SS(tkn);

        if (op == '*')
            val = CREATE_MUL(val, val2);
        else {
            if (val2->type == NODE_CONST && val2->value.constVal == 0)
                RETURN_ERROR(tkn); // Math Error
            val = CREATE_DIV(val, val2);
        }
    }

    CHECK_NODE(tkn, val);

    return val;
}

bool IsOperation(const Tokenizer * tkn) {

    ASSERT(tkn);

    for (size_t i = 0; i < OP_COUNT; i++) {
        if (strncmp(*tkn->buffer, MATH_OPERATIONS[i].name, MATH_OPERATIONS[i].length) == 0) {
            return true;
        }
    }

    return false;
}

err_t FindOperationId(operValue_t * id, const Tokenizer * tkn) {

    ASSERT(id);
    ASSERT(tkn);

    for (size_t i = 0; i < OP_COUNT; i++) {
        if (strncmp(*tkn->buffer, MATH_OPERATIONS[i].name, MATH_OPERATIONS[i].length) == 0) {
            
            operValue_t new_id = GetOperationId(MATH_OPERATIONS[i].name, MATH_OPERATIONS[i].length);
            if (new_id == OP_NONE) return ERR_FIND_OBJECT;

            *id = new_id;
            return ERR_OK;
        }
    }

    return ERR_FIND_OBJECT;
}

*/