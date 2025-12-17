# POSIX Unix Shell in C

A fully-functional Unix shell built from scratch in C, implementing **process management, job control, pipelines, signal handling, and persistent command history** — similar in behavior to a simplified `bash`.

This project demonstrates **real operating-system level programming**, including process groups, terminal control, inter-process communication, and signal-safe design.

## TL;DR — Why This Project Matters

- Built a **POSIX-compliant Unix shell** from scratch in C
- Supports **foreground & background job control** (`fg`, `bg`, `Ctrl-C`, `Ctrl-Z`)
- Implements **pipelines, redirection, and sequential execution**
- Uses **process groups + terminal control** (`setpgid`, `tcsetpgrp`)
- Handles **signals safely** with `sigaction`
- Includes **persistent command history** across sessions
- Written with strict compiler warnings (`-Wall -Wextra -Werror`) and clean resource management

> This project was built to deeply understand Unix process management and shell internals.

> **Origin**  
> This project was originally developed as part of the  
> **CS3 – Operating Systems & Networks (Monsoon 2025)** course at IIIT Hyderabad.
>
> This public repository is a cleaned, documented, and standalone version
> maintained for learning and demonstration purposes.

## How to Build and Run

### Prerequisites

- GCC compiler
- Make
- Unix-like operating system (Linux, macOS, WSL)

### Build Instructions

1. **Clean and build from scratch:**

   ```bash
   make clean && make
   ```

   This removes all previous build artifacts and compiles the shell.

2. **Quick build (if already clean):**

   ```bash
   make
   ```

3. **Build with debug symbols:**

   ```bash
   make debug
   ```

4. **Clean build artifacts:**
   ```bash
   make clean
   ```

**Output:** The compiled binary is `shell.out`

### Running the Shell

1. **Start the shell:**

   ```bash
   ./shell.out
   ```

2. **Or build and run in one command:**

   ```bash
   make run
   ```

3. **Exit the shell:**
   - Press `Ctrl-D` (EOF)
   - The shell will print "logout" and exit

### First Run Example

```bash
# Build the shell
make clean && make

# Run the shell
./shell.out

# You'll see a prompt like:
<username@hostname:~/path>

# Try a simple command
<user@host:~> echo "Hello, World!"
Hello, World!

# Exit with Ctrl-D
<user@host:~> [Ctrl-D]
logout
```

## Commands Reference

### External Commands

The shell can execute any external command available in your system PATH:

```bash
# Execute system commands
<user@host:~> ls -la
<user@host:~> cat file.txt
<user@host:~> grep pattern file.txt
<user@host:~> sleep 5
```

**Error handling:** If a command doesn't exist, the shell prints `Command not found!`

### Built-in Commands

#### `hop` - Change Directory

**Syntax:** `hop [~ | . | .. | - | path]`

Changes the current working directory.

**Arguments:**

- `~` or no arguments: Change to home directory
- `.`: Stay in current directory (no-op)
- `..`: Move to parent directory
- `-`: Move to previous directory (if available)
- `path`: Change to specified relative or absolute path

**Examples:**

```bash
<user@host:~/project> hop ~
<user@host:~> hop ..
<user@host:/home> hop user/project
<user@host:~/project> hop -
<user@host:/home> hop user/project .. -
<user@host:~/project>
```

**Error:** Prints `No such directory!` if directory doesn't exist.

#### `reveal` - List Directory Contents

**Syntax:** `reveal [-a] [-l] [~ | . | .. | - | path]`

Lists files and directories in the specified directory.

**Flags:**

- `-a`: Show all files including hidden ones (files starting with `.`)
- `-l`: Display one entry per line
- Flags can be combined: `-la`, `-al`, `-aal`, etc.

**Arguments:** Same as `hop` command (directory navigation)

**Examples:**

```bash
# List current directory
<user@host:~> reveal
file1.txt file2.txt directory1

# List with hidden files
<user@host:~> reveal -a
.git .gitignore file1.txt file2.txt directory1

# List one per line
<user@host:~> reveal -l
file1.txt
file2.txt
directory1

# List hidden files one per line
<user@host:~> reveal -la
.git
.gitignore
file1.txt
file2.txt
directory1

# List specific directory
<user@host:~> reveal ~/projects
project1 project2

# List previous directory
<user@host:~> reveal -
```

**Features:**

