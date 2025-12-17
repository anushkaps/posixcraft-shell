# Shell Internals

Detailed architecture and implementation notes for the POSIX Unix Shell.

## Technical Overview

This codebase implements a fully functional command-line shell with the following capabilities:

- **Command parsing and execution** using recursive descent parsing
- **Process management** with fork/exec, process groups, and job control
- **I/O redirection** using file descriptor manipulation
- **Inter-process communication** via pipes
- **Signal handling** for job control (SIGINT, SIGTSTP, SIGCONT)
- **Background job management** with status tracking
- **Command history** with persistent storage

## Key Technical Components

### Command Parser (`parser.c`)

Implements a recursive descent parser for a context-free grammar that handles command sequences (`;`), background execution (`&`), pipes (`|`), and input/output redirection (`<`, `>`, `>>`). The parser validates syntax and rejects malformed commands before execution.

### Process Execution Engine (`execute.c`)

Core execution system handling:

- **Process creation and execution** using `fork()` and `execvp()`
- **Full job control** via process groups and terminal ownership (`setpgid`, `tcsetpgrp`)
- **I/O redirection**: Opens files with appropriate flags (`O_RDONLY`, `O_TRUNC`, `O_APPEND`), redirects file descriptors using `dup2()`, and properly closes descriptors to prevent leaks
- **Pipeline implementation**: Creates pipes with `pipe()`, forks separate processes for each command, connects stdout of command[i] to stdin of command[i+1], and waits for all processes to complete
- **Error handling**: Validates file existence and command availability before execution

### Job Management System (`jobs.c`)

Tracks and manages background/foreground processes:

- Maintains array of active jobs with state (Running/Stopped)
- Assigns unique job IDs to each background process
- Monitors job completion using `waitpid()` with `WNOHANG` flag
- Detects stopped/continued processes using `WIFSTOPPED()` and `WIFCONTINUED()`
- Automatically removes terminated jobs and prints completion notifications

### Signal Handling (`signals.c`)

Implements signal handlers for job control:

- **SIGINT (Ctrl-C)**: Installs handler using `sigaction()`, forwards signal to foreground process group, shell remains responsive
- **SIGTSTP (Ctrl-Z)**: Stops foreground process group, moves stopped process to background job list, updates job state
- **Process Group Management**: Tracks foreground process group ID, uses `kill(-pgid, signal)` to signal entire process groups, manages terminal control transfer

### Command History (`history.c`)

Persistent command history system:

- Stores commands in `~/.cshell_history` file
- Loads history on shell startup, saves after each command execution
- Implements FIFO eviction (max 15 commands)
- Filters duplicate consecutive commands and excludes commands containing "log"
- Supports history execution by index

## Architecture

### Code Organization

```
shell/
├── include/          # Header files defining interfaces
│   ├── shell.h      # Core data structures (shell_state, bg_job)
│   ├── parser.h     # Parser interface
│   ├── execute.h    # Execution engine interface
│   ├── jobs.h       # Job management interface
│   ├── signals.h    # Signal handling interface
│   └── cmd_*.h      # Built-in command interfaces
├── src/
│   ├── main.c       # Main loop, input handling, command dispatch
│   ├── parser.c     # Grammar parser implementation
│   ├── execute.c    # Command execution with pipes/redirection
│   ├── jobs.c       # Job tracking and monitoring
│   ├── signals.c    # Signal handler implementations
│   ├── history.c    # History persistence
│   ├── prompt.c     # Prompt display with path formatting
│   ├── runner.c     # Command sequence execution (; and &)
│   └── cmd_*.c      # Built-in command implementations
└── Makefile         # Build configuration
```

### Data Structures

**`shell_state`** - Global shell state:

- Home directory path
- Previous directory for navigation
- Command history array
- Background jobs array
- Next job ID counter

**`bg_job`** - Background job information:

- Process ID and process group ID
- Job ID
- Command string
- Active flag
- State (Running/Stopped)

### Execution Flow

1. **Input Loop** (`main.c`):

   - Displays prompt
   - Reads user input with `getline()`
   - Checks for completed background jobs
   - Parses command syntax
   - Executes command sequence

2. **Command Parsing** (`parser.c`):

   - Validates syntax against grammar
   - Returns success/failure

3. **Command Execution** (`runner.c`):

   - Splits command sequence by `;` and `&`
   - Determines if command needs execution engine (has pipes/redirection)
   - Routes built-in commands to handlers
   - Routes external commands to execution engine

4. **Process Execution** (`execute.c`):

   - Parses command for redirections
   - Creates pipes if needed
   - Forks child processes
   - Sets up I/O redirection
   - Executes command with `execvp()`
   - Manages process groups and terminal control

5. **Job Monitoring** (`jobs.c`):
   - Periodically checks job status
   - Updates job states
   - Removes completed jobs
   - Prints completion notifications

## Systems Programming Concepts Demonstrated

### Process Management

- Process creation with `fork()` and `execvp()`
- Process group management with `setpgid()`
- Process waiting with `waitpid()` and status checking
- Process state tracking (running, stopped, terminated)

### Inter-Process Communication

- Pipe creation and management
- File descriptor duplication with `dup2()`
- Proper file descriptor cleanup

### Signal Handling

- Signal handler installation with `sigaction()`
- Signal forwarding to process groups
- Terminal control with `tcsetpgrp()`
- Signal-safe programming practices

### File I/O

- File opening with various flags (`O_RDONLY`, `O_WRONLY`, `O_CREAT`, `O_TRUNC`, `O_APPEND`)
- Directory operations (`opendir()`, `readdir()`, `closedir()`)
- File descriptor management

### Memory Management

- Dynamic string allocation with `getline()`
- Proper cleanup of allocated resources
- Buffer management for command parsing

## Compilation Details

- **Compiler**: GCC
- **Standard**: C99
- **POSIX Compliance**: POSIX.1-2008
- **Flags**: `-Wall -Wextra -Werror` (strict warnings)
- **Features**: Uses POSIX and X/Open extensions
- **Tested on**: Linux (Ubuntu 22.04), WSL2

## Technical Highlights

- **Zero memory leaks**: Proper cleanup of all allocated resources
- **Robust error handling**: Validates inputs and handles failures gracefully
- **Process group management**: Proper terminal control for foreground/background jobs
- **Signal safety**: Uses `sig_atomic_t` for signal handler communication
- **File descriptor hygiene**: Closes all file descriptors to prevent leaks
- **Persistent state**: Command history survives shell restarts
- **Concurrent job management**: Tracks multiple background jobs simultaneously

## Code Quality

- Modular design with clear separation of concerns
- Header files define clean interfaces
- Consistent error handling patterns
- Well-structured data types and state management
- Production-ready code with proper resource management
