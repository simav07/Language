@echo off

g++ src/middle_end/middle_end.cpp src/differentiator/operations.cpp src/tree/tree_dump.cpp ^
src/differentiator/variables.cpp src/differentiator/diff.cpp src/common/log.cpp src/common/file_io.cpp src/tree/tree.cpp ^
src/tree/tree_io.cpp src/ir/ir.cpp src/middle_end/optimizer.cpp -DMYDEBUG -o build/bin/middle_end.exe || exit /b

.\build\bin\middle_end.exe
