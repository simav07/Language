#include "../../include/middle_end/optimizer.h"

static err_t FoldConstant(treeNode_t * node, constValue_t * result);

err_t OptimizeProgram(binTree * tree) {

    ASSERT(tree);
    ASSERT(tree->ficPointer);

    treeNode_t * root = tree->ficPointer->left;
    if (!root) return ERR_GET_ORDER;

    constValue_t result = 0;
    err_t stat = FoldConstant(root, &result);
    if (stat != ERR_OK && stat != ERR_FOLD) return stat;

    return NodeVerify(root);
}

static err_t FoldConstant(treeNode_t * node, constValue_t * result) {

    ASSERT(node);
    ASSERT(result);
    IS_ERR_OK(NodeVerify(node));

    treeNode_t * left  = node->left;
    treeNode_t * right = node->right;

    if (node->type == NODE_CONST) {
        *result = node->value.constVal;
        return ERR_OK;
    }

    if (node->type == NODE_OP && node->value.opVal != OP_ASSIGN) {

        if (!left) return ERR_CHILDS;

        constValue_t leftResult = 0;
        err_t leftStat = FoldConstant(left, &leftResult);
        if (leftStat != ERR_OK && leftStat != ERR_FOLD) return leftStat;

        constValue_t rightResult = 0;
        err_t rightStat = ERR_OK;
        if (right != NULL)
            rightStat = FoldConstant(right, &rightResult);
        if (rightStat != ERR_OK && rightStat != ERR_FOLD) return rightStat;

        if (leftStat != ERR_OK || rightStat != ERR_OK) return ERR_FOLD;
        if (node->value.opVal == OP_DIV) return ERR_FOLD;

        switch (node->value.opVal) {
            case OP_ADD: *result = leftResult + rightResult; break;
            case OP_SUB: *result = leftResult - rightResult; break;
            case OP_MUL: *result = leftResult * rightResult; break;
            case OP_GT:  *result = leftResult > rightResult; break;
            case OP_LT:  *result = leftResult < rightResult; break;
            default: return ERR_FOLD;
        }

        if (!right) return ERR_CHILDS;

        IS_ERR_OK(UnlinkSubTree(left));
        IS_ERR_OK(DeleteSubTree(left));
        IS_ERR_OK(UnlinkSubTree(right));
        IS_ERR_OK(DeleteSubTree(right));
        IS_ERR_OK(SetNodeValue(node, NODE_CONST, MakeConstValue(*result)));

        return ERR_OK;
    }

    // Statements and calls may contain constant expressions in either subtree.
    if (left) {
        err_t stat = FoldConstant(left, result);
        if (stat != ERR_OK && stat != ERR_FOLD) return stat;
    }
    if (right) {
        err_t stat = FoldConstant(right, result);
        if (stat != ERR_OK && stat != ERR_FOLD) return stat;
    }

    return ERR_FOLD;
}
