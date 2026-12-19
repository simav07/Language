#include "../../include/tree/tree_io.h"
#include "../../include/common/file_io.h"
#include "../../include/differentiator/operations.h"
// #include "../include/variables.h"
#include "../../include/frontend/lexer.h"
#include "../../include/ir/ir.h"

#include <charconv>
#include <ctype.h>

static enum NODE_TYPES GetOperatorType(const char * operBuffer);
static err_t GetConstValue(const char * operBuffer, constValue_t * newValue);
static err_t GetOperValue(const char * operBuffer, operValue_t * newValue);
static const char * ReadASTValue(const char * buffer, enum NODE_TYPES * type, treeElem_t * value);

void PrintTreePrefix(FILE * stream, const treeNode_t * node, const NameTable * table) {

    ASSERT(stream);
    ASSERT(node);

    fprintf(stream, "(");
    PrintNodeValue(stream, node, table);

    if (node->left) PrintTreePrefix(stream, node->left, table);
    else            fprintf(stream, NULL_CHILD);
    
    if (node->right) PrintTreePrefix(stream, node->right, table);
    else             fprintf(stream, NULL_CHILD);

    fprintf(stream, ")");

}

void PrintTreeInfix(FILE * stream, const treeNode_t * node, const varTable_t * table) {

    ASSERT(stream);
    ASSERT(node);

    fprintf(stream, "(");
    ASSERT(0); // FIXME:
    // if (node->left) PrintTreePrefix(stream, node->left, table);
    // else            fprintf(stream, NULL_CHILD);
    
    // FIXME: !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    // PrintNodeValue(stream, node, table);

    // if (node->right) PrintTreePrefix(stream, node->right, table);
    // else             fprintf(stream, NULL_CHILD);

    fprintf(stream, ")");

}

err_t LoadTree(const char * filename, binTree * tree, varTable_t * table) {

    ASSERT(filename);
    ASSERT(tree);
    ASSERT(table);

    if (!tree->ficPointer) return ERR_FICT;
    
    if (tree->ficPointer != NULL &&
    (tree->ficPointer->left != NULL ||
     tree->ficPointer->right != NULL)) return ERR_OCCUPIED;

    char * buffer  = NULL;
    err_t fillStat = FillBuffer(filename, &buffer);
    IS_ERR_OK(fillStat);

    const char * cursor = buffer;

    treeNode_t * newRoot = NULL;
    
    // TODO: MAKETREE
    // err_t makeStat = MakeTree(&cursor, &newRoot, table);

    // if (makeStat != ERR_OK || !newRoot) {
    //     if (newRoot) {
    //         newRoot->parent = NULL;
    //         DeleteSubTree(newRoot);
    //     }
// 
    //     free(buffer);
    //     return ERR_RESTORE;
    // }

    tree->ficPointer->left = newRoot;

    free(buffer);
    return ERR_OK;
}

err_t FillBuffer(const char * filename, char ** buffer) {

    ASSERT(filename);
    ASSERT(buffer);
    
   FileStat treeOrder = {};

    if (!ReadTxtFile(filename, "r", &treeOrder)) return ERR_READ_DATA;
    
    *buffer = (char *)treeOrder.text_ptr;
    
    free(treeOrder.index);
    return ERR_OK;
}

// const char * buffer = "(\"30\"(\"10\"##)(\"20\"##))";

err_t MakeTree(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree, varTable_t * table) {

    ASSERT(buffer);
    ASSERT(*buffer);
    ASSERT(newTree);
    ASSERT(parent);

    *newTree = NULL;

    if (**buffer == '#') {
        (*buffer)++;
        return ERR_OK;
    }

    treeNode_t * newSubTree = NULL;

    if (**buffer == '(') {
    
        treeElem_t newValue = {};
        enum NODE_TYPES type = NODE_NONE;
        const char * nextPtr = ReadBuffer(*buffer + 1, &type, &newValue, table);
        if (!nextPtr) return ERR_GET_ORDER;
        *buffer = nextPtr;

        treeNode_t * newNode = CreateNode(type, newValue);
        if (!newNode) return ERR_MAKE_NODE;

        treeNode_t * leftSubTree  = NULL;
        treeNode_t * rightSubTree = NULL;

        err_t leftStat = MakeTree(buffer, newNode, &leftSubTree, table);
        if (leftStat != ERR_OK) {
            DeleteSubTree(newNode);
            return leftStat;
        }
        newNode->left = leftSubTree;
        
        err_t rightStat = MakeTree(buffer, newNode, &rightSubTree, table);
        if (rightStat != ERR_OK) {
            DeleteSubTree(newNode);
            return rightStat;
        }
        
        newNode->left   = leftSubTree;
        newNode->right  = rightSubTree;
        newSubTree      = newNode;
    }

    if (newSubTree && **buffer == ')') {
        (*buffer)++;
        newSubTree->parent = parent;
        *newTree = newSubTree;
        return ERR_OK;
    }

    if (newSubTree) DeleteSubTree(newSubTree);
    
    ASSERT(*buffer);
    return ERR_RESTORE;
} 

