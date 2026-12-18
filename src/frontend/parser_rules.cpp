#include "../../include/frontend/frontend.h"

#define EXPECTED(parser, message) do {          \
    PrintSyntaxError((parser), (message));      \
    return NULL;                                \
} while (0)

static treeNode_t * GetGlobalStatement(Parser * parser);
static treeNode_t * GetStatement(Parser * parser);
treeNode_t * GetVar   (Parser * parser);
treeNode_t * GetA     (Parser * parser);
treeNode_t * GetIf    (Parser * parser);
treeNode_t * GetWhile (Parser * parser);
treeNode_t * GetBlock (Parser * parser);
treeNode_t * GetFunc  (Parser * parser);
treeNode_t * GetParams(Parser * parser);
treeNode_t * GetCall  (Parser * parser);
treeNode_t * GetArgs  (Parser * parser);
treeNode_t * GetReturn(Parser * parser);
treeNode_t * GetPrint(Parser * parser);
treeNode_t * GetInput(Parser * parser);

treeNode_t * GetE(Parser * parser);
treeNode_t * GetSum(Parser * parser);
treeNode_t * GetT(Parser * parser);
treeNode_t * GetP(Parser * parser);
treeNode_t * GetD(Parser * parser);
treeNode_t * GetF(Parser * parser);
treeNode_t * GetV(Parser * parser);
treeNode_t * GetN(Parser * parser);

treeNode_t * GetG(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size)
        EXPECTED(parser, "'spell' or 'accio'");

    treeNode_t * root = NULL;
    treeNode_t * current = NULL;

    while (parser->cursor < parser->max_size) {

        size_t first_token = parser->cursor;
        treeNode_t * node = GetGlobalStatement(parser);
        if (!node) return NULL;
        parser->tokens[first_token].statement = node;
        parser->tokens[parser->cursor - 1].statement_end = node;

        treeNode_t * sequence = CreateTypeNode(NODE_SEPARATOR, 
                                MakeSepValue(SEP_SEMICOLON), node, NULL);
        if (!sequence) return NULL;

        if (!root)
            root = sequence;
        else if (AttachRight(current, sequence) != ERR_OK)
            return NULL;

        current = sequence;
    }

    return root;
}

static treeNode_t * GetGlobalStatement(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor >= parser->max_size) return NULL;
    if (IsKeyword(parser, KW_FUNC)) return GetFunc(parser);
    if (!IsKeyword(parser, KW_VAR)) EXPECTED(parser, "'spell' or 'accio'");

    treeNode_t * node = GetVar(parser);
    if (!node) return NULL;
    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_SEMICOLON))
        EXPECTED(parser, "'!' after statement");

    GetNextNode(parser);
    return node;
}

static treeNode_t * GetStatement(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor >= parser->max_size) return NULL;

    if (IsKeyword(parser, KW_IF))     return GetIf(parser);
    if (IsKeyword(parser, KW_WHILE))  return GetWhile(parser);

    treeNode_t * node = NULL;

    if (IsKeyword(parser, KW_RETURN))
        node = GetReturn(parser);
    else if (IsKeyword(parser, KW_PRINT))
        node = GetPrint(parser);
    else if (IsKeyword(parser, KW_INPUT))
        node = GetInput(parser);
    else if (IsKeyword(parser, KW_VAR))
        node = GetVar(parser);
    else if (IsNodeType(parser, NODE_IDENTIFIER)) {

        if (parser->cursor + 1 >= parser->max_size) {
            GetNextNode(parser);
            EXPECTED(parser, "'imperio' or '(' after identifier");
        }

        treeNode_t * next = parser->tokens[parser->cursor + 1].node;

        if (next->type == NODE_SEPARATOR && next->value.sepVal == SEP_LPAREN)
            node = GetCall(parser);
        else
            node = GetA(parser);
    }
    else EXPECTED(parser, "statement");

    if (!node) return NULL;
    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_SEMICOLON))
        EXPECTED(parser, "'!' after statement");

    GetNextNode(parser);

    return node;
}

treeNode_t * GetVar(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * var = GetNextNode(parser);
    treeNode_t * assignment = GetA(parser);
    if (!assignment) return NULL;

    if (AttachLeft(var, assignment) != ERR_OK) return NULL;

    treeNode_t * variable = assignment->left;
    if (!variable) return NULL;

    if (RegisterVariable(parser, variable) != ERR_OK)
        return NULL;

    return var;
}

