# Custom programming language

This project implements my own Turing-complete programming language inspired by Harry Potter. The compiler translates source code into assembly for a custom virtual machine. Only the INT type is supported at the moment.

## Architecture

Program execution has several stages:

1. ``Frontend``: reads the source code, performs lexical and syntax analysis, builds an abstract syntax tree (AST), and writes it together with the symbol tables to an intermediate representation (IR).
2. ``Middle-end``: reads the IR, optimizes the AST, and writes the optimized IR.
3. ``Backend``: generates assembly from the optimized IR.
4. ``Processor``: the assembler translates the assembly into bytecode, which is then executed by the virtual machine.

## Language

The language uses special keywords, including:

- ``spell`` — declares or defines a function.
- ``accio`` — declares a variable.
- ``imperio`` — assigns a value.
- ``alohomora`` and ``colloportus`` — open and close a block.
- ``portus`` — returns a value.
- ``revelio`` — introduces a conditional statement.

``Hogwarts()`` is the entry point of the program, similar to ``main()`` in C++.

## Standard library

The ``stdlib/`` directory contains the standard graphics library.
The function ``Patronus(x, y, radius)`` draws a circle in the terminal.

## Example

The following program calculates Fibonacci numbers in my Harry Potter-inspired language:

```text

spell Hogwarts()!
spell fibonacci(n)!

spell fibonacci(n)
alohomora
    revelio (n < 0)
    alohomora
        portus -1!
    colloportus

    revelio (n < 2)
    alohomora
        portus n!
    colloportus
    confundo
    alohomora
        portus fibonacci(n - 1) + fibonacci(n - 2)!
    colloportus
colloportus

spell Hogwarts()
alohomora
    accio i imperio 0!
    timeturner (i < 8)
    alohomora
        sonorus(fibonacci(i))!
        i imperio i + 1!
    colloportus

    portus 0!
colloportus

```
## Usage

### Requirements

- Windows.
- MinGW-w64 with a recent ``g++`` supporting C++20. Make sure that ``g++`` is available on your PATH.
- Graphviz (optional, for graphical AST dumps).

### Build and run

Open a terminal in the project root and run:

```bat
run.bat --source examples/fibonacci.wand
```

The script builds and runs all four stages of the compiler. The expected output is the sequence of Fibonacci numbers: `0, 1, 1, 2, 3, 5, 8, 13`.

```bat
run.bat --source examples/fibonacci.wand --graph
```

Executable files are generated in the project root, IR, assembly and bytecode in ``build/ir/``, and dumps in ``build/dumps/``.
