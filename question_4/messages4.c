#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <sys/types.h>

#define BUFFER_SIZE 1024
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
#define BYE_MSG "Bye bye...\n"
#define NEWLINE_STR "\n"



void check_syscall(ssize_t status, const char *error_context) {
    if (status == SYSCALL_ERROR) {
        // If a system call fails, print the error context and exit the program with a failure status
        perror(error_context);
        exit(EXIT_FAILURE);
    }
}


void print_stdout(const char *message) {
    size_t length = strnlen(message, BUFFER_SIZE);
    ssize_t written = write(STDOUT_FILENO, message, length);
    // Check if the write operation was successful; if not, handle the error
    check_syscall(written, "write");
}


void display_prompt(int has_executed, int last_status) {
    char prompt_buffer[PROMPT_SIZE];

    if (has_executed == NO_COMMAND_EXECUTED) {
        print_stdout(BASE_PROMPT);
        return;
    }
    // Update the prompt based on the last command's exit status or signal
    if (WIFEXITED(last_status)) {
        snprintf(prompt_buffer, PROMPT_SIZE, EXIT_PROMPT_FMT, WEXITSTATUS(last_status));
    } else if (WIFSIGNALED(last_status)) {
        snprintf(prompt_buffer, PROMPT_SIZE, SIGN_PROMPT_FMT, WTERMSIG(last_status));
    } else {
        snprintf(prompt_buffer, PROMPT_SIZE, "%s", BASE_PROMPT);
    }

    print_stdout(prompt_buffer);
}

// Reads user input from standard input and removes the trailing newline
ssize_t read_command(char *buffer, size_t max_size) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_size - 1);
    check_syscall(bytes_read, "read");

    if (bytes_read > 0) {
        if (buffer[bytes_read - 1] == '\n') {
            buffer[bytes_read - 1] = '\0';
        } else {
            buffer[bytes_read] = '\0';
        }
    }
    return bytes_read;
}

// Evaluates whether the shell loop should terminate (EOF or 'exit' command)
int should_exit(ssize_t bytes_read, const char *command) {
    if (bytes_read == 0) {
        print_stdout(NEWLINE_STR);
        return SHELL_EXIT;
    }
    if (strncmp(command, EXIT_CMD, BUFFER_SIZE) == 0) {
        return SHELL_EXIT;
    }
    return SHELL_CONTINUE;
}

// Spawns a child process to run a single command and returns its wait status
int execute_simple_command(const char *command) {
    pid_t pid = fork();
    check_syscall(pid, "fork");

    if (pid == CHILD_PID) {
        execlp(command, command, (char *)NULL);
        perror("execlp");
        exit(EXIT_FAILURE);
    } else {
        // Wait for the child process to finish and return its exit status
        int status;
        pid_t waited_pid = wait(&status);
        check_syscall(waited_pid, "wait");
        return status;
    }
}

int main(void) {
    char command_buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    int last_status = 0;
    int has_executed = NO_COMMAND_EXECUTED;

    print_stdout(WELCOME_MSG);
    // Main shell loop
    while (1) {
        display_prompt(has_executed, last_status);
        bytes_read = read_command(command_buffer, BUFFER_SIZE);

        if (should_exit(bytes_read, command_buffer) == SHELL_EXIT) {
            print_stdout(BYE_MSG);
            break;
        }
        // Ignore empty lines (when user just presses Enter)
        if (strnlen(command_buffer, BUFFER_SIZE) > 0) {
            last_status = execute_simple_command(command_buffer);
            has_executed = COMMAND_EXECUTED;
        }
    }

    return EXIT_SUCCESS;
}