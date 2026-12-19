#ifndef TREE_IO
#define TREE_IO

#include "tree.h"
#include "../common/errors.h"
#include "../differentiator/variables.h"
#include "../frontend/frontend.h"

#define LEN_LIMIT "127"

void PrintTreePrefix(FILE * stream, const treeNode_t * node, const NameTable * table);
void PrintTreeInfix(FILE * stream, const treeNode_t * node, const varTable_t * table);

err_t LoadTree(const char * filename, binTree * tree, varTable_t * table);

err_t FillBuffer(const char * filename, char ** buffer);

// err_t MakeTree(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree, varTable_t * table);

err_t ReadAST(const char ** buffer, treeNode_t * parent, treeNode_t ** newTree);

const char * ReadBuffer(const char * beginData, enum NODE_TYPES * type, treeElem_t * data, varTable_t * table);

err_t SetNodeData(const char * operBuffer, enum NODE_TYPES * type, treeElem_t * value, varTable_t * table);

void PrintNodeValue(FILE * stream, const treeNode_t * node, const NameTable * table);
void PrintNodeType(FILE * stream, const treeNode_t * node);

#endif
