#include "../../include/common/array.h"
#include "../../include/tree/tree_dump.h"
#include "../../include/tree/tree_io.h"

#include <time.h>
#include <filesystem>

static const size_t MAX_PATH_LEN = 256;
static const size_t MIN_DUMP_CAPACITY = 16;
const size_t MAX_NAME_LEN        = 64;

static char pictureFolder[MAX_PATH_LEN] = "build/dumps/graphs";

static err_t GeneratePictureName(char * pictureName, size_t length, size_t count, const char * name);
static err_t GetPicturePath     (const char * folder, const char * name, char * path, size_t length);
static err_t GetObjectGraph     (const treeNode_t * node, const char * picturePath, const NameTable * table);
static void  InsertObjectGraph  (FILE * stream, const char * picturePath);
static err_t WriteTextDump      (FILE * stream, const treeNode_t * node, const NameTable * table);

struct nodeArray_t {

    const treeNode_t ** data;
    size_t size;
    size_t capacity;
};

static size_t FindNode(const nodeArray_t * nodes, const treeNode_t * node) {

    ASSERT(nodes);

    for (size_t i = 0; i < nodes->size; i++) {
        if (nodes->data[i] == node) return i;
    }

    return nodes->size;
}

static err_t AddDumpNode(nodeArray_t * nodes, const treeNode_t * node) {

    ASSERT(nodes);

    if (node == NULL || FindNode(nodes, node) != nodes->size) return ERR_OK;

    if (nodes->size == nodes->capacity) {

        const treeNode_t ** data = (const treeNode_t **)ArrayResize(nodes->data, nodes->size, &nodes->capacity,
                                                              sizeof(*nodes->data), MIN_DUMP_CAPACITY);
        if (data == NULL) return ERR_MEMORY;

        nodes->data = data;
    }

    nodes->data[nodes->size++] = node;

    return ERR_OK;
}

static err_t CollectNodes(const treeNode_t * node, nodeArray_t * nodes) {

    ASSERT(nodes);

    err_t addStat = AddDumpNode(nodes, node);
    IS_ERR_OK(addStat);

    for (size_t i = 0; i < nodes->size; i++) {

        const treeNode_t * left  = nodes->data[i]->left;
        const treeNode_t * right = nodes->data[i]->right;

        addStat = AddDumpNode(nodes, left);
        IS_ERR_OK(addStat);
        addStat = AddDumpNode(nodes, right);
        IS_ERR_OK(addStat);
    }

    return ERR_OK;
}

err_t PrepareHTML(FILE ** stream) {

    ASSERT(stream);
    if (stream == NULL) return ERR_HTML;
    *stream = NULL;

    std::error_code error;
    std::filesystem::create_directories("build/dumps/html", error);
    if (error) return ERR_HTML;
    std::filesystem::create_directories("build/dumps/graphs", error);
    if (error) return ERR_HTML;

    time_t now = time(NULL);
    struct tm * date = localtime(&now);
    if (date == NULL) return ERR_HTML;

    static size_t reportCount = 0;
    char reportName[MAX_PATH_LEN] = "";
    int printStat = 0;
    while (true) {
        printStat = snprintf(reportName, sizeof(reportName),
                             "%04d%02d%02d_%02d%02d%02d_%zu",
                             date->tm_year + 1900, date->tm_mon + 1, date->tm_mday,
                             date->tm_hour, date->tm_min, date->tm_sec,
                             reportCount++);
        if (printStat < 0 || (size_t)printStat >= sizeof(reportName)) return ERR_SNPRINTF;

        err_t pathStat = GetPicturePath("build/dumps/graphs", reportName, pictureFolder, sizeof(pictureFolder));
        IS_ERR_OK(pathStat);
        if (std::filesystem::create_directories(pictureFolder, error)) break;
        if (error) return ERR_HTML;
    }

    char htmlPath[MAX_PATH_LEN] = "";
    printStat = snprintf(htmlPath, sizeof(htmlPath), "build/dumps/html/%s.html", reportName);
    if (printStat < 0 || (size_t)printStat >= sizeof(htmlPath)) return ERR_SNPRINTF;

    *stream = fopen(htmlPath, "w");
    if (*stream == NULL) return ERR_FILEOPEN;

    fprintf(*stream, "<pre>\n");

    return ERR_OK;
}

static err_t GeneratePictureName(char * pictureName, size_t length, size_t count, const char * name) {

    ASSERT(pictureName);
    ASSERT(name);

    int printStat = snprintf(pictureName, length, "%s_%zu.png", name, count);
    if (printStat < 0 || (size_t)printStat >= length) return ERR_SNPRINTF;

    return ERR_OK;
}

static err_t GetPicturePath(const char * folder, const char * name, char * path, size_t length) {

    ASSERT(folder);
    ASSERT(name);
    ASSERT(path);

    int printStat = snprintf(path, length, "%s/%s", folder, name);
    if (printStat < 0 || (size_t)printStat >= length) return ERR_SNPRINTF;

    return ERR_OK;
}

