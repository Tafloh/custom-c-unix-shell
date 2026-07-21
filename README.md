# Custom C Unix Shell & Command Line Interface

A lightweight, custom Unix shell implemented in C as part of the Systems Programming coursework at Murdoch University. This shell interacts directly with the Linux kernel using low-level system calls to handle process management, inter-process communication (IPC), file descriptor redirection, and signal handling.

---

## Key Features

* **Process Management:** Leverages `fork()` and `execvp()` to execute external programs and manage child process lifecycles.
* **Signal Handling & Zombie Process Prevention:** Configured custom `sigaction` handlers for `SIGCHLD` to asynchronously reap terminated background processes (`waitpid` with `WNOHANG`). Blocks/unblocks signals during critical executions to prevent race conditions.
* **Inter-Process Communication (IPC):** Supports multi-stage pipeline chains (`|`) allowing command output to feed directly into subsequent process inputs.
* **Input/Output Redirection:** Manages standard file descriptors using `dup2()` and `open()` for input redirection (`<`) and output redirection (`>`).
* **Wildcard Pattern Matching:** Integrates POSIX `glob()` to expand wildcard characters (`*` and `?`) in command arguments dynamically.
* **Built-in Shell Commands:**
  * `cd [dir]` – Directory traversal supporting relative, absolute, and home (`~`) paths.
  * `pwd` – Prints current working directory.
  * `prompt [new_indicator]` – Customizes interactive prompt string.
  * `exit` – Terminates shell safely.
* **Background Execution:** Supports non-blocking background jobs using the `&` operator.

---

## Architecture & Code Structure

| File | Description |
| :--- | :--- |
| `command.h` | Defines the core `Command` struct, argument constants, and function prototypes. |
| `command.c` | Handles command parsing, string tokenization (`strtok`), wildcard expansion (`glob`), and structure assignment. |
| `unix_shell.h` | System headers and function declarations for shell execution and piping. |
| `unix_shell.c` | Main event loop, signal masking, built-in execution logic, pipeline creation, and redirection routines. |
| `makefile` | Build automation script for compiling the Unix shell. |

---

## Prerequisites & Compilation

### Requirements
* GCC / Clang compiler
* POSIX-compliant environment (Linux / macOS / WSL)
* GNU Make

### Building the Shell
Clone the repository and run `make`:

### Running the Shell
Launch the executable:

### Bash
./unix_shell
Usage Examples
### 1. Basic Commands & Wildcards
Bash
% ls -la *.c
### 2. File Redirection
Bash
% echo "Testing custom shell redirection" > output.txt
% cat < output.txt
### 3. Command Pipelines
Bash
% ls -l | grep txt | sort
### 4. Background Job Execution
Bash
% sleep 5 &
### 5. Customizing Shell Prompt
Bash
% prompt Enter_command:
Enter_command: pwd
Concepts Demonstrated
Systems Programming in C

Linux Operating System Internals & Process Creation

File Descriptor Manipulation (dup2, open, close)

POSIX Signal Management (sigaction, sigprocmask)

Dynamic Memory Allocation & Pointer Manipulation