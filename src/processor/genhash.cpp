typedef int err_t;

#include "../../include/common/file_io.h"
#include "../../include/common/colors.h"
#include "../../include/common/errors.h"

const char * COMMANDS_SOURCE    = "src/processor/comsrc.txt";     //! File with commands for assembler
const char * HASH_COMMANDS_FILE = "include/processor/hashcommands.h"; //! Auto-generated file with enum of hash values

//! Making a enum with hash values of all commands in the "commandsFile"
err_t WriteHashCom(const char * source, const char * commandsFile);
size_t DjbHash(const void *data, size_t size);

int main() {

    printf("\nFile <%s>, [%s]\n", __FILE__, __TIME__);

    //! Get hash values of using commands
    int hashStat = WriteHashCom(COMMANDS_SOURCE, HASH_COMMANDS_FILE);
    
    if (hashStat != ERR_OK) {
        // error description
        printf(RED "Error of getting hash values of commands\n" RESET);
        return ERR_ASM;
    }

    return 0;
}

err_t WriteHashCom(const char * source, const char * commandsFile) {

    FileStat sourceFile = {};

    err_t readStat = ReadTxtFile(source, "r", &sourceFile, true);
    if (readStat != ERR_OK) {
        printf(BOLD_RED "Error of reading file <%s>\n" RESET, source);
        return readStat;
    }

    FILE * fileForWriting = fopen(commandsFile, "w");
    if (!fileForWriting) {
        free(sourceFile.index);
        free(sourceFile.text_ptr);
        return ERR_FILEOPEN;
    }

    fprintf(fileForWriting, "// There's all hash values of all commands\n");
    fprintf(fileForWriting, "#ifndef HASH_COMMANDS\n#define HASH_COMMANDS\n\n");
    fprintf(fileForWriting, "enum HASH_COMMANDS {\n");

    for (size_t i = 0; i < sourceFile.nLines; i++) {

        char * newCommand = sourceFile.index[i].index;
        size_t commandHash = DjbHash((const void *)newCommand, strlen(newCommand));

        fprintf(fileForWriting, "\tHASH_%s = 0x%zx,\n", newCommand, commandHash);

    }

    fprintf(fileForWriting, "\n};\n");
    fprintf(fileForWriting, "#endif");

    int writeFailed = ferror(fileForWriting);
    int closeStat = fclose(fileForWriting);
    free(sourceFile.index);
    free(sourceFile.text_ptr);

    return (writeFailed || closeStat != 0) ? ERR_WRITEHASH : ERR_OK;
}

size_t DjbHash(const void *data, size_t size) {

    ASSERT(data);

    const unsigned char *ptr = (const unsigned char *)data;
    ASSERT(ptr);

    size_t hash = 5381;

    for (size_t i = 0; i < size; i++)
        
        hash = hash * 33 + ptr[i];

    return hash;
}