treeNode_t * GetA(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * var = GetV(parser);
    if (!var) EXPECTED(parser, "identifier");
    if (parser->cursor == parser->max_size || !IsOperator(parser, OP_ASSIGN))
        EXPECTED(parser, "'imperio' after identifier");

    treeNode_t * operation = GetNextNode(parser);
    treeNode_t * value     = GetE(parser);
    if (!value) return NULL;

    if (AttachLeft(operation, var) != ERR_OK)    return NULL;
    if (AttachRight(operation, value) != ERR_OK) return NULL;

    return operation;
}

treeNode_t * GetIf(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * node = GetNextNode(parser);

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after 'revelio'");
    GetNextNode(parser);

    treeNode_t * condition = GetE(parser);
    if (!condition) return NULL;

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
        EXPECTED(parser, "')' after condition");
    GetNextNode(parser);

    treeNode_t * body = GetBlock(parser);
    if (!body) return NULL;

    if (parser->cursor < parser->max_size && IsKeyword(parser, KW_ELSE)) {

        treeNode_t * branch = GetNextNode(parser);
        treeNode_t * alternative = GetBlock(parser);
        if (!alternative) return NULL;

        if (AttachLeft(branch, body) != ERR_OK) return NULL;
        if (AttachRight(branch, alternative) != ERR_OK) return NULL;

        body = branch;
    }

    if (AttachLeft(node, condition) != ERR_OK) return NULL;
    if (AttachRight(node, body) != ERR_OK) return NULL;

    return node;
}

treeNode_t * GetWhile(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * node = GetNextNode(parser);

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after 'timeturner'");
    GetNextNode(parser);

    treeNode_t * condition = GetE(parser);
    if (!condition) return NULL;

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
        EXPECTED(parser, "')' after condition");
    GetNextNode(parser);

    treeNode_t * body = GetBlock(parser);
    if (!body) return NULL;

    if (AttachLeft(node, condition) != ERR_OK) return NULL;
    if (AttachRight(node, body) != ERR_OK) return NULL;

    return node;
}

treeNode_t * GetBlock(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LBRACE)) EXPECTED(parser, "'alohomora'");

    treeNode_t * block = GetNextNode(parser);
    treeNode_t * current = NULL;

    while (parser->cursor < parser->max_size && !IsSeparator(parser, SEP_RBRACE)) {

        size_t first_token = parser->cursor;
        treeNode_t * node = GetStatement(parser);
        if (!node) return NULL;
        parser->tokens[first_token].statement = node;
        parser->tokens[parser->cursor - 1].statement_end = node;

        treeNode_t * sequence = CreateTypeNode(NODE_SEPARATOR, MakeSepValue(SEP_SEMICOLON), node, NULL);
        if (!sequence) return NULL;

        if (!current) {
            if (AttachLeft(block, sequence) != ERR_OK) return NULL;
        }
        else if (AttachRight(current, sequence) != ERR_OK)
            return NULL;

        current = sequence;
    }

    if (parser->cursor == parser->max_size) EXPECTED(parser, "'colloportus'");

    GetNextNode(parser);

    return block;
}

treeNode_t * GetFunc(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * func = GetNextNode(parser);
    treeNode_t * name = GetV(parser);
    if (!name) EXPECTED(parser, "function name");

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after function name");
    GetNextNode(parser);

    if (parser->cursor == parser->max_size) EXPECTED(parser, "parameter or ')'");

    treeNode_t * params = NULL;

    if (!IsSeparator(parser, SEP_RPAREN)) {
        params = GetParams(parser);
        if (!params) return NULL;
    }

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
        EXPECTED(parser, "')' after parameters");
    GetNextNode(parser);

    CHECK_ERR_OK(SetNodeValue(func, NODE_FUNCTION, 
                     MakeIdentifyValue(name->value.nameId)), NULL);

    if (params && AttachLeft(func, params) != ERR_OK) return NULL;
    if (parser->cursor == parser->max_size) EXPECTED(parser, "'!' or 'alohomora'");

    if (IsSeparator(parser, SEP_SEMICOLON)) {
        CHECK_ERR_OK(RegisterFunction(parser, name, params), NULL);
        GetNextNode(parser);
        return func;
    }

    if (!IsSeparator(parser, SEP_LBRACE)) 
        EXPECTED(parser, "'!' or 'alohomora'");
    Function * declared = GetFunctionStruct(parser, func);
    if (!declared) 
        EXPECTED(parser, "function declaration before definition");
    if (declared->args_count != CountArgs(params))
        EXPECTED(parser, "parameter count matching declaration");
    if (declared->isDefined) {
        fprintf(stderr, BOLD_RED "Function '%s' already defined" RESET "\n",
                parser->name_table->names[declared->name_id].name);
        return NULL;
    }

    CHECK_ERR_OK(SetFunctionEnter(parser, func), NULL);

    VariableTable * locals = parser->current_func->local_table;
    const size_t initial_size = locals->size;
    if (RegisterParams(parser, params) != ERR_OK) {
        locals->size = initial_size;
        SetFunctionOut(parser);
        return NULL;
    }

    treeNode_t * body = GetBlock(parser);
    SetFunctionOut(parser);
    if (!body || AttachRight(func, body) != ERR_OK) {
        locals->size = initial_size;
        return NULL;
    }

    declared->isDefined = true;
    return func;
}

