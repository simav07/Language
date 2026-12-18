#include <direct.h>
#include <errno.h>
#include <ctype.h>
#include "../include/ir.h"
#include "../include/file_io.h"
#include "../include/frontend/frontend.h"
#include "../include/tree/tree_io.h"

const char * IR_FOLDER = "IR";

const char * IR_AST_TITLE   = "#AST:";
const char * IR_NAMES_TITLE = "#NAMES:";
const char * IR_VARS_TITLE  = "#VARS:";
const char * IR_FUNCS_TITLE = "#FUNCTIONS:";
const char * IR_COMMENTS_TITLE = "#COMMENTS:";

const char * IR_NODE_IDENT   = "IDENT";
const char * IR_NODE_KEYWORD = "KEYWORD";
const char * IR_NODE_CONST   = "CONST";
const char * IR_NODE_OP      = "OP";

/*

AST: (#AST)

node:  ("IDENT:<nameId_t>"##)
    |  ("OP:<opVal_t>"##)
    |  ("KEYWORD:<keyVal_t>"##)
    |  ("CALL:<nameId_t>"##)
    |  ("FUNC:<nameId_t>"##)
    |  ("CONST"<double>##)

NameTable: (#NAMES)
<nameId_t>:<name (const char *)>;

Variables format: (#VARS)
<nameId_t>:<global | local>:<'-1' | funcId_t>;  

Functions format: (#FUNCTIONS)
<nameId_t>:<args>:<locals_count>;

*/

err_t PreapareIR(FILE ** stream, const char * ir_name) {

    ASSERT(stream);
    ASSERT(ir_name);

    int create_folder = _mkdir(IR_FOLDER);
    if (create_folder != 0 && errno != EEXIST)
        return ERR_FOLD;

    size_t str_length = strlen(IR_FOLDER) + strlen(ir_name) + 2;
    char source_path[str_length] = "";
    int sn_stat = snprintf(source_path, str_length, 
                           "%s\\%s", IR_FOLDER, ir_name);
    if (sn_stat > str_length || sn_stat < 0)
        return ERR_FILEOPEN;

    FILE * file = fopen(source_path, "w");
    if (!file)
        return ERR_FILEOPEN;

    *stream = file;

    return ERR_OK;
}

void PrintNamesIR(FILE * stream, NameTable * table);
void PrintVariablesIR(FILE * stream, const Parser * parser);
void PrintFuncsIR(FILE * stream, const FunctionTable * table);
static void PrintCommentsIR(FILE * stream, const treeNode_t * root, const Parser * parser);

err_t WriteProgramIR(FILE * stream, const binTree * tree, const Parser * parser) {

    ASSERT(tree);
    PARSER_ASSERT(parser);

    fprintf(stream, "%s\n", IR_AST_TITLE);

    PrintTreePrefix(stream, tree->ficPointer->left, parser->name_table);

    fprintf(stream, "\n%s\n", IR_NAMES_TITLE);

    PrintNamesIR(stream, parser->name_table);

    fprintf(stream, "\n%s\n", IR_VARS_TITLE);

    PrintVariablesIR(stream, parser);

    fprintf(stream, "\n%s\n", IR_FUNCS_TITLE);

    PrintFuncsIR(stream, parser->func_table);

    PrintCommentsIR(stream, tree->ficPointer->left, parser);

    return ERR_OK;
}

void PrintNamesIR(FILE * stream, NameTable * table) {

    ASSERT(stream);
    ASSERT(table);

    size_t size = table->size;

    for (size_t i = 0; i < size; i++) {
        fprintf(stream, "%zu:<%s>\n", i, table->names[i].name);
    }
}

void PrintVariablesIR(FILE * stream, const Parser * parser) {

    ASSERT(stream);
    PARSER_ASSERT(parser);

    const VariableTable * globals = parser->var_table;
    for (size_t i = 0; i < globals->size; i++) {
        fprintf(stream, "%zu:global:-1;\n", globals->variables[i].name_index);
    }

    const FunctionTable * funcs = parser->func_table;
    for (size_t i = 0; i < funcs->size; i++) {
        const Function * func = &funcs->functions[i];
        const VariableTable * locals = func->local_table;

        for (size_t j = 0; j < locals->size; j++) {
            fprintf(stream, "%zu:local:%zd;\n",
                locals->variables[j].name_index, func->name_id);
        }
    }
}

void PrintFuncsIR(FILE * stream, const FunctionTable * table) {

    ASSERT(stream);
    ASSERT(table);

    for (size_t i = 0; i < table->size; i++) {
        const Function * func = &table->functions[i];
        fprintf(stream, "%zd:%zu:%zu;\n", func->name_id,
                func->args_count, func->local_table->size);
    }
}

static bool FindCommentNode(const treeNode_t * node, const treeNode_t * target, size_t * id) {

    if (!node) return false;
    if (node == target) return true;

    (*id)++;
    return FindCommentNode(node->left, target, id) || FindCommentNode(node->right, target, id);
}

