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
#include "../question_6/messages6.c"
#define execute_command execute_command_old
#define print_stdout print_stdout_old



//Structure holding extracted redirection file paths
typedef struct {
    const char *input_file;
    const char *output_file;
} Redirections;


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