treeNode_t * GetParams(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size || IsSeparator(parser, SEP_RPAREN)) return NULL;

    treeNode_t * root = NULL;
    treeNode_t * current = NULL;

    do {
        treeNode_t * param = GetV(parser);
        if (!param) EXPECTED(parser, "parameter name");

        if (!root)
            root = param;
        else if (AttachRight(current, param) != ERR_OK)
            return NULL;

        current = param;

        if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_COMMA))
            break;
        GetNextNode(parser);

    } while (true);

    return root;
}

treeNode_t * GetCall(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * call = GetV(parser);
    if (!call) return NULL;

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after function name");
    GetNextNode(parser);

    if (parser->cursor == parser->max_size) EXPECTED(parser, "argument or ')'");

    treeNode_t * args = NULL;
    if (!IsSeparator(parser, SEP_RPAREN)) {
        args = GetArgs(parser);
        if (!args) return NULL;
    }

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
        EXPECTED(parser, "')' after arguments");
    GetNextNode(parser);

    if (SetNodeValue(call, NODE_CALL, MakeIdentifyValue(call->value.nameId)) != ERR_OK)
        return NULL;
    if (args && AttachLeft(call, args) != ERR_OK) return NULL;

    return call;
}

treeNode_t * GetArgs(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size || IsSeparator(parser, SEP_RPAREN)) return NULL;

    treeNode_t * root = NULL;
    treeNode_t * current = NULL;

    do {
        treeNode_t * arg = GetE(parser);
        if (!arg) return NULL;

        treeNode_t * item = CreateTypeNode(NODE_SEPARATOR, MakeSepValue(SEP_COMMA), arg, NULL);
        if (!item) return NULL;

        if (!root)
            root = item;
        else if (AttachRight(current, item) != ERR_OK)
            return NULL;

        current = item;

        if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_COMMA)) break;
        GetNextNode(parser);

    } while (true);

    return root;
}

treeNode_t * GetReturn(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * node = GetNextNode(parser);
    treeNode_t * value = GetE(parser);
    if (!value) return NULL;

    if (AttachLeft(node, value) != ERR_OK) return NULL;

    return node;
}

treeNode_t * GetInput(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * node = GetNextNode(parser);
    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after 'Imputus'");
    GetNextNode(parser);

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
        EXPECTED(parser, "')' after '('");
    GetNextNode(parser);

    return node;
}

treeNode_t * GetPrint(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * node = GetNextNode(parser);
    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after 'sonorus'");

    treeNode_t * value = GetP(parser);
    if (!value || AttachLeft(node, value) != ERR_OK) return NULL;

    return node;
}

treeNode_t * GetE(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * val = GetSum(parser);
    if (!val) return NULL;

    while (parser->cursor < parser->max_size &&
           (IsOperator(parser, OP_GT) || IsOperator(parser, OP_LT))) {

        treeNode_t * operation = GetNextNode(parser);
        treeNode_t * val2 = GetSum(parser);
        if (!val2) return NULL;

        if (AttachLeft(operation, val) != ERR_OK) return NULL;
        if (AttachRight(operation, val2) != ERR_OK) return NULL;

        val = operation;
    }

    return val;
}