err_t TreeDump(FILE * stream, const treeNode_t * node, const NameTable * table) {

    ASSERT(stream);
    if (stream == NULL) return ERR_FILEOPEN;

    static size_t nextDump = 0;
    size_t count = nextDump++;
    char pictureName[MAX_PATH_LEN] = "";
    char picturePath[MAX_PATH_LEN] = "";

    err_t nameStat = GeneratePictureName(pictureName, sizeof(pictureName), count, "tree");
    IS_ERR_OK(nameStat);
    err_t pathStat = GetPicturePath(pictureFolder, pictureName, picturePath, sizeof(picturePath));
    IS_ERR_OK(pathStat);
    std::error_code error;
    std::filesystem::create_directories(pictureFolder, error);
    if (error) return ERR_HTML;

    fprintf(stream, "</pre>\n<details>\n<summary>Node Dump</summary>\n<pre>\n");
    err_t textStat = WriteTextDump(stream, node, table);
    fprintf(stream, "</pre>\n</details>\n<pre>\n");
    IS_ERR_OK(textStat);
    if (ferror(stream)) return ERR_FILEWRITE;

    err_t graphStat = GetObjectGraph(node, picturePath, table);
    if (graphStat != ERR_OK) {
        fprintf(stream, "\nGRAPH ERROR: %d\n\n", graphStat);
        fflush(stream);
        return graphStat;
    }

    InsertObjectGraph(stream, picturePath);
    fprintf(stream, "\n\n");

    if (ferror(stream)) return ERR_FILEWRITE;
    return ERR_OK;
}

err_t TreeDump(FILE * stream, const treeNode_t * node, const VarTable *) {

    return TreeDump(stream, node, static_cast<const NameTable *>(nullptr));
}

static err_t GetObjectGraph(const treeNode_t * node, const char * picturePath, const NameTable * table) {

    ASSERT(picturePath);

    char scriptPath[MAX_PATH_LEN + 8] = "";
    int printStat = snprintf(scriptPath, sizeof(scriptPath), "%s.dot", picturePath);
    if (printStat < 0 || (size_t)printStat >= sizeof(scriptPath)) return ERR_SNPRINTF;

    FILE * stream = fopen(scriptPath, "w");
    if (stream == NULL) return ERR_FILEOPEN;

    err_t scriptStat = MakeGraphvizScript(stream, node, table);
    int closeStat = fclose(stream);
    IS_ERR_OK(scriptStat);
    if (closeStat != 0) return ERR_FILEWRITE;

    char command[2 * MAX_PATH_LEN + MAX_NAME_LEN] = "";
    printStat = snprintf(command, sizeof(command), "dot -Tpng \"%s\" -o \"%s\"", scriptPath, picturePath);
    if (printStat < 0 || (size_t)printStat >= sizeof(command)) return ERR_SNPRINTF;
    if (system(command) != 0) return ERR_SYSTEM;

    return ERR_OK;
}

static void PrintGraphNodeValue(FILE * stream, const treeNode_t * node) {

    switch (node->type) {

        case (NODE_CONST):
            fprintf(stream, "CONST:%lg", node->value.constVal);
            break;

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

        case (NODE_SEPARATOR): {
            char symbol = SEPARATORS[node->value.sepVal].symbol;
            fprintf(stream, "SEP:");
            if (symbol == '{' || symbol == '}') fputc('\\', stream);
            fputc(symbol, stream);
            break;
        }

        default:
            fprintf(stream, "INVALID_TYPE");
            break;
    }
}

static void WriteGraphNode(FILE * stream, const nodeArray_t * nodes, size_t i, const NameTable * table) {

    ASSERT(stream);
    ASSERT(nodes);

    const treeNode_t * node = nodes->data[i];

    fprintf(stream, "n%zu [shape=\"Mrecord\", width=5, height=1.4, fixedsize=true, "
                    "style=\"filled\", fillcolor=\"#10bdd4b3\", "
                    "label=\"{ { <top> ", i);
                    PrintNodeType(stream, node);

    if (node->isFictitious)                                 fprintf(stream, " SYS");
    else if (node->parent && node->parent->isFictitious)    fprintf(stream, " ROOT");
    else if (node->parent == NULL)                          fprintf(stream, " DETACHED");

    fprintf(stream, " } | { ");
    if (table && !node->isFictitious)
        PrintGraphNodeValue(stream, node);
    fprintf(stream, " } }\"];\n");

    if (node->isFictitious)        fprintf(stream, "n%zu [fillcolor=\"#7EA46D\"];\n", i);
    else if (node->parent == NULL) fprintf(stream, "n%zu [fillcolor=\"#D3D3D3\"];\n", i);
}

