#ifndef TREE_DUMP_H
#define TREE_DUMP_H

#include "tree.h"
#include "../common/errors.h"

err_t PrepareHTML       (FILE ** stream);
err_t TreeDump          (FILE * stream, const treeNode_t * node, const NameTable * table);
err_t TreeDump          (FILE * stream, const treeNode_t * node, const VarTable * table);
err_t MakeGraphvizScript(FILE * stream, const treeNode_t * node, const NameTable * table);

#endif