treeNode_t * GetSum(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * val = GetT(parser);
    if (!val) return NULL;

    while (parser->cursor < parser->max_size &&
           (IsOperator(parser, OP_ADD) || IsOperator(parser, OP_SUB))) {

        treeNode_t * operation = GetNextNode(parser);
        treeNode_t * val2 = GetT(parser);
        if (!val2) return NULL;

        if (AttachLeft(operation, val) != ERR_OK) return NULL;
        if (AttachRight(operation, val2) != ERR_OK) return NULL;

        val = operation;
    }

    return val;
}

treeNode_t * GetT(Parser * parser) {

    PARSER_ASSERT(parser);

    treeNode_t * val = GetD(parser);
    if (!val) return NULL;

    while (parser->cursor < parser->max_size &&
           (IsOperator(parser, OP_MUL) || IsOperator(parser, OP_DIV))) {

        treeNode_t * operation = GetNextNode(parser);
        treeNode_t * val2 = GetD(parser);
        if (!val2) return NULL;

        if (AttachLeft(operation, val) != ERR_OK) return NULL;
        if (AttachRight(operation, val2) != ERR_OK) return NULL;

        val = operation;
    }

    return val;
}

treeNode_t * GetD(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor < parser->max_size && IsOperator(parser, OP_SUB)) {

        treeNode_t * operation = GetNextNode(parser);
        treeNode_t * value = GetD(parser);
        if (!value) return NULL;

        treeNode_t * zero = CreateNode(NODE_CONST, MakeConstValue(0));
        if (!zero) return NULL;

        if (AttachLeft(operation, zero) != ERR_OK) return NULL;
        if (AttachRight(operation, value) != ERR_OK) return NULL;

        return operation;
    }

    treeNode_t * val = GetP(parser);
    if (!val) return NULL;

    if (parser->cursor < parser->max_size && IsOperator(parser, OP_DEG)) {

        treeNode_t * operation = GetNextNode(parser);
        treeNode_t * exponent = GetD(parser);
        if (!exponent) return NULL;

        if (AttachLeft(operation, val) != ERR_OK) return NULL;
        if (AttachRight(operation, exponent) != ERR_OK) return NULL;

        return operation;
    }

    return val;
}

treeNode_t * GetP(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size) EXPECTED(parser, "expression");

    if (IsSeparator(parser, SEP_LPAREN)) {

        GetNextNode(parser);
        treeNode_t * val = GetE(parser);
        if (!val) return NULL;

        if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
            EXPECTED(parser, "')' after expression");
        GetNextNode(parser);

        return val;
    }

    if (IsKeyword(parser, KW_INPUT)) return GetInput(parser);
    if (IsNodeType(parser, NODE_CONST)) return GetN(parser);
    if (IsNodeType(parser, NODE_OP))    return GetF(parser);

    if (IsNodeType(parser, NODE_IDENTIFIER)) {

        if (parser->cursor + 1 < parser->max_size) {
            treeNode_t * next = parser->tokens[parser->cursor + 1].node;
            if (next->type == NODE_SEPARATOR && next->value.sepVal == SEP_LPAREN)
                return GetCall(parser);
        }

        return GetV(parser);
    }

    EXPECTED(parser, "expression");
}

treeNode_t * GetF(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size || !IsNodeType(parser, NODE_OP)) return NULL;

    treeNode_t * func = GetCurrentNode(parser);

    switch (func->value.opVal) {
        case OP_SQRT:
        case OP_LN:    
        case OP_EXP:
        case OP_SIN:   
        case OP_COS:
        case OP_TG:    
        case OP_CTG:
        case OP_ARCSIN: 
        case OP_ARCCOS: 
        case OP_ARCTG:
            break;
        default:
            EXPECTED(parser, "expression");
    }

    GetNextNode(parser);

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_LPAREN))
        EXPECTED(parser, "'(' after function name");
    GetNextNode(parser);

    treeNode_t * argument = GetE(parser);
    if (!argument) return NULL;

    if (parser->cursor == parser->max_size || !IsSeparator(parser, SEP_RPAREN))
        EXPECTED(parser, "')' after expression");
    GetNextNode(parser);

    if (AttachLeft(func, argument) != ERR_OK) return NULL;

    return func;
}

treeNode_t * GetV(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size || !IsNodeType(parser, NODE_IDENTIFIER)) return NULL;

    return GetNextNode(parser);
}

treeNode_t * GetN(Parser * parser) {

    PARSER_ASSERT(parser);

    if (parser->cursor == parser->max_size || !IsNodeType(parser, NODE_CONST)) return NULL;

    return GetNextNode(parser);
}
