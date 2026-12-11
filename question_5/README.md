# ENSEA Shell — Command Status and Execution Time

This program implements a minimal shell that runs one command at a time in a child process. After each command finishes, the prompt displays its exit status or terminating signal, along with its execution time in milliseconds.

## Features

- Runs commands found in the system's `PATH`.
- Displays the previous command's result in the prompt:
  - `enseash [exit:0|12ms] %` for a command that exits with status `0` after 12 ms.
  - `enseash [sign:2|12ms] %` for a command terminated by signal `2` after 12 ms.
- Ignores empty lines.
- Exits when the user enters `exit` or presses **Ctrl+D**.
- Reports errors encountered while reading input, creating or waiting for a process, or measuring execution time.

Commands are run **without arguments**. Command parsing, pipes, and input/output redirection are not supported.

## Compilation

From a terminal in the `question_5` directory, run:

```bash
gcc messages5.c -o enseash
```

## Execution

```bash
./enseash
```

## Example



![Command prompt](images/command_prompt.png)
