# ENSEA Shell - Simple Command Execution

This program implements a minimal shell that reads and executes one command at a time.
It creates a child process with `fork()` and runs the command using `execlp()`.

## Features

- Displays a welcome message and a prompt (`enseash % `).
- Executes commands found in the system's `PATH`.
- Ignores empty lines.
- Exits when the user enters `exit` or presses **Ctrl+D**.
- Displays an error if process creation or command execution fails.

Commands are run **without arguments**. The shell does not support command parsing, pipes, or input/output redirection.

## Compilation

From a terminal in the `question_2` directory, run:

```bash
gcc messages2.c -o enseash
```

## Execution

```bash
./enseash
```

## Example

The program's welcome and exit messages are currently displayed in French:

```text
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash % exit
Bye bye...
```

![Command prompt](images/command_prompt.png)
