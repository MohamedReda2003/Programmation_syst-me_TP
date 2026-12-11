#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>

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
#define REDIR_OK 0
#define REDIR_SYNTAX_ERROR (-1)
#define FILE_PERMISSIONS 0644

#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L

#define SPACE_CHAR ' '
#define TAB_CHAR '\t'
#define NULL_CHAR '\0'

#define EXIT_CMD "exit"
#define REDIR_IN_TOKEN "<"
#define REDIR_OUT_TOKEN ">"
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define BASE_PROMPT "enseash % "
#define EXIT_PROMPT_FMT "enseash [exit:%d|%ldms] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d|%ldms] %% "
#define BYE_MSG "Bye bye...\n"
#define NEWLINE_STR "\n"
#define SYNTAX_ERR_MSG "Syntax error: missing file for redirection.\n"

//Structure holding the execution outcome of the last command
typedef struct {
    int has_executed;
    int wait_status;
    long elapsed_ms;
} CommandResult;

//Structure holding extracted redirection file paths
typedef struct {
    const char *input_file;
    const char *output_file;
} Redirections;

//Checks syscall return status and exits cleanly on fatal failure
void check_syscall(ssize_t status, const char *error_context) {
    if (status == SYSCALL_ERROR) {
        perror(error_context);
        exit(EXIT_FAILURE);
    }
}

//Writes a null-terminated message to standard output with error checking
void print_stdout(const char *message) {
    size_t length = strnlen(message, BUFFER_SIZE);
    ssize_t written = write(STDOUT_FILENO, message, length);
    check_syscall(written, "write");
}

//Writes an error message to standard error with error checking
void print_stderr(const char *message) {
    size_t length = strnlen(message, BUFFER_SIZE);
    ssize_t written = write(STDERR_FILENO, message, length);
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
    // Update the prompt based on the last command's exit status or signal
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
    size_t length = strnlen(command_line, BUFFER_SIZE);
    // Iterate through the command line, splitting it into arguments based on delimiters
    while (index < length && argc < (max_args - 1)) {
        while (index < length && is_delimiter(command_line[index])) {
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

// Extracts '<' and '>' redirections from argv and compacts remaining command arguments
int extract_redirections(char **argv, int *argc, Redirections *redir) {
    int read_idx = 0;
    int write_idx = 0;

    redir->input_file = NULL;
    redir->output_file = NULL;
    // Iterate through the arguments, identifying redirection tokens and their associated files
    while (read_idx < *argc) {
        if (strncmp(argv[read_idx], REDIR_IN_TOKEN, BUFFER_SIZE) == 0) {
            if (read_idx + 1 >= *argc) {
                return REDIR_SYNTAX_ERROR;
            }
            redir->input_file = argv[read_idx + 1];
            read_idx += 2;
        } else if (strncmp(argv[read_idx], REDIR_OUT_TOKEN, BUFFER_SIZE) == 0) {
            if (read_idx + 1 >= *argc) {
                return REDIR_SYNTAX_ERROR;
            }
            redir->output_file = argv[read_idx + 1];
            read_idx += 2;
        } else {
            argv[write_idx] = argv[read_idx];
            write_idx++;
            read_idx++;
        }
    }
    // Null-terminate the compacted argument list and update argc
    argv[write_idx] = NULL;
    *argc = write_idx;
    return REDIR_OK;
}

// Applies stdin and stdout file redirections inside the child process
void apply_redirections(Redirections redir) {
    if (redir.input_file != NULL) {
        int input_fd = open(redir.input_file, O_RDONLY);
        check_syscall(input_fd, "open input");
        check_syscall(dup2(input_fd, STDIN_FILENO), "dup2 input");
        check_syscall(close(input_fd), "close input");
    }
    // Apply output redirection if specified
    if (redir.output_file != NULL) {
        int output_fd = open(redir.output_file, O_WRONLY | O_CREAT | O_TRUNC, FILE_PERMISSIONS);
        check_syscall(output_fd, "open output");
        check_syscall(dup2(output_fd, STDOUT_FILENO), "dup2 output");
        check_syscall(close(output_fd), "close output");
    }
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

// Executes a command with arguments and optional redirections, measuring duration
CommandResult execute_command(char *const argv[], Redirections redir) {
    struct timespec start_time;
    struct timespec end_time;
    CommandResult result;

    check_syscall(clock_gettime(CLOCK_MONOTONIC, &start_time), "clock_gettime");

    pid_t pid = fork();
    check_syscall(pid, "fork");

    if (pid == CHILD_PID) {
        apply_redirections(redir);
        execvp(argv[0], argv);
        perror("execvp");
        exit(EXIT_FAILURE);
    } else {
        int status;
        pid_t waited_pid = wait(&status);
        check_syscall(waited_pid, "wait");
        check_syscall(clock_gettime(CLOCK_MONOTONIC, &end_time), "clock_gettime");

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

        if (bytes_read == 0) {
            should_exit(bytes_read, NULL);
            print_stdout(BYE_MSG);
            break;
        }

        int argc = parse_arguments(command_buffer, argv, MAX_ARGS);

        if (should_exit(bytes_read, argv[0]) == SHELL_EXIT) {
            print_stdout(BYE_MSG);
            break;
        }

        if (argc > NO_ARGS) {
            Redirections redir;
            if (extract_redirections(argv, &argc, &redir) == REDIR_SYNTAX_ERROR) {
                print_stderr(SYNTAX_ERR_MSG);
            } else if (argc > NO_ARGS) {
                last_result = execute_command(argv, redir);
            }
        }
    }

    return EXIT_SUCCESS;
}