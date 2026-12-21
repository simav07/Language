@echo off

g++ src/frontend/frontend.cpp src/frontend/lexer.cpp src/differentiator/operations.cpp src/tree/tree_dump.cpp ^
src/differentiator/variables.cpp src/differentiator/diff.cpp src/common/log.cpp ^
src/common/directory.cpp src/common/file_io.cpp src/tree/tree.cpp ^
src/frontend/parser_rules.cpp src/frontend/parser.cpp src/tree/tree_io.cpp ^
src/ir/ir.cpp -DMYDEBUG -o build/bin/frontend.exe

.\build\bin\frontend.exe %*