- Files are sorted lexicographically (ASCII order)
- Default format: space-separated (like `ls`)
- Line format: one entry per line (when `-l` flag is used)

**Errors:**

- `No such directory!` - if directory doesn't exist
- `reveal: Invalid Syntax!` - if too many path arguments provided

#### `log` - Command History

**Syntax:** `log [purge | execute <index>]`

Manages command history with persistent storage.

**Subcommands:**

- No arguments: Print all stored commands (oldest to newest)
- `purge`: Clear all history
- `execute <index>`: Execute command at index (1-indexed, newest to oldest)

**Examples:**

```bash
# View history
<user@host:~> log
reveal ~
hop ..
reveal
hop ~

# Execute most recent command (index 1)
<user@host:~> log execute 1

# Execute second most recent command (index 2)
<user@host:~> log execute 2

# Clear history
<user@host:~> log purge
<user@host:~> log
```

**Features:**

- Stores up to 15 commands
- History persists across shell sessions (saved to `~/.cshell_history`)
- Doesn't store duplicate consecutive commands
- Doesn't store commands containing `log` as atomic command name
- Stores entire command as entered

**Error:** `log: Invalid Syntax!` for incorrect syntax.

#### `activities` - List Active Jobs

**Syntax:** `activities`

Lists all processes spawned by the shell that are still running or stopped.

**Output Format:** `[pid] : command_name - State`

**Examples:**

```bash
<user@host:~> sleep 100 &
[1] 12345
<user@host:~> cat file.txt &
[2] 12346
<user@host:~> activities
[12346] : cat - Running
[12345] : sleep - Running

# After stopping a job
<user@host:~> fg 1
sleep 100
^Z
[1] Stopped sleep
<user@host:~> activities
[12345] : sleep - Stopped
[12346] : cat - Running
```

**Features:**

- Output sorted lexicographically by command name
- Shows PID, command name, and state (Running/Stopped)
- Automatically removes terminated processes from list

#### `ping` - Send Signal to Process

**Syntax:** `ping <pid> <signal_number>`

Sends a signal to a process with the specified PID.

**Examples:**

```bash
# Send SIGTERM (15) to process 12345
<user@host:~> ping 12345 15
Sent signal 15 to process with pid 12345

# Signal number is taken modulo 32
<user@host:~> ping 12345 47
Sent signal 47 to process with pid 12345
# (Actually sends signal 15, since 47 % 32 = 15)
```

**Features:**

- Signal number is taken modulo 32 before sending
- Validates process existence before signaling

**Errors:**

- `No such process found` - if process doesn't exist
- `Invalid syntax!` - if signal number is not valid

#### `fg` - Bring Job to Foreground

**Syntax:** `fg [job_number]`

Brings a background or stopped job to the foreground.

**Examples:**

```bash
# Start a background job
<user@host:~> sleep 100 &
[1] 12345

# Bring it to foreground
<user@host:~> fg 1
sleep 100
# Job is now running in foreground

# Bring most recent job to foreground (no argument)
<user@host:~> fg
sleep 100
```

**Features:**

- If job is stopped, sends `SIGCONT` to resume it
- Shell waits for job to complete or stop again
- Prints the entire command when bringing to foreground
- Uses most recently created job if no job number provided

**Error:** `No such job` if job number doesn't exist.

#### `bg` - Resume Job in Background

**Syntax:** `bg [job_number]`

Resumes a stopped background job.

**Examples:**

```bash
# Start and stop a job
<user@host:~> sleep 100 &
[1] 12345
<user@host:~> fg 1
sleep 100
^Z
[1] Stopped sleep

# Resume in background
<user@host:~> bg 1
[1] sleep &

# Resume most recent job (no argument)
<user@host:~> bg
[1] sleep &
```

**Features:**

- Sends `SIGCONT` to resume stopped job
- Job continues running in background
- Prints `[job_number] command_name &` when resuming

**Errors:**

- `Job already running` - if job is already running
- `No such job` - if job number doesn't exist

### Command Operators

#### Pipes (`|`)

**Syntax:** `command1 | command2 | ... | commandN`

Connects the output of one command to the input of the next.

**Examples:**

```bash
# Count lines in file
<user@host:~> cat file.txt | wc -l

# Search and count
<user@host:~> cat file.txt | grep "pattern" | wc -l

# Multiple pipes
<user@host:~> ls -la | grep ".txt" | sort | head -5
```

