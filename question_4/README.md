# ENSEA Shell — Command Status Prompt

This program implements a minimal shell that runs one command at a time in a child process. After a command finishes, the prompt displays its exit status or the signal that terminated it.

## Features

- Runs commands found in the system's `PATH`.
- Shows the previous command's status in the prompt:
  - `enseash [exit:0] %` for a command that exits with status `0`.
  - `enseash [sign:2] %` for a command terminated by signal `2`.
- Ignores empty lines.
- Exits when the user enters `exit` or presses **Ctrl+D**.
- Reports system-call and command-execution errors.

Commands are run **without arguments**. Command parsing, pipes, and input/output redirection are not supported.

## Compilation

From a terminal in the `question_4` directory, run:

```bash
gcc messages4.c -o enseash
```

## Execution

```bash
./enseash
```

## Example



![Command prompt](images/command_prompt.png)
