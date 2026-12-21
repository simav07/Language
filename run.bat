@echo off

frontend.bat %*
middle_end.bat
backend.bat "build/ir/test_ir_opt.txt"
processor.bat "build/ir/test_ir.asm"