static void WriteGraphLinks(FILE * stream, const nodeArray_t * nodes, size_t i) {

    ASSERT(stream);
    ASSERT(nodes);

    const treeNode_t * node = nodes->data[i];
    const treeNode_t * children[] = {node->left, node->right};

    for (size_t side = 0; side < 2; side++) {

        if (children[side] == NULL) {
            fprintf(stream, "null%zu_%zu [shape=point,width=0.01,style=invis,label=\"\"];\n"
                            "n%zu:top:s -> null%zu_%zu [style=invis];\n",
                            i, side, i, i, side);
        } else {
            size_t child = FindNode(nodes, children[side]);
            bool paired = children[side]->parent == node && child > i &&
                          node->left != node->right;
            fprintf(stream, "n%zu -> n%zu [color=\"%s\",dir=%s,constraint=%s];\n",
                            i, child, paired ? "#000000" : "#FF0000",
                            paired ? "both" : "forward",
                            paired ? "true" : "false");
        }
    }

    if (node->left != node && node->right != node &&
        (node->left  == NULL || FindNode(nodes, node->left) > i) &&
        (node->right == NULL || FindNode(nodes, node->right) > i) &&
        (node->left  == NULL || node->left != node->right)) {

        char left [MAX_NAME_LEN] = "";
        char right[MAX_NAME_LEN] = "";

        if (node->left)  snprintf(left, sizeof(left), "n%zu", FindNode(nodes, node->left));
        else             snprintf(left, sizeof(left), "null%zu_0", i);
        if (node->right) snprintf(right, sizeof(right), "n%zu", FindNode(nodes, node->right));
        else             snprintf(right, sizeof(right), "null%zu_1", i);
        fprintf(stream, "{rank=same; %s; %s;}\n%s -> %s [style=invis,weight=20];\n",
                        left, right, left, right);
    }

    if (node->parent != NULL) {
        size_t parent = FindNode(nodes, node->parent);
        bool paired = parent < i &&
                      ((nodes->data[parent]->left == node) != (nodes->data[parent]->right == node));

        if (paired) return;

        if (parent < nodes->size) {
            fprintf(stream, "n%zu:top:w -> n%zu:top:w [constraint=false,color=\"#FF0000\"];\n",
                            i, parent);
        } else {
            fprintf(stream, "external%zu [shape=box,label=\"parent outside dump\",color=\"#FF0000\"];\n"
                            "n%zu:top:w -> external%zu [constraint=false,color=\"#FF0000\"];\n",
                            i, i, i);
        }
    }
}

err_t MakeGraphvizScript(FILE * stream, const treeNode_t * node, const NameTable * table) {

    ASSERT(stream);
    if (stream == NULL) return ERR_FILEOPEN;

    nodeArray_t nodes = {};
    err_t collectStat = CollectNodes(node, &nodes);
    if (collectStat != ERR_OK) {
        free(nodes.data);
        return collectStat;
    }

    fprintf(stream, "digraph Tree {\nrankdir=TB;\nordering=out;\n"
                    "nodesep=0.5;\nranksep=0.5;\nsplines=ortho;\ndpi=96;\n"
                    "bgcolor=\"#FFFFFF\";\n"
                    "edge [color=\"#000000\", penwidth=2.0];\n"
                    "node [color=\"#000000\", fontcolor=\"#000000\", penwidth=2.0, shape=plain, "
                    "fontname=\"Helvetica-Bold\", style=filled, fillcolor=\"#EEF4FF\"];\n");

    if (nodes.size == 0) fprintf(stream, "empty [shape=box,label=\"Empty tree\"];\n");

    for (size_t i = 0; i < nodes.size; i++) WriteGraphNode(stream, &nodes, i, table);
    for (size_t i = 0; i < nodes.size; i++) WriteGraphLinks(stream, &nodes, i);

    fprintf(stream, "}\n");
    free(nodes.data);

    return ERR_OK;
}

static void InsertObjectGraph(FILE * stream, const char * picturePath) {

    ASSERT(stream);
    ASSERT(picturePath);

    fprintf(stream, "<a href=\"../../../%s\"><img src=\"../../../%s\" "
                    "style=\"display:block;max-width:100%%;max-height:75vh;width:auto;height:auto;\"></a>\n",
                    picturePath, picturePath);
}

static err_t WriteTextDump(FILE * stream, const treeNode_t * node, const NameTable * table) {

    ASSERT(stream);

    nodeArray_t nodes = {};
    err_t collectStat = CollectNodes(node, &nodes);
    if (collectStat != ERR_OK) {
        free(nodes.data);
        return collectStat;
    }

    if (nodes.size == 0) fprintf(stream, "Empty tree\n");
    for (size_t i = 0; i < nodes.size; i++) NodeDump(stream, nodes.data[i], table);

    free(nodes.data);

    return ERR_OK;
}
