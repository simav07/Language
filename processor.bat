@echo off

g++ src/processor/assembler.cpp src/common/file_io.cpp src/common/directory.cpp -DMYDEBUG -o assembler.exe || exit /b 1
g++ src/processor/processor.cpp src/processor/stack.cpp src/common/file_io.cpp src/common/directory.cpp -DMYDEBUG -o processor.exe || exit /b 1
assembler.exe --asmsource "%~1" --bytecode build/ir/bcode.bin
processor.exe --bytecode build/ir/bcode.bin