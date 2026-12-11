#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <sys/wait.h>
#include <sys/types.h>

#define BUFFER_SIZE 1024
#define PROMPT_SIZE 64
#define MAX_ARGS 64
#define SYSCALL_ERROR (-1)
#define CHILD_PID 0
#define SHELL_CONTINUE 0
#define SHELL_EXIT 1
#define NO_COMMAND_EXECUTED 0
#define COMMAND_EXECUTED 1
#define NO_ARGS 0

#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L

#define SPACE_CHAR ' '
#define TAB_CHAR '\t'
#define NULL_CHAR '\0'

#define EXIT_CMD "exit"
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d|%ldms] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d|%ldms] %% "
#define BYE_MSG "Bye bye...\n"
#define NEWLINE_STR "\n"

// Structure holding the execution outcome of the last command
typedef struct {
    int has_executed;
    int wait_status;
    long elapsed_ms;
} CommandResult;

// Checks syscall return status and exits cleanly on fatal failure
void check_syscall(ssize_t status, const char *error_context) {
    if (status == SYSCALL_ERROR) {
        perror(error_context);
        exit(EXIT_FAILURE);
    }
}

// Writes a null-terminated message to standard output with error checking
void print_stdout(const char *message) {
    size_t length = strnlen(message, BUFFER_SIZE);
    ssize_t written = write(STDOUT_FILENO, message, length);
    check_syscall(written, "write");
}

// Computes the elapsed duration in milliseconds between two monotonic timestamps
long compute_elapsed_ms(struct timespec start, struct timespec end) {
    long seconds_diff = (end.tv_sec - start.tv_sec) * MS_PER_SEC;
    long nanoseconds_diff = (end.tv_nsec - start.tv_nsec) / NS_PER_MS;
    return seconds_diff + nanoseconds_diff;
}

// Formats and displays the shell prompt with exit/signal status and execution time
void display_prompt(CommandResult last_result) {
    char prompt_buffer[PROMPT_SIZE];

    if (last_result.has_executed == NO_COMMAND_EXECUTED) {
        print_stdout(BASE_PROMPT);
        return;
    }

    if (WIFEXITED(last_result.wait_status)) {
        snprintf(prompt_buffer, PROMPT_SIZE, EXIT_PROMPT_FMT,
                 WEXITSTATUS(last_result.wait_status), last_result.elapsed_ms);
    } else if (WIFSIGNALED(last_result.wait_status)) {
        snprintf(prompt_buffer, PROMPT_SIZE, SIGN_PROMPT_FMT,
                 WTERMSIG(last_result.wait_status), last_result.elapsed_ms);
    } else {
        snprintf(prompt_buffer, PROMPT_SIZE, "%s", BASE_PROMPT);
    }

    print_stdout(prompt_buffer);
}

// Reads user input from standard input and strips the trailing newline
ssize_t read_command(char *buffer, size_t max_size) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_size - 1);
    check_syscall(bytes_read, "read");
    // Strip the trailing newline character if present
    if (bytes_read > 0) {
        if (buffer[bytes_read - 1] == '\n') {
            buffer[bytes_read - 1] = NULL_CHAR;
        } else {
            buffer[bytes_read] = NULL_CHAR;
        }
    }
    return bytes_read;
}

// Checks if a character is a whitespace delimiter (space or tab)
int is_delimiter(char character) {
    return (character == SPACE_CHAR || character == TAB_CHAR);
}

// Splits the command line in-place into a NULL-terminated array of arguments
int parse_arguments(char *command_line, char **argv, int max_args) {
    int argc = 0;
    size_t index = 0;
    // Iterate through the command line, splitting it into arguments based on delimiters
    size_t length = strnlen(command_line, BUFFER_SIZE);
    while (index < length && argc < (max_args - 1)) {
        while (index < length && is_delimiter(command_line[index])) {
            // Replace delimiters with NULL_CHAR to terminate previous argument
            command_line[index] = NULL_CHAR;
            index++;
        }
        if (index >= length) {
            break;
        }

        argv[argc] = &command_line[index];
        argc++;

        while (index < length && !is_delimiter(command_line[index])) {
            index++;
        }
    }

    argv[argc] = NULL;
    return argc;
}

// Evaluates whether the shell loop should terminate (EOF or 'exit' command)
int should_exit(ssize_t bytes_read, const char *first_arg) {
    if (bytes_read == 0) {
        print_stdout(NEWLINE_STR);
        return SHELL_EXIT;
    }
    if (first_arg != NULL && strncmp(first_arg, EXIT_CMD, BUFFER_SIZE) == 0) {
        return SHELL_EXIT;
    }
    return SHELL_CONTINUE;
}

// Executes a command with arguments in a child process and measures its duration
CommandResult execute_command(char *const argv[]) {
    struct timespec start_time;
    struct timespec end_time;
    CommandResult result;
    // Record the start time before forking
    check_syscall(clock_gettime(CLOCK_MONOTONIC, &start_time), "clock_gettime");

    pid_t pid = fork();
    check_syscall(pid, "fork");
    // In the child process, execute the command using execvp
    if (pid == CHILD_PID) {
        execvp(argv[0], argv);
        perror("execvp");
        exit(EXIT_FAILURE);
    } else {
        int status;
        pid_t waited_pid = wait(&status);
        check_syscall(waited_pid, "wait");
        check_syscall(clock_gettime(CLOCK_MONOTONIC, &end_time), "clock_gettime");

        // Populate the result structure with execution details
        result.has_executed = COMMAND_EXECUTED;
        result.wait_status = status;
        result.elapsed_ms = compute_elapsed_ms(start_time, end_time);
        return result;
    }
}

int main(void) {
    char command_buffer[BUFFER_SIZE];
    char *argv[MAX_ARGS];
    ssize_t bytes_read;
    CommandResult last_result = {NO_COMMAND_EXECUTED, 0, 0};

    print_stdout(WELCOME_MSG);
    // Main shell loop
    while (1) {
        display_prompt(last_result);
        bytes_read = read_command(command_buffer, BUFFER_SIZE);
        // Check for EOF (Ctrl+D) or 'exit' command to terminate the shell
        if (bytes_read == 0) {
            should_exit(bytes_read, NULL);
            print_stdout(BYE_MSG);
            break;
        }
        // Parse the command line into arguments
        int argc = parse_arguments(command_buffer, argv, MAX_ARGS);
        // Check if the shell should exit based on the first argument
        if (should_exit(bytes_read, argv[0]) == SHELL_EXIT) {
            print_stdout(BYE_MSG);
            break;
        }
        // Execute the command if there are any arguments provided
        if (argc > NO_ARGS) {
            last_result = execute_command(argv);
        }
    }

    return EXIT_SUCCESS;
}