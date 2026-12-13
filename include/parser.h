#ifndef PARSER_H
#define PARSER_H

/*
G ::= OP+$
OP = {IF | WHILE | A}';'
A ::= V '=' E
E ::= T{[+ -]T}*
T ::= D{[* /]D}*
D ::= P{^P}?
P ::= '('E')' | [sin, cos, tg, ctg, exp, ln, arcsin, arccos, arctg] | V | N
V ::= [A-Za-z_][A-Za-z_0-9]*
N ::= [-]?['0' - '9']+
*/

#include "error.h"
#include "lexer.h"



#endif // PARSER_H