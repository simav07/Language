#include "../../include/backend/asm_dsl.h"
#include "../../include/backend/backend.h"
#include "../../include/common/file_io.h"
#include "../../include/frontend/frontend.h"

static const size_t MAX_ASM_COMMENT_LENGTH = 255;
static const size_t VIDEO_MEMORY_SIZE = 5000;

static err_t EmitBlock(const Codegen * codegen, const treeNode_t * block);
static err_t EmitCall(const Codegen * codegen, const treeNode_t * node);

static err_t PushParameters(const Codegen * codegen, const treeNode_t * param, const size_t max_count);

void CodegenDtor(Codegen * codegen) {

    if (!codegen) return;

    // The caller owns the stream, IR tables and shared label counter.
    *codegen = {};
}

static const Function * FindAsmFunction(const FunctionTable * table, nameId_t id) {

    for (size_t i = 0; i < table->size; i++) {
        if (table->functions[i].name_id == id) return &table->functions[i];
    }

    return NULL;
}

static err_t EmitVariable(const Codegen * codegen, nameId_t id, bool load) {

    const VariableTable * locals = codegen->locals;
    if (locals) {
        for (size_t i = 0; i < locals->size; i++) {
            const ParserVariable * var = &locals->variables[i];
            if (var->name_index != (size_t)id) continue;

            if (load) ASM_PUSH_FRAME(var->memory_offset);
            else      ASM_POP_FRAME(var->memory_offset);
            return ERR_OK;
        }
    }

    const VariableTable * globals = codegen->globals;
    for (size_t i = 0; i < globals->size; i++) {
        const ParserVariable * var = &globals->variables[i];
        if (var->name_index != (size_t)id) continue;

        if (load) ASM_PUSH_MEM(VIDEO_MEMORY_SIZE + var->memory_offset);
        else      ASM_POP_MEM(VIDEO_MEMORY_SIZE + var->memory_offset);
        return ERR_OK;
    }

    return ERR_NOT_NAME;
}

static void EmitCompare(const Codegen * codegen, operValue_t operation) {

    size_t label = (*codegen->next_label)++;
    if (operation == OP_GT) ASM_JA(".cmp%zu", label);
    else                    ASM_JB(".cmp%zu", label);

    ASM_PUSH("0");
    ASM_JUMP(".cend%zu", label);
    ASM_LABEL(".cmp%zu", label);
    ASM_PUSH("1");
    ASM_LABEL(".cend%zu", label);
}

static err_t EmitExpr(const Codegen * codegen, const treeNode_t * node) {

    if (!node) return ERR_GET_ORDER;

    if (node->type == NODE_CONST) {
        constValue_t value = node->value.constVal;
        if (!isfinite(value))
            return ERR_GET_CONST;

        ASM_PUSH("%d", (int)value);
        return ERR_OK;
    }

    if (node->type == NODE_IDENTIFIER)
        return EmitVariable(codegen, node->value.nameId, true);
    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_INPUT) {
        ASM_IN();
        return ERR_OK;
    }

    if (node->type == NODE_CALL) {
        IS_ERR_OK(EmitCall(codegen, node));
        ASM_PUSH_REG(AX);
        return ERR_OK;
    }

    if (node->type != NODE_OP) return ERR_COMMAND;

    operValue_t operation = node->value.opVal;
    if (operation == OP_SQRT) {
        IS_ERR_OK(EmitExpr(codegen, node->left));
        ASM_SQRT();
        return ERR_OK;
    }

    if ((operation < OP_ADD || operation > OP_DIV) &&
        operation != OP_GT && operation != OP_LT) return ERR_GET_OP;

    err_t leftStat = EmitExpr(codegen, node->left);
    IS_ERR_OK(leftStat);
    err_t rightStat = EmitExpr(codegen, node->right);
    IS_ERR_OK(rightStat);

    switch (operation) {
        case OP_ADD: ASM_ADD(); break;
        case OP_SUB: ASM_SUB(); break;
        case OP_MUL: ASM_MUL(); break;
        case OP_DIV: ASM_DIV(); break;
        case OP_GT:
        case OP_LT:  EmitCompare(codegen, operation); break;
        default: return ERR_GET_OP;
    }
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
    ASM_PUSH("0");
    ASM_JE(".if%zu", label);

    stat = EmitBlock(codegen, body);
    IS_ERR_OK(stat);

    if (!alternative) {
        ASM_LABEL(".if%zu", label);
        return ERR_OK;
    }

    ASM_JUMP(".end%zu", label);
    ASM_LABEL(".if%zu", label);
    stat = EmitBlock(codegen, alternative);
    IS_ERR_OK(stat);
    ASM_LABEL(".end%zu", label);
    return ERR_OK;
}

