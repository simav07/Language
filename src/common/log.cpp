#include "../../include/common/log.h"
#include "../../include/common/debug.h"
#include "../../include/tree/tree_dump.h"

void PrintDifLogInfo(FILE * logStream, const treeNode_t * node, const VarTable * table,
                     const char * file, int line, const char * func) {

    ASSERT(logStream);
    ASSERT(node);
    ASSERT(file);
    ASSERT(func);

    // fprintf(logStream, "Now it is %s:%d, %s\n", file, line, func);
    HTML_MESSAGE(logStream, "Source: %s:%d, %s", file, line, func);
    TreeDump(logStream, node, table);
}

void PrintLogMessage(FILE * logStream, const char * message) {

    ASSERT(logStream);

}
