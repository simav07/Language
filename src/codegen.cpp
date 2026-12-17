#include "../include/frontend/frontend.h"
#include "../include/tree/tree.h"

struct Codegen {
    FILE * stream;
    const VariableTable * globals;
    const VariableTable * locals;
    size_t * next_label;
};

static err_t EmitBlock(const Codegen * codegen, const treeNode_t * block);

static const Function * FindAsmFunction(const FunctionTable * table, nameId_t id) {

    for (size_t i = 0; i < table->size; i++) {
        if (table->functions[i].name_id == id) return &table->functions[i];
    }

    return NULL;
}

static err_t EmitVariable(const Codegen * codegen, nameId_t id, const char * command) {

    const VariableTable * locals = codegen->locals;
    if (locals) {
        for (size_t i = 0; i < locals->size; i++) {
            const ParserVariable * var = &locals->variables[i];
            if (var->name_index != (size_t)id) continue;

            fprintf(codegen->stream, "%s [BX+%zu]\n", command, var->memory_offset);
            return ERR_OK;
        }
    }

    const VariableTable * globals = codegen->globals;
    for (size_t i = 0; i < globals->size; i++) {
        const ParserVariable * var = &globals->variables[i];
        if (var->name_index != (size_t)id) continue;

        fprintf(codegen->stream, "%s [%zu]\n", command, var->memory_offset);
        return ERR_OK;
    }

    return ERR_NOT_NAME;
}

static err_t EmitExpr(const Codegen * codegen, const treeNode_t * node) {

    if (!node) return ERR_GET_ORDER;

    if (node->type == NODE_CONST) {
        constValue_t value = node->value.constVal;
        if (!isfinite(value))
            return ERR_GET_CONST;

        fprintf(codegen->stream, "PUSH %d\n", (int)value);
        return ERR_OK;
    }

    if (node->type == NODE_IDENTIFIER)
        return EmitVariable(codegen, node->value.nameId, "PUSH");

    if (node->type != NODE_OP) return ERR_COMMAND;

    const char * command = NULL;
    switch (node->value.opVal) {
        case OP_ADD: command = "ADD"; break;
        case OP_SUB: command = "SUB"; break;
        case OP_MUL: command = "MUL"; break;
        case OP_DIV: command = "DIV"; break;
        default: return ERR_GET_OP;
    }

    err_t leftStat = EmitExpr(codegen, node->left);
    IS_ERR_OK(leftStat);
    err_t rightStat = EmitExpr(codegen, node->right);
    IS_ERR_OK(rightStat);

    fprintf(codegen->stream, "%s\n", command);
    return ERR_OK;
}

static err_t EmitIf(const Codegen * codegen, const treeNode_t * node) {

    const treeNode_t * body = node->right;
    const treeNode_t * alternative = NULL;
    if (body && body->type == NODE_KEYWORD && body->value.keyVal == KW_ELSE) {
        alternative = body->right;
        body = body->left;
    }

    size_t label = (*codegen->next_label)++;
    err_t stat = EmitExpr(codegen, node->left);
    IS_ERR_OK(stat);
    fprintf(codegen->stream, "PUSH 0\nJE :if%zu\n", label);

    stat = EmitBlock(codegen, body);
    IS_ERR_OK(stat);

    if (!alternative) {
        fprintf(codegen->stream, ":if%zu\n", label);
        return ERR_OK;
    }

    fprintf(codegen->stream, "JUMP :end%zu\n:if%zu\n", label, label);
    stat = EmitBlock(codegen, alternative);
    IS_ERR_OK(stat);
    fprintf(codegen->stream, ":end%zu\n", label);
    return ERR_OK;
}

static err_t EmitWhile(const Codegen * codegen, const treeNode_t * node) {

    size_t label = (*codegen->next_label)++;
    fprintf(codegen->stream, ":while%zu\n", label);

    err_t stat = EmitExpr(codegen, node->left);
    IS_ERR_OK(stat);
    fprintf(codegen->stream, "PUSH 0\nJE :wend%zu\n", label);

    stat = EmitBlock(codegen, node->right);
    IS_ERR_OK(stat);
    fprintf(codegen->stream, "JUMP :while%zu\n:wend%zu\n", label, label);
    return ERR_OK;
}