**How it works:**

- Creates pipes using `pipe()` system call
- Forks separate process for each command
- Connects stdout of command[i] to stdin of command[i+1]
- Waits for all processes in pipeline to complete

#### Input Redirection (`<`)

**Syntax:** `command < filename`

Reads input from a file instead of terminal.

**Examples:**

```bash
# Read file contents
<user@host:~> cat < input.txt

# Sort file contents
<user@host:~> sort < data.txt
```

**Features:**

- Opens file with `O_RDONLY` flag
- Redirects `STDIN_FILENO` using `dup2()`
- Multiple input redirections: only last one takes effect

**Error:** `No such file or directory` if file doesn't exist.

#### Output Redirection (`>` and `>>`)

**Syntax:** `command > filename` or `command >> filename`

Writes output to a file instead of terminal.

**Examples:**

```bash
# Overwrite file
<user@host:~> echo "Hello" > output.txt

# Append to file
<user@host:~> echo "World" >> output.txt

# Redirect command output
<user@host:~> ls -la > file_list.txt
```

**Features:**

- `>`: Creates/overwrites file (`O_TRUNC`)
- `>>`: Appends to file (`O_APPEND`)
- Multiple output redirections: only last one takes effect

**Error:** `Unable to create file for writing` if file cannot be created.

#### Combined Redirection

**Examples:**

```bash
# Input and output redirection
<user@host:~> cat < input.txt > output.txt

# Pipes with redirection
<user@host:~> cat < input.txt | grep "pattern" > output.txt

# Multiple redirections (last one wins)
<user@host:~> cat < input1.txt < input2.txt > output.txt
# Only input2.txt is used
```

#### Sequential Execution (`;`)

**Syntax:** `command1 ; command2 ; ... ; commandN`

Executes commands one after another.

**Examples:**

```bash
# Execute multiple commands
<user@host:~> echo "First" ; echo "Second" ; echo "Third"
First
Second
Third

# Mix with other operators
<user@host:~> ls ; pwd ; whoami
```

**Features:**

- Executes commands in order
- Waits for each command to complete before starting next
- Continues execution even if a command fails
- Prompt displayed only after all commands finish

#### Background Execution (`&`)

**Syntax:** `command &`

Runs command in background without waiting.

**Examples:**

```bash
# Run command in background
<user@host:~> sleep 100 &
[1] 12345
<user@host:~> # Shell immediately shows prompt

# Background with pipes
<user@host:~> cat file.txt | grep "pattern" | wc -l &
[2] 12346

# Background with redirection
<user@host:~> cat < input.txt > output.txt &
[3] 12347
```

**Features:**

- Forks child process but doesn't wait for completion
- Prints `[job_number] process_id` when job starts
- Immediately displays new prompt
- Checks for completed background processes before parsing input
- Prints completion messages:
  - `command_name with pid process_id exited normally`
  - `command_name with pid process_id exited abnormally`
- Background processes don't have terminal access for input

### Keyboard Shortcuts

#### Ctrl-C (SIGINT)

Interrupts the current foreground process.

**Behavior:**

- Sends `SIGINT` to foreground process group
- Shell remains responsive (doesn't terminate)
- Process is terminated

**Example:**

```bash
<user@host:~> sleep 100
^C
<user@host:~> # Shell continues
```

#### Ctrl-Z (SIGTSTP)

Stops the current foreground process and moves it to background.

**Behavior:**

- Sends `SIGTSTP` to foreground process group
- Process is stopped and moved to background job list
- Prints `[job_number] Stopped command_name`
- Shell continues accepting commands

**Example:**

```bash
<user@host:~> sleep 100
^Z
[1] Stopped sleep
<user@host:~> # Shell continues, job is stopped
<user@host:~> bg 1
[1] sleep &
```

#### Ctrl-D (EOF)

Exits the shell.

**Behavior:**

- Detects EOF condition
- Terminates all remaining child processes
- Prints "logout"
- Exits with status 0

**Example:**

```bash
<user@host:~> [Ctrl-D]
logout
```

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

## Known Limitations

- No advanced shell scripting (loops, conditionals)
- No glob expansion or environment variable substitution
- Designed for learning OS internals, not as a production shell

## Code Quality

- Modular design with clear separation of concerns
- Header files define clean interfaces
- Consistent error handling patterns
- Well-structured data types and state management
- Production-ready code with proper resource management
