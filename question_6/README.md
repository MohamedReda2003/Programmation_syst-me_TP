# ENSEA Shell - Execute commands with arguments

What is new now is that we can execute commands with arguments.

## Features

- Runs commands found in the system's `PATH`.
- Displays the previous command's result in the prompt:
  - `enseash [exit:0|12ms] %` for a command that exits with status `0` after 12 ms.
  - `enseash [sign:2|12ms] %` for a command terminated by signal `2` after 12 ms.
- Ignores empty lines.
- Exits when the user enters `exit` or presses **Ctrl+D**.
- Reports errors encountered while reading input, creating or waiting for a process, or measuring execution time.
- Is more specefic when finding arguments in the command line


## Compilation

From a terminal in the `question_6` directory, run:

```bash
gcc messages6.c -o enseash
```

## Execution

```bash
./enseash
```

## Example



![Command prompt](images/command_prompt.png)