static void PrintCommentsIR(FILE * stream, const treeNode_t * root, const Parser * parser) {

    bool printed_title = false;
    for (size_t i = 0; i < parser->comment_size; i++) {
        const Comment * comment = &parser->comments[i];
        size_t id = 0;
        if (!comment->node || !FindCommentNode(root, comment->node, &id)) continue;

        if (!printed_title) {
            fprintf(stream, "\n%s\n", IR_COMMENTS_TITLE);
            printed_title = true;
        }

        fprintf(stream, "%zu:%s\n", id, comment->text);
    }
}

static Function * FindIRFunction(FunctionTable * funcs, funcId_t id) {

    for (size_t i = 0; i < funcs->size; i++) {
        if (funcs->functions[i].name_id == id) return &funcs->functions[i];
    }

    return NULL;
}

static err_t ReadNamesIR(StringInfo * lines, size_t count, NameTable * names) {

    names->capacity = count;
    names->names = (Name *)calloc(count, sizeof(Name));
    if (count && !names->names) return ERR_MEMORY;

    for (size_t i = 0; i < count; i++) {
        char * line = lines[i].index;
        size_t length = lines[i].length;
        if (!length) continue;

        size_t id = 0;
        int offset = 0;
        if (sscanf(line, "%zu:<%n", &id, &offset) != 1 || offset == 0 ||
            id != names->size || length <= (size_t)offset || line[length - 1] != '>')
            return ERR_READ_DATA;

        line[length - 1] = '\0';
        char * name = strdup(line + offset);
        if (!name) return ERR_MEMORY;

        names->names[names->size++].name = name;
    }

    return ERR_OK;
}

static err_t ReadFuncsIR(const StringInfo * lines, size_t count, size_t name_count,
                         size_t var_count, FunctionTable * funcs) {

    funcs->capacity = count;
    funcs->functions = (Function *)calloc(count, sizeof(Function));
    if (count && !funcs->functions) return ERR_MEMORY;

    for (size_t i = 0; i < count; i++) {
        const char * line = lines[i].index;
        if (!*line) continue;

        funcId_t id = 0;
        size_t args = 0, locals_count = 0;
        int offset = 0;
        if (sscanf(line, "%zd:%zu:%zu;%n", &id, &args, &locals_count, &offset) != 3 ||
            offset == 0 || line[offset] || id < 0 || (size_t)id >= name_count ||
            locals_count > var_count || FindIRFunction(funcs, id))
            return ERR_READ_DATA;

        Function * func = &funcs->functions[funcs->size++];
        func->name_id = id;
        func->args_count = args;
        func->local_table = (VariableTable *)calloc(1, sizeof(VariableTable));
        if (!func->local_table) return ERR_MEMORY;

        func->local_table->capacity = locals_count;
        func->local_table->variables = (ParserVariable *)calloc(locals_count, sizeof(ParserVariable));
        if (locals_count && !func->local_table->variables) return ERR_MEMORY;
    }

    return ERR_OK;
}

static err_t ReadVariablesIR(const StringInfo * lines, size_t count, size_t name_count,
                             VariableTable * globals, FunctionTable * funcs) {

    globals->capacity = count;
    globals->variables = (ParserVariable *)calloc(count, sizeof(ParserVariable));
    if (count && !globals->variables) return ERR_MEMORY;

    for (size_t i = 0; i < count; i++) {
        const char * line = lines[i].index;
        if (!*line) continue;

        size_t id = 0;
        char scope[7] = "";
        funcId_t owner_id = -1;
        int offset = 0;
        if (sscanf(line, "%zu:%6[a-z]:%zd;%n", &id, scope, &owner_id, &offset) != 3 ||
            offset == 0 || line[offset] || id >= name_count)
            return ERR_READ_DATA;

        Function * owner = NULL;
        VariableTable * table = globals;
        if (strcmp(scope, "local") == 0) {
            owner = FindIRFunction(funcs, owner_id);
            if (!owner) return ERR_FUNCTION_SET;
            table = owner->local_table;
        }
        else if (strcmp(scope, "global") != 0 || owner_id != -1) return ERR_READ_DATA;

        if (table->size >= table->capacity) return ERR_READ_DATA;
        table->variables[table->size] = {id, table->size, owner == NULL, owner};
        table->size++;
    }

    for (size_t i = 0; i < funcs->size; i++) {
        const VariableTable * locals = funcs->functions[i].local_table;
        if (locals->size != locals->capacity) return ERR_READ_DATA;
    }

    return ERR_OK;
}

static const treeNode_t * FindIRNode(const treeNode_t * node, size_t * id) {

    if (!node || *id == 0) return node;

    (*id)--;
    const treeNode_t * found = FindIRNode(node->left, id);
    return found ? found : FindIRNode(node->right, id);
}

