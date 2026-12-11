# How `message.c` Works

This program displays a welcome message, then a prompt on each iteration.
It exits when the user enters `exit` or presses **Ctrl+D**.

## Compilation

In a Bash terminal located in the `question_1` folder:

```bash
gcc message.c -o enseash
```

## Execution

```bash
./enseash
```

## Expected Results

### Starting the Shell

```text
Welcome to the ENSEA Shell.
To quit, type 'exit'.
enseash % 
```

### Quitting with `exit`

```text
enseash % exit
Bye bye...
```

### Quitting with Ctrl+D

```text
enseash % 
Bye bye...
```

![command prompt](images/commands.png)