static err_t EmitWhile(const Codegen * codegen, const treeNode_t * node) {

    size_t label = (*codegen->next_label)++;
    ASM_LABEL(".while%zu", label);

    err_t stat = EmitExpr(codegen, node->left);
    IS_ERR_OK(stat);
    ASM_PUSH("0");
    ASM_JE(".wend%zu", label);

    stat = EmitBlock(codegen, node->right);
    IS_ERR_OK(stat);
    ASM_JUMP(".while%zu", label);
    ASM_LABEL(".wend%zu", label);
    return ERR_OK;
}

static void EmitComments(const Codegen * codegen, const treeNode_t * node) {

    const IRComments * comments = codegen->comments;

    for (size_t i = 0; i < comments->size; i++) {
        const Comment * comment = &comments->items[i];
        if (comment->node != node) continue;

        const char * text = comment->text;
        
        ASM(";%s", text);
    }
}

static err_t EmitStatement(const Codegen * codegen, const treeNode_t * node) {

    if (!node) return ERR_GET_ORDER;

    EmitComments(codegen, node);

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_IF)
        return EmitIf(codegen, node);

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_WHILE)
        return EmitWhile(codegen, node);

    if (node->type == NODE_CALL)
        return EmitCall(codegen, node);

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_INPUT) {
        IS_ERR_OK(EmitExpr(codegen, node));
        ASM_POP_REG(AX);
        return ERR_OK;
    }

    if (node->type == NODE_KEYWORD &&
        (node->value.keyVal == KW_RETURN || node->value.keyVal == KW_PRINT)) {
        err_t stat = EmitExpr(codegen, node->left);
        IS_ERR_OK(stat);
        if (node->value.keyVal == KW_PRINT) ASM_OUT();
        else {
            ASM_POP_REG(AX);
            ASM_RET();
        }
        return ERR_OK;
    }

    if (node->type == NODE_KEYWORD && node->value.keyVal == KW_VAR)
        node = node->left;

    if (node->type != NODE_OP || node->value.opVal != OP_ASSIGN ||
        !node->left || node->left->type != NODE_IDENTIFIER) return ERR_COMMAND;

    err_t stat = EmitExpr(codegen, node->right);
    IS_ERR_OK(stat);
    return EmitVariable(codegen, node->left->value.nameId, false);
}

