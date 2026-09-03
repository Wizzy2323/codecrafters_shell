# Custom C++ Shell

A lightweight Unix shell implementation in C++ featuring command parsing, redirections, process piping, built-in commands, and tab completion via GNU Readline.

## Project Structure

```text
.
├── CMakeLists.txt
├── Makefile
├── README.md
├── include/
│   ├── builtins.h        # Header for built-in shell commands
│   ├── executor.h        # Header for execution, piping, and redirection
│   ├── parser.h          # Header for input parsing
│   └── tab_completion.h  # Header for readline tab-completion logic
└── src/
    ├── builtins.cpp      # Built-in commands (cd, pwd, echo, type, history)
    ├── executor.cpp      # Redirections, execution, and piping logic
    ├── main.cpp          # Shell REPL loop
    ├── parser.cpp        # Command line string parsing
    └── tab_completion.cpp# Readline tab completion generator
```

## Prerequisites

- C++17 compatible compiler (`g++` or `clang++`)
- `GNU Readline` library
  - Ubuntu/Debian: `sudo apt install libreadline-dev`
  - macOS: `brew install readline`

## Building

### Option 1: Using Makefile
```bash
make
./myshell
```

### Option 2: Using CMake
```bash
mkdir build && cd build
cmake ..
make
./myshell
```
