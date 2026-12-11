# ENSEA Shell — Exit Commands

This version of the minimal ENSEA shell adds two ways to exit:

- Enter `exit` at the prompt.
- Press **Ctrl+D** to send EOF.

The shell also executes one command at a time by creating a child process with `fork()` and running the command with `execlp()`. Commands must be entered without arguments.

## Compilation

From a terminal in the `question_3` directory, run:

```bash
gcc messages3.c -o enseash
```

## Execution

```bash
./enseash
```

## Exiting with `exit`

```text
Bienvenue dans le Shell ENSEA.
Pour quitter, tapez 'exit'.
enseash % exit
Bye bye...
```

## Exiting with Ctrl+D

At the prompt, press **Ctrl+D**:

```text
enseash %
Bye bye...
```

![Command prompt](images/command_prompt.png)
