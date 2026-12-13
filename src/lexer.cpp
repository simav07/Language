#include <ctype.h>

#include "../include/backend.h"

struct OperParams {
    const char * name;
    size_t length;
};

const char FIN_SYM = '$';

const size_t MIN_TOKENS_QUANTITY = 20;

#define RETURN_ERROR(tkn) ReturnSyntaxError(tkn, __FILE__, __PRETTY_FUNCTION__, __LINE__)

#define CHECK_NODE(tkn, node)  if (!(node)) \
                                    RETURN_ERROR(tkn)

#define TKN_ASSERT(tkn) ASSERT(tkn);            \
                        ASSERT(tkn->buffer);    \
                        ASSERT(*tkn->buffer);   \
                        ASSERT(tkn->tokens); 

#define SS(tkn) SkipSpaces(tkn)

const size_t MAX_EXPR_LENGTH = 128;

static Token * CreateToken(treeNode_t * node, const size_t pos);

// err_t MakeTree(const char ** buffer, treeNode_t ** newTree, varTable_t * table);

void SkipSpaces(Tokenizer * tkn);

// Get lexemes
static void WaitAll(Tokenizer * tkn);
static void ReadNumber(Tokenizer * tkn);
static void ReadIdentifier(Tokenizer * tkn);
static void ReadOperator(Tokenizer * tkn);
static void ReadSeparator(Tokenizer * tkn);
static void GetKeyword(Tokenizer * tkn, KeyTypes key_type);
static void GetIdentifier(Tokenizer * tkn, const char * name);


static err_t PushToken(Tokenizer * tkn, const Token * token);

KeyTypes FindKeyword(const char * word);
SeparatorTypes FindSeparator(const char symbol);

err_t FindOperationId(operValue_t * id, const Tokenizer * tkn);

err_t RegisterIdentifier(NameTable * table, const char * name, nameId_t * id);

static bool IsSeparator(const char symbol);
static bool IsOperator(const char * word);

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

void RunTokenizer(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    tkn->state = WAIT_ALL;

    while ( tkn->state != STATE_END &&
            tkn->state != STATE_ERROR ) {

        switch(tkn->state) {

            case (WAIT_ALL):
                WaitAll(tkn);
                break;

            case (READ_IDENTIFIER):
                ReadIdentifier(tkn);
                break;

            case (READ_OPERATOR):
                ReadOperator(tkn);
                break;

            case (READ_SEPARATOR):
                ReadSeparator(tkn);
                break;

            case (READ_NUMBER):
                ReadNumber(tkn);
                break;

            case (STATE_ERROR): RETURN_ERROR(tkn);
            
            case (STATE_END):   return;

            default: ASSERT(0);
        }

    }
}

// ----------------------------------------------
// States
// ----------------------------------------------

static void WaitAll(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    SS(tkn);

    const char * curr_lexeme = *tkn->buffer;

    if (isdigit(*curr_lexeme)) {
        tkn->state = READ_NUMBER;
        return;
    }

    if (IsOperator(curr_lexeme)) {
        tkn->state = READ_OPERATOR;
        return;
    }

    if (IsSeparator(*curr_lexeme)) {
        tkn->state = READ_SEPARATOR;
        return;
    }

    if (isalpha(*curr_lexeme)) {
        tkn->state = READ_IDENTIFIER;
        return;
    }

    if (*curr_lexeme == FIN_SYM) {
        tkn->state = STATE_END;
        return;
    }

    tkn->state = STATE_ERROR;
}

static void ReadIdentifier(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    char * name = NULL;
    int offset = 0;

    int count = sscanf(*tkn->buffer, "%m[A-Za-z_0-9] %n", &name, &offset);
    if (count != 1)
        RETURN_ERROR(tkn);

    *tkn->buffer += offset;
    tkn->cursor  += offset;

    treeNode_t * new_node = NULL;

    KeyTypes key_type = FindKeyword(name);

    if (key_type != KW_UNKNOWN) {
        GetKeyword(tkn, key_type);
        return;
    }

    GetIdentifier(tkn, name);
}

static void GetIdentifier(Tokenizer * tkn, const char * name) {

    TKN_ASSERT(tkn);
    ASSERT(name);

    nameId_t newId = 0;

    err_t reg_stat = RegisterIdentifier(tkn->table, name, &newId);
    if (reg_stat != ERR_OK)
       RETURN_ERROR(tkn);

    treeNode_t * new_node = CreateNode(NODE_IDENTIFIER, MakeIdentifyValue(newId));
    if (!new_node)
       RETURN_ERROR(tkn);

    err_t set_state = SetToken(tkn, new_node);

    if (set_state != ERR_OK)
        tkn->state = STATE_ERROR;
    else
        tkn->state = WAIT_ALL;
}

