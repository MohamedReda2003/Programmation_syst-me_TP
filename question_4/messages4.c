
#include <stdio.h>
#include "../question_3/messages3.c"

#define execute_simple_command old_execute_simple_command
#define print_stdout old_print_stdout

#define PROMPT_SIZE 64
#define SYSCALL_ERROR (-1)
#define CHILD_PID 0
#define SHELL_CONTINUE 0
#define SHELL_EXIT 1
#define NO_COMMAND_EXECUTED 0
#define COMMAND_EXECUTED 1

#define EXIT_CMD "exit"
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d] %% "
#define NEWLINE_STR "\n"


// Checks the return value of a system call and handles errors by printing an error message and exiting the program
void check_syscall(ssize_t status, const char *error_context) {
    if (status == SYSCALL_ERROR) {
        perror(error_context);
        exit(EXIT_FAILURE);
    }
}

// Displays a null-terminated string on standard output using write
void print_stdout(const char *message) {
    size_t length = strnlen(message, BUFFER_SIZE);
    ssize_t written = write(STDOUT_FILENO, message, length);
    // Check if the write operation was successful; if not, handle the error
    check_syscall(written, "write");
}

// Displays an error message on standard error using write
void display_prompt(int has_executed, int last_status) {
    char prompt_buffer[PROMPT_SIZE];

    if (has_executed == NO_COMMAND_EXECUTED) {
        print_stdout(BASE_PROMPT);
        return;
    }
    // Update the prompt based on the last command's exit status or signal
    if (WIFEXITED(last_status)) {
        // Format the prompt to include the exit status of the last command
        snprintf(prompt_buffer, PROMPT_SIZE, EXIT_PROMPT_FMT, WEXITSTATUS(last_status));
    } else if (WIFSIGNALED(last_status)) {
        // Format the prompt to include the signal number that terminated the last command
        snprintf(prompt_buffer, PROMPT_SIZE, SIGN_PROMPT_FMT, WTERMSIG(last_status));
    } else {
        snprintf(prompt_buffer, PROMPT_SIZE, "%s", BASE_PROMPT);
    }

    print_stdout(prompt_buffer);
}




// Spawns a child process to run a single command and returns its wait status
int execute_simple_command(const char *command) {
    pid_t pid = fork();
    check_syscall(pid, "fork");
    // In the child process, replace the current process image with the specified command
    if (pid == CHILD_PID) {
        execlp(command, command, (char *)NULL);
        perror("execlp");
        exit(EXIT_FAILURE);
    } else {
        // Wait for the child process to finish and return its exit status
        int status;
        pid_t waited_pid = wait(&status);
        // Check if the wait system call was successful; if not, handle the error
        check_syscall(waited_pid, "wait");
        return status;
    }
}

