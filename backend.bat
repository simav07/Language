@echo off

g++ src/backend/backend.cpp src/differentiator/operations.cpp src/tree/tree_dump.cpp ^
src/differentiator/variables.cpp src/differentiator/diff.cpp src/common/log.cpp ^
src/common/directory.cpp src/common/file_io.cpp src/tree/tree.cpp ^
src/tree/tree_io.cpp src/ir/ir.cpp src/backend/codegen.cpp -DMYDEBUG -o build/bin/backend.exe || exit /b 1

.\build\bin\backend.exe %*