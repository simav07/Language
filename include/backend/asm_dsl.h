#ifndef ASM_DSL_H
#define ASM_DSL_H

#include <stdio.h>

#define ASM(format, ...)       fprintf(codegen->stream, format "\n", ##__VA_ARGS__)
#define ASM_LABEL(format, ...) ASM(":" format, ##__VA_ARGS__)
#define ASM_PUSH(format, ...)  ASM("PUSH " format, ##__VA_ARGS__)
#define ASM_POP(format, ...)   ASM("POP " format, ##__VA_ARGS__)
#define ASM_CALL(format, ...)  ASM("CALL :" format, ##__VA_ARGS__)
#define ASM_JE(format, ...)    ASM("JE :" format, ##__VA_ARGS__)
#define ASM_JUMP(format, ...)  ASM("JUMP :" format, ##__VA_ARGS__)
#define ASM_ADD() ASM("ADD")
#define ASM_SUB() ASM("SUB")
#define ASM_MUL() ASM("MUL")
#define ASM_DIV() ASM("DIV")
#define ASM_RET() ASM("RET")
#define ASM_HLT() ASM("HLT")

#define ASM_MOVE_BX(offset, operation) do { \
    ASM_PUSH("BX");                           \
    ASM_PUSH("%zu", (offset));                \
    operation();                              \
    ASM_POP("BX");                            \
} while (0)

#define ASM_SHIFT_BX(offset)   ASM_MOVE_BX(offset, ASM_ADD)
#define ASM_RESTORE_BX(offset) ASM_MOVE_BX(offset, ASM_SUB)

#endif