static err_t EmitFunction(const Codegen * codegen, const treeNode_t * node) {

    // copypaste shift'a bx
    // stack might be buildig here

    nameId_t id = node->value.nameId;
    const Function * func = FindAsmFunction(codegen->funcs, id);
    if (!func) return ERR_FUNCTION_SET;

    Codegen local = *codegen;
    local.locals = func->local_table;

    ASM("");
    EmitComments(codegen, node);
    ASM_LABEL("%s", codegen->names->names[id].name);

    IS_ERR_OK(EmitBlock(&local, node->right));

    ASM_PUSH("0");
    ASM_POP_REG(AX);
    ASM_RET();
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

static err_t EmitCall(const Codegen * codegen, const treeNode_t * node) {

    ASSERT(node);
    ASSERT(codegen);
    if (node->type != NODE_CALL)
        return ERR_CALL;
    if (node->left && node->left->type != NODE_SEPARATOR)
        return ERR_PARAMS;

    nameId_t id = node->value.nameId;
    if ((size_t)id >= codegen->names->size) return ERR_CALL;
    const Function * function = FindAsmFunction(codegen->funcs, id);
    if (!function)
        return ERR_CALL;

    size_t offset = codegen->locals ? codegen->locals->size : 0;

    err_t stat = PushParameters(codegen, node->left, function->args_count);
    IS_ERR_OK(stat);

    ASM_SHIFT_BX(offset);
    
    for (size_t i = function->args_count; i > 0; i--) {
        ASM_POP_FRAME(i - 1);
    }

    ASM_CALL("%s", codegen->names->names[id].name);

    ASM_RESTORE_BX(offset);

    return ERR_OK;
}

static err_t PushParameters(const Codegen * codegen,
                            const treeNode_t * param, 
                            const size_t max_count   ) {

    ASSERT(codegen);

    size_t count = 0;
    
    for (; param; param = param->right) {
        if (count >= max_count) return ERR_PARAMS;

        err_t stat = EmitExpr(codegen, param->left);
        IS_ERR_OK(stat);
        count++;
    }

    return count == max_count ? ERR_OK : ERR_PARAMS;
}

static err_t PutParameters(const Codegen * codegen) {

    ASSERT(codegen);
    ASSERT(codegen->locals);
    ASSERT(codegen->locals->variables);

    ParserVariable * variables = codegen->locals->variables;
    size_t size = codegen->locals->size;

    for (size_t i = 0; i < size; i++) {
        fprintf(codegen->stream, "PUSH ");
        ASM_POP_FRAME(variables[i].memory_offset);
    }

    return ERR_OK;
}

static err_t EmitLibrary(FILE * stream, const char * filename) {

    ASSERT(stream);
    ASSERT(filename);

    FileStat source = {};
    IS_ERR_OK(ReadTxtFile(filename, "r", &source));

    int printStat = fprintf(stream, "\n%s\n", (const char *)source.text_ptr);
    free(source.text_ptr);

    if (printStat < 0) return ERR_FILEWRITE;

    return ERR_OK;
}

err_t EmitProgram(const Codegen * codegen, const binTree * tree) {

    ASSERT(codegen);
    ASSERT(tree);
    ASSERT(tree->ficPointer);

    const treeNode_t * root = tree->ficPointer->left;
    const NameTable * names = codegen->names;
    const Function * entry = NULL;

    ASM_PUSH("%zu", VIDEO_MEMORY_SIZE + codegen->globals->size);
    ASM_POP_REG(BX);

    for (const treeNode_t * seq = root; seq; seq = seq->right) {
        const treeNode_t * node = seq->left;
        if (!node) return ERR_GET_ORDER;

        if (node->type == NODE_FUNCTION) {
            nameId_t id = node->value.nameId;
            if (node->right && id >= 0 && (size_t)id < names->size &&
                strcmp(names->names[id].name, "Hogwarts") == 0)
                entry = FindAsmFunction(codegen->funcs, id);
        }
        else {
            err_t stat = EmitStatement(codegen, node);
            IS_ERR_OK(stat);
        }
    }

    if (!entry || entry->args_count != 0) return ERR_FUNCTION_SET;
    ASM_CALL("%s", codegen->names->names[entry->name_id].name);
    ASM_HLT();

    for (const treeNode_t * seq = root; seq; seq = seq->right) {
        const treeNode_t * node = seq->left;
        if (node->type != NODE_FUNCTION || !node->right) continue;

        err_t stat = EmitFunction(codegen, node);
        IS_ERR_OK(stat);
    }

    IS_ERR_OK(EmitLibrary(codegen->stream, "stdlib/graphics.asm"));

    return ERR_OK;
}

err_t CodegenCtor(Codegen * codegen, FILE * stream, const NameTable * names,
                  const VariableTable * globals, const FunctionTable * funcs,
                  const IRComments * comments, size_t * next_label) {

    ASSERT(codegen);
    ASSERT(stream);
    ASSERT(names);
    ASSERT(globals);
    ASSERT(funcs);
    ASSERT(comments);
    ASSERT(next_label);

    codegen->stream     = stream;
    codegen->globals    = globals;
    codegen->locals     = NULL;
    codegen->funcs      = funcs;
    codegen->names      = names;
    codegen->comments   = comments;
    codegen->next_label = next_label;

    return ERR_OK;
}
