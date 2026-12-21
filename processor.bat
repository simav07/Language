@echo off

g++ src/processor/assembler.cpp src/common/file_io.cpp -DMYDEBUG -o build/bin/assembler.exe
g++ src/processor/processor.cpp src/processor/stack.cpp src/common/file_io.cpp -DMYDEBUG -o build/bin/processor.exe
.\build\bin\assembler.exe --asmsource "%~1" --bytecode build/ir/bcode.bin
.\build\bin\processor.exe --bytecode build/ir/bcode.bin