static void ReadOperator(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    const char * word = *tkn->buffer;

    operValue_t opId = OP_NONE;

    for (size_t i = 0; i < OPERATORS_SIZE; i++) {
        
        size_t offset = strlen(OPERATORS[i].name);

        if (strncmp(word, OPERATORS[i].name, offset) == 0) {
            opId = OPERATORS[i].operation;

            (*tkn->buffer) += offset;   
            tkn->cursor    += offset;
            break;
        }
    }

    treeNode_t * new_node = CreateNode(NODE_OP, MakeOperValue(opId));
    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    tkn->state = WAIT_ALL;
    if (SetToken(tkn, new_node) != ERR_OK)
        tkn->state = STATE_ERROR;
}

static void ReadSeparator(Tokenizer * tkn) {

    TKN_ASSERT(tkn);

    SeparatorTypes type = FindSeparator(**tkn->buffer);

    treeNode_t * new_node = CreateNode(NODE_SEPARATOR, MakeSepValue(type));
    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    tkn->state = WAIT_ALL;

    if (SetToken(tkn, new_node) != ERR_OK) {
        tkn->state = STATE_ERROR;
        return;
    }
    
    ++(*tkn->buffer);
    ++tkn->cursor;
}

static void ReadNumber(Tokenizer * tkn) {

    ASSERT(tkn);
    ASSERT(tkn->buffer);
    ASSERT(*tkn->buffer);
    ASSERT(tkn->tokens);

    int offset = 0;
    constValue_t value = 0;

    int count = sscanf(*tkn->buffer, "" CONST_TYPE " %n",
                                        &value, &offset);
    if (count != 1) {
        tkn->state = STATE_ERROR;
        return;
    }

    (*tkn->buffer) += offset;
    tkn->cursor += offset;

    treeNode_t * new_node = CreateNode(NODE_CONST, MakeConstValue(value));
    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    tkn->state = WAIT_ALL;

    err_t set_stat = SetToken(tkn, new_node);
    if (set_stat != ERR_OK)
        tkn->state = STATE_ERROR;
}

static void GetKeyword(Tokenizer * tkn, KeyTypes key_type) {

    TKN_ASSERT(tkn);

    treeNode_t * new_node = CreateNode(NODE_KEYWORD, MakeKeyValue(key_type));
    tkn->state = WAIT_ALL;

    if (!new_node) {
        tkn->state = STATE_ERROR;
        return;
    }

    err_t set_stat = SetToken(tkn, new_node);

    if (set_stat != ERR_OK)
        tkn->state = STATE_ERROR;
    else
        tkn->state = WAIT_ALL;
}

// -----------------------------------------------------------
// GETTERS
// -----------------------------------------------------------

KeyTypes FindKeyword(const char * word) {

    ASSERT(word);

    for (size_t i = 0; i < KEYWORDS_SIZE; i++) {
        if (strcmp(word, KEYWORDS[i].name) == 0)
            return KEYWORDS[i].type;
    }

    return KW_UNKNOWN;
}

SeparatorTypes FindSeparator(const char symbol) {

    switch (symbol) {
        case ('('): return SEP_LPAREN;
        case (')'): return SEP_RPAREN;
        case (';'): return SEP_SEMICOLON;

        default:    return SEP_UNKNOWN;
    }
}

static bool IsSeparator(const char symbol) {

    switch (symbol) {
        case ('('):
        case (')'):
        case (';'):
            return true;
    }

    return false;
}

static bool IsOperator(const char * word) {

    ASSERT(word);

    for (size_t i = 0; i < OPERATORS_SIZE; i++) {
        if (strncmp(word, OPERATORS[i].name, strlen(OPERATORS[i].name)) == 0)
            return true;
    }

    return false;
}

err_t RegisterIdentifier(NameTable * table, const char * name, nameId_t * id) {

    ASSERT(table);

    if (FindIdentifierName(table, name, id)) return ERR_OK;

    if (table->size == table->capacity) {
        if (table->capacity > SIZE_MAX / sizeof(*table->names) / 2) return ERR_MEMORY;
        size_t capacity = table->capacity * 2;
        char ** new_table = (char **)realloc(table->names, capacity * sizeof(*table->names));
        if (!new_table) return ERR_MEMORY;

        table->names = new_table;
        table->capacity = capacity;
    }

    char * nameCopy = strdup(name);
    if (!nameCopy) return ERR_MEMORY;

    table->names[table->size] = nameCopy;
    *id = table->size;
    table->size++;

    return ERR_OK;
}

err_t TokenizerCtor(Tokenizer * tkn, const char ** source, NameTable * table) {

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

        Token * new_tokens = (Token *)realloc(tkn->tokens,
                                              sizeof(Token) * tkn->token_capacity * 2);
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

    char * name = NULL;
    int offset = 0;

    int count = sscanf(*tkn->buffer, "%m[A-Za-z_0-9] %n", &name, &offset);
    if (count != 1)
        RETURN_ERROR(tkn);

    *tkn->buffer += offset;
    tkn->cursor  += offset;

    varId_t newId = 0;
    if (RegisterVariable(tkn->table, name, &newId) != ERR_OK)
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