err_t ReadAST(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree) {

    ASSERT(buffer);
    ASSERT(*buffer);
    ASSERT(newTree);

    *newTree = NULL;

    while (isspace((unsigned char)**buffer)) (*buffer)++;

    if (**buffer == '#') {
        (*buffer)++;
        return ERR_OK;
    }

    if (**buffer != '(') return ERR_RESTORE;

    treeElem_t newValue = {};
    enum NODE_TYPES type = NODE_NONE;
    const char * nextPtr = ReadASTValue(*buffer + 1, &type, &newValue);
    if (!nextPtr) return ERR_GET_ORDER;
    *buffer = nextPtr;

    treeNode_t * newNode = CreateNode(type, newValue);
    if (!newNode) return ERR_MAKE_NODE;

    err_t leftStat = ReadAST(buffer, newNode, &newNode->left);
    if (leftStat != ERR_OK) {
        DeleteSubTree(newNode);
        return leftStat;
    }

    err_t rightStat = ReadAST(buffer, newNode, &newNode->right);
    if (rightStat != ERR_OK) {
        DeleteSubTree(newNode);
        return rightStat;
    }

    while (isspace((unsigned char)**buffer)) (*buffer)++;

    if (**buffer != ')') {
        DeleteSubTree(newNode);
        return ERR_RESTORE;
    }

    (*buffer)++;
    newNode->parent = parent;
    *newTree = newNode;
    return ERR_OK;
}

static const char * ReadASTValue(const char * buffer, enum NODE_TYPES * type, treeElem_t * value) {

    char nodeData[MAX_NODE_MESSAGE] = "";
    int offset = 0;
    if (sscanf(buffer, "\"%" LEN_LIMIT "[^\"]\"%n", nodeData, &offset) != 1 || offset == 0)
        return NULL;

    const char * nextPtr = buffer + offset;
    char * end = NULL;

    if (strcmp(nodeData, "CONST") == 0) {
        value->constVal = strtod(nextPtr, &end);
        if (end == nextPtr) return NULL;

        *type = NODE_CONST;
        return end;
    }

    char * data = strchr(nodeData, ':');
    if (!data) return NULL;
    *data++ = '\0';

    if (strcmp(nodeData, "SEP") == 0) {
        if (data[0] == '\0' || data[1] != '\0') return NULL;

        for (size_t i = 0; i < SEPARATORS_SIZE; i++) {
            if (data[0] != SEPARATORS[i].symbol) continue;

            *type = NODE_SEPARATOR;
            value->sepVal = SEPARATORS[i].type;
            return nextPtr;
        }

        return NULL;
    }

    while (isspace((unsigned char)*data)) data++;
    if (*data == '+' && isdigit((unsigned char)data[1])) data++;

    nameId_t id = 0;
    const char * dataEnd = data + strlen(data);
    auto readStat = std::from_chars(data, dataEnd, id);
    if (readStat.ec != std::errc{} || readStat.ptr != dataEnd || id < 0)
        return NULL;

    if (strcmp(nodeData, "OP") == 0) {
        if (id >= OP_COUNT && id != OP_GT && id != OP_LT && id != OP_SQRT) return NULL;
        *type = NODE_OP;
        value->opVal = (operValue_t)id;
    }
    else if (strcmp(nodeData, "KEYWORD") == 0) {
        if (id >= KW_UNKNOWN) return NULL;
        *type = NODE_KEYWORD;
        value->keyVal = (keyValue_t)id;
    }
    else {
        if (strcmp(nodeData, "IDENT") == 0)      *type = NODE_IDENTIFIER;
        else if (strcmp(nodeData, "FUNC") == 0)  *type = NODE_FUNCTION;
        else if (strcmp(nodeData, "CALL") == 0)  *type = NODE_CALL;
        else return NULL;

        value->nameId = id;
    }

    return nextPtr;
}

const char * ReadBuffer(const char * beginData, enum NODE_TYPES * type, treeElem_t * data, varTable_t * table) {

    ASSERT(beginData);
    ASSERT(type);
    ASSERT(data);

    char buffer[MAX_NODE_MESSAGE] = "";
    int offset = 0;
    err_t readStat = sscanf(beginData, "\"%" LEN_LIMIT "[^\"]\"%n", buffer, &offset);
    if (readStat != 1) return NULL;

    err_t setStat = SetNodeData(buffer, type, data, table);
    if (setStat != ERR_OK) {
        *type = TREE_POISON;
        return NULL;
    }

    return beginData + offset;
}

