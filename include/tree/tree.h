#ifndef TREE
#define TREE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#include "../common/debug.h"
#include "../common/colors.h"
#include "../common/errors.h"

struct VarTable;
struct NameTable;

// #define?
#define NULL_CHILD  "#"

#define CONST_TYPE "%lg"
#define VAR_TYPE   "%c"

enum NODE_TYPES {
    NODE_OP,
    NODE_CONST,
    NODE_IDENTIFIER,
    NODE_SEPARATOR,
    NODE_KEYWORD,
    
    NODE_VAR,
    NODE_FUNCTION,
    NODE_CALL,

    NODE_NONE,
};

enum NODE_OPER {
    OP_ASSIGN,
    OP_LN,

    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_DEG,

    OP_SIN,
    OP_COS,
    OP_TG,
    OP_CTG,
    OP_ARCSIN,
    OP_ARCCOS,
    OP_ARCTG,
    OP_EXP,

    OP_COUNT,
    OP_NONE,

    OP_GT,
    OP_LT,
    OP_SQRT,
};

enum NODE_LEXEME {

    LEX_LBRACKET,
    LEX_RBRACKET,
    LEX_IF,
    LEX_WHILE,
    LEX_LN,
    LEX_ADD,
    LEX_SUB,
    LEX_MUL,
    LEX_DIV,
    LEX_POW,
    LEX_SIN,
    LEX_COS,
    LEX_TG,
    LEX_CTG,
    LEX_ARCSIN,
    LEX_ARCCOS,
    LEX_ARCTG,
    LEX_EXP,

    LEX_NONE,
};

enum KeyTypes {
    KW_IF,
    KW_WHILE,
    KW_FOR,
    KW_VAR,
    KW_ELSE,
    KW_RETURN,
    KW_FUNC,
    KW_PRINT,
    KW_INPUT,

    KW_UNKNOWN,
};

enum SeparatorTypes {
    SEP_LPAREN,
    SEP_RPAREN,
    SEP_SEMICOLON,

    SEP_LBRACE,
    SEP_RBRACE,
    SEP_COMMA,

    SEP_UNKNOWN,
};

typedef double         constValue_t;
typedef ssize_t        varId_t;
typedef ssize_t        funcId_t;
typedef NODE_OPER      operValue_t;
typedef KeyTypes       keyValue_t;
typedef ssize_t        nameId_t;
typedef SeparatorTypes sepValue_t;

union NodeValue {
    constValue_t constVal;
    varId_t      varVal;
    operValue_t  opVal;
    nameId_t     nameId;
    keyValue_t   keyVal;
    sepValue_t   sepVal;
};

typedef union NodeValue treeElem_t;

struct treeNode_t {

    enum NODE_TYPES type;
    treeElem_t value;
    
    treeNode_t * left;
    treeNode_t * right;
    treeNode_t * parent;

    bool isFictitious;
};

struct binTree {
    treeNode_t * ficPointer;
};

const enum NODE_TYPES TREE_POISON = NODE_NONE;

const size_t MAX_NODE_MESSAGE = 128;

const nameId_t ID_NOT_FOUND = -1;

treeNode_t * CreateTypeNode( NODE_TYPES type,
                             treeElem_t value,
                             treeNode_t * left,
                             treeNode_t * right);

// -------------------------------------------------
// DSL
// -------------------------------------------------

#define CREATE_MUL(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_MUL), left, right))
#define CREATE_DIV(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_DIV), left, right))
#define CREATE_SUB(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_SUB), left, right))
#define CREATE_ADD(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_ADD), left, right))
#define CREATE_DEG(left, right) (CreateTypeNode(NODE_OP, MakeOperValue(OP_DEG), left, right))
#define CREATE_LN(left)         (CreateTypeNode(NODE_OP, MakeOperValue(OP_LN),  left, NULL))
#define CREATE_SIN(left)        (CreateTypeNode(NODE_OP, MakeOperValue(OP_SIN), left, NULL))
#define CREATE_COS(left)        (CreateTypeNode(NODE_OP, MakeOperValue(OP_COS), left, NULL))

err_t TreeCtor(binTree * tree);
void  TreeDtor(binTree * tree);

struct treeNode_t * CreateNode(enum NODE_TYPES type, treeElem_t val);
// err_t DeleteNode(treeNode_t * node);

err_t SetNodeValue(treeNode_t * node, enum NODE_TYPES type, treeElem_t val);
err_t GetNodeValue(treeNode_t * node, enum NODE_TYPES * type, treeElem_t * val);

// struct treeNode_t * FindReplacementForDelete(treeNode_t * node);
// struct treeNode_t * GetReplacementNode(treeNode_t * node);

err_t AttachLeft (treeNode_t * parent, treeNode_t * child);
err_t AttachRight(treeNode_t * parent, treeNode_t * child);

err_t CheckAttachPossibility(const treeNode_t * parent, const treeNode_t * child);
err_t AddNumberNode(binTree * tree, treeElem_t number);

err_t DeleteSubTree(treeNode_t * node);
err_t UnlinkSubTree(treeNode_t * node);
size_t CountLeaves(const treeNode_t * node);

void NodeDump (FILE * stream, const treeNode_t * node, const NameTable * table);

err_t NodeVerify(const treeNode_t * node);
err_t TreeVerify(const binTree * tree);

treeNode_t * CopySubTree(const treeNode_t * node);

treeElem_t MakeConstValue(constValue_t value);
treeElem_t MakeVariableValue(varId_t value);
treeElem_t MakeOperValue(operValue_t value);
treeElem_t MakeSepValue(sepValue_t value);
treeElem_t MakeKeyValue(keyValue_t value);
treeElem_t MakeIdentifyValue(nameId_t value);

bool IsPoison(enum NODE_TYPES type);
bool IsRoot  (const treeNode_t * node);

#endif