static err_t ReadCommentsIR(const StringInfo * lines, size_t count,
                            const treeNode_t * root, IRComments * comments) {

    comments->items = (Comment *)calloc(count, sizeof(Comment));
    if (count && !comments->items) return ERR_MEMORY;

    for (size_t i = 0; i < count; i++) {
        const char * line = lines[i].index;
        if (!*line) continue;

        size_t id = 0;
        int offset = 0;
        if (!isdigit(*line) ||
            sscanf(line, "%zu:%n", &id, &offset) != 1 || offset == 0)
            return ERR_READ_DATA;

        const treeNode_t * node = FindIRNode(root, &id);
        if (!node) return ERR_READ_DATA;

        char * text = strdup(line + offset);
        if (!text) return ERR_MEMORY;

        comments->items[comments->size++] = {text, 0, 0, node};
    }

    return ERR_OK;
}

void FreeIRComments(IRComments * comments) {

    for (size_t i = 0; i < comments->size; i++) free(comments->items[i].text);
    free(comments->items);
    *comments = {};
}

static size_t FindIRTitle(const StringInfo * lines, size_t count, const char * title) {

    for (size_t i = 0; i < count; i++) {
        if (strcmp(lines[i].index, title) == 0) return i;
    }

    return count;
}

static err_t ReadIRTables(char * buffer, const treeNode_t * root, NameTable * names,
                           VariableTable * globals, FunctionTable * funcs, IRComments * comments) {

    size_t capacity = CountElems(buffer, '\n') + 1;
    StringInfo * lines = (StringInfo *)calloc(capacity, sizeof(StringInfo));
    if (!lines) return ERR_MEMORY;

    size_t count = StringsParser(buffer, '\n', lines);
    size_t vars = FindIRTitle(lines, count, IR_VARS_TITLE);
    size_t functions = FindIRTitle(lines, count, IR_FUNCS_TITLE);
    size_t comment_start = FindIRTitle(lines, count, IR_COMMENTS_TITLE);
    err_t stat = ERR_READ_DATA;

    if (vars > 0 && vars < functions && functions < comment_start &&
        strcmp(lines[0].index, IR_NAMES_TITLE) == 0) {
        stat = ERR_OK;
        if (comment_start < count)
            stat = ReadCommentsIR(lines + comment_start + 1, count - comment_start - 1, root, comments);
        if (stat == ERR_OK)
            stat = ReadNamesIR(lines + 1, vars - 1, names);
        if (stat == ERR_OK)
            stat = ReadFuncsIR(lines + functions + 1, comment_start - functions - 1,
                               names->size, functions - vars - 1, funcs);
        if (stat == ERR_OK)
            stat = ReadVariablesIR(lines + vars + 1, functions - vars - 1, names->size, globals, funcs);
    }

    free(lines);
    return stat;
}

static void ClearIRTables(NameTable * names, VariableTable * globals, FunctionTable * funcs) {

    for (size_t i = 0; i < names->size; i++) free(names->names[i].name);
    free(names->names);
    free(globals->variables);

    for (size_t i = 0; i < funcs->size; i++) {
        VariableTable * locals = funcs->functions[i].local_table;
        if (!locals) continue;
        free(locals->variables);
        free(locals);
    }
    free(funcs->functions);
}

err_t ReadProgramIR(const char * filename, binTree * tree, NameTable * names,
                    VariableTable * globals, FunctionTable * funcs, IRComments * comments) {

    ASSERT(filename);
    ASSERT(tree);
    ASSERT(names);
    ASSERT(globals);
    ASSERT(funcs);
    ASSERT(comments);

    if (tree->ficPointer || names->names || globals->variables || funcs->functions || comments->items)
        return ERR_OCCUPIED;

    FileStat source = {};
    err_t stat = ReadTxtFile(filename, "r", &source);
    IS_ERR_OK(stat);

    const char * cursor = (const char *)source.text_ptr;
    size_t title_len = strlen(IR_AST_TITLE);
    stat = ERR_READ_DATA;
    if (strncmp(cursor, IR_AST_TITLE, title_len) == 0) {
        cursor += title_len;
        stat = TreeCtor(tree);
        if (stat == ERR_OK)
            stat = ReadAST(&cursor, tree->ficPointer, &tree->ficPointer->left);
        if (stat == ERR_OK) {
            while (isspace((unsigned char)*cursor)) cursor++;
            stat = ReadIRTables((char *)cursor, tree->ficPointer->left, names, globals, funcs, comments);
        }
    }
    free(source.text_ptr);

    if (stat != ERR_OK) {
        TreeDtor(tree);
        ClearIRTables(names, globals, funcs);
        FreeIRComments(comments);
        return stat;
    }

    for (const treeNode_t * seq = tree->ficPointer->left; seq; seq = seq->right) {
        const treeNode_t * node = seq->left;
        if (!node || node->type != NODE_FUNCTION || !node->right) continue;

        Function * func = FindIRFunction(funcs, node->value.nameId);
        if (func) func->isDefined = true;
    }

    return ERR_OK;
}