err_t SetNodeData(const char * operBuffer, enum NODE_TYPES * type, treeElem_t * value, varTable_t * table) {

    ASSERT(operBuffer);
    ASSERT(value);
    ASSERT(type);

    enum NODE_TYPES newType = GetOperatorType(operBuffer);
    treeElem_t newData = {};

    switch (newType) {

        case (NODE_CONST): {
            constValue_t newValue = 0;
            err_t getStat = GetConstValue(operBuffer, &newValue);
            IS_ERR_OK(getStat);
            newData.constVal = newValue;
            break;
        }

        case (NODE_VAR): {
            err_t registerStat = RegisterVariable(table, operBuffer, &newData.varVal);
            IS_ERR_OK(registerStat);
            break;
        }

        case (NODE_OP): {
            operValue_t newValue = OP_ADD;
            err_t getStat = GetOperValue(operBuffer, &newValue);
            IS_ERR_OK(getStat);
            newData.opVal = newValue;
            break;
        }

        default: return ERR_OP;
    }

    *value = newData;
    *type = newType;
    return ERR_OK;
}

static enum NODE_TYPES GetOperatorType(const char * operBuffer) {

    ASSERT(operBuffer);

    operValue_t operValue = OP_ADD;
    if (GetOperValue(operBuffer, &operValue) == ERR_OK) return NODE_OP;

    constValue_t constValue = 0;
    if (GetConstValue(operBuffer, &constValue) == ERR_OK) return NODE_CONST;

    if (*operBuffer == '\0' || (*operBuffer >= '0' && *operBuffer <= '9')) return NODE_NONE;

    const size_t nameLength = strspn(operBuffer,
                                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                    "abcdefghijklmnopqrstuvwxyz_0123456789");
    return operBuffer[nameLength] == '\0' ? NODE_VAR : NODE_NONE;
}

static err_t GetConstValue(const char * operBuffer, constValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    constValue_t value = 0;
    int offset = 0;
    int count = sscanf(operBuffer, CONST_TYPE "%n", &value, &offset);
    if (count != 1 || operBuffer[offset] != '\0') return ERR_GET_CONST;

    *newValue = value;

    return ERR_OK;
}

static err_t GetOperValue(const char * operBuffer, operValue_t * newValue) {

    ASSERT(operBuffer);
    ASSERT(newValue);

    for (int i = 0; i < OP_COUNT; i++) {
        const Operation * oper = GetOperationInfo((enum NODE_OPER)i);
        if (oper && strcmp(operBuffer, oper->symbol) == 0) {
            *newValue = (enum NODE_OPER)i;
            return ERR_OK;
        }
    }

    return ERR_GET_OP;
}

void PrintNodeValue(FILE * stream, const treeNode_t * node, const NameTable *) {

    ASSERT(stream);
    ASSERT(node);

    fprintf(stream, "\"");

    switch (node->type) {

        case (NODE_CONST):
            fprintf(stream, "CONST\"%.17g", node->value.constVal);
            return;

        case (NODE_CALL):
            fprintf(stream, "CALL:%zd", node->value.nameId);
            break;

        case (NODE_FUNCTION):
            fprintf(stream, "FUNC:%zd", node->value.nameId);
            break;

        case (NODE_IDENTIFIER):
            fprintf(stream, "IDENT:%zd", node->value.nameId);
            break;

        case (NODE_KEYWORD):
            fprintf(stream, "KEYWORD:%d", node->value.keyVal);
            break;

        case (NODE_OP):
            fprintf(stream, "OP:%d", node->value.opVal);
            break;

        case (NODE_SEPARATOR):
            fprintf(stream, "SEP:%c", SEPARATORS[node->value.sepVal].symbol);
            break;

        default:
            fprintf(stream, "INVALID_TYPE"); break;
    }

    fprintf(stream, "\"");
}

void PrintNodeType(FILE * stream, const treeNode_t * node) {

    ASSERT(node);
    ASSERT(stream);

    switch (node->type) {

        case (NODE_CONST):
            fprintf(stream, "NODE_CONST");
            break;

        case (NODE_IDENTIFIER): {
            
            fprintf(stream, "NODE_IDENTIFIER");
            break;
        }

        case (NODE_KEYWORD):
            fprintf(stream, "NODE_KEYWORD");
            break;

        case (NODE_FUNCTION):
            fprintf(stream, "NODE_FUNCTION");
            break;

        case (NODE_CALL):
            fprintf(stream, "NODE_CALL");
            break;

        case (NODE_OP):
            fprintf(stream, "NODE_OPER");
            break;

        case (NODE_SEPARATOR):
            fprintf(stream, "NODE_SEPARATOR");
            break;

        default:
            fprintf(stream, "INVALID_TYPE"); break;
    }
}