static err_t EmitStatement(const Codegen * codegen, const treeNode_t * node) {

    if (!node) return ERR_GET_ORDER;

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_IF)
        return EmitIf(codegen, node);

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_WHILE)
        return EmitWhile(codegen, node);

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_RETURN) {
        err_t stat = EmitExpr(codegen, node->left);
        IS_ERR_OK(stat);
        fprintf(codegen->stream, "RET\n");
        return ERR_OK;
    }

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_VAR)
        node = node->left;

    if (node->type != NODE_OP || node->value.opVal != OP_ASSIGN ||
        !node->left || node->left->type != NODE_IDENTIFIER) return ERR_COMMAND;

    err_t stat = EmitExpr(codegen, node->right);
    IS_ERR_OK(stat);
    return EmitVariable(codegen, node->left->value.nameId, "POP");
}

static err_t EmitFunction(const Codegen * codegen, const treeNode_t * node,
                          const FunctionTable * funcs) {

    nameId_t id = node->value.nameId;
    const Function * func = FindAsmFunction(funcs, id);
    if (!func) return ERR_FUNCTION_SET;

    Codegen local = *codegen;
    local.locals = func->local_table;

    fprintf(codegen->stream, "\n:f%zd\n", id);

    IS_ERR_OK(EmitBlock(&local, node->right));

    fprintf(codegen->stream, "PUSH 0\nRET\n");
    return ERR_OK;
}

static err_t EmitBlock(const Codegen * codegen, const treeNode_t * block) {

    ASSERT(codegen);
    ASSERT(block);

    if (!block || block->type  != NODE_SEPARATOR
        || block->value.sepVal != SEP_LBRACE)  return ERR_ASM_BLOCK;

    treeNode_t * semicolon = block->left;

    while (semicolon) {
        treeNode_t * statement = semicolon->left;
        if (!statement) return ERR_ASM_BLOCK;

        IS_ERR_OK(EmitStatement(codegen, statement));

        semicolon = semicolon->right;
    }

    return ERR_OK;
}

err_t EmitProgram(FILE * stream, const binTree * tree, const NameTable * names,
                  const VariableTable * globals, const FunctionTable * funcs) {

    ASSERT(stream);
    ASSERT(tree);
    ASSERT(tree->ficPointer);
    ASSERT(names);
    ASSERT(globals);
    ASSERT(funcs);

    size_t next_label = 0;
    Codegen codegen = {stream, globals, NULL, &next_label};
    const treeNode_t * root = tree->ficPointer->left;
    const Function * entry = NULL;

    for (const treeNode_t * seq = root; seq; seq = seq->right) {
        const treeNode_t * node = seq->left;
        if (!node) return ERR_GET_ORDER;

        if (node->type == NODE_FUNCTION) {
            nameId_t id = node->value.nameId;
            if (node->right && id >= 0 && (size_t)id < names->size &&
                strcmp(names->names[id].name, "main") == 0)
                entry = FindAsmFunction(funcs, id);
        }
        else {
            err_t stat = EmitStatement(&codegen, node);
            IS_ERR_OK(stat);
        }
    }

    if (!entry || entry->args_count != 0) return ERR_FUNCTION_SET;
    fprintf(stream, "PUSH %zu\nPOP BX\nCALL :f%zd\nHLT\n", globals->size, entry->name_id);

    for (const treeNode_t * seq = root; seq; seq = seq->right) {
        const treeNode_t * node = seq->left;
        if (node->type != NODE_FUNCTION || !node->right) continue;

        err_t stat = EmitFunction(&codegen, node, funcs);
        IS_ERR_OK(stat);
    }

    return ferror(stream) ? ERR_FILEWRITE : ERR_OK;
}
