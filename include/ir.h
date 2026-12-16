#ifndef IR_H
#define IR_H

#include "errors.h"
#include "tree/tree.h"
#include "frontend/frontend.h"

err_t PreapareIR(FILE ** stream, const char * ir_name);

err_t WriteProgramIR(FILE * stream, const binTree * tree, const Parser * parser);

#endif
