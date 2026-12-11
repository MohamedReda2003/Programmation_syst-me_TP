#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>

#define BUFFER_SIZE 1024

#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\n"
#define PROMPT "enseash % "
#define ERR_FORK_MSG "Error: fork failed.\n"
#define ERR_EXEC_MSG "Command not found or execution failed.\n"

/* Displays a null-terminated string on standard output using write */
void print_stdout(const char *message) {
    write(STDOUT_FILENO, message, strnlen(message, BUFFER_SIZE));
}

/* Displays an error message on standard error using write */
void print_stderr(const char *message) {
    write(STDERR_FILENO, message, strnlen(message, BUFFER_SIZE));
}

/* Reads user input from standard input and removes the trailing newline */
ssize_t read_command(char *buffer, size_t max_size) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_size - 1);

    if (bytes_read > 0) {
        if (buffer[bytes_read - 1] == '\n') {
            buffer[bytes_read - 1] = '\0';
        } else {
            buffer[bytes_read] = '\0';
        }
    }
    return bytes_read;
}



/* Forks a child process to execute a single command without arguments */
void execute_simple_command(const char *command) {
    pid_t pid = fork();

    if (pid < 0) {
        print_stderr(ERR_FORK_MSG);
        return;
    }

    if (pid == 0) {
        /* Child process: replace current image with the requested command */
        execlp(command, command, (char *)NULL);
        
        /* execlp only returns if an error occurred */
        print_stderr(ERR_EXEC_MSG);
        exit(EXIT_FAILURE);
    } else {
        /* Parent process: wait for the child process to complete */
        int status;
        wait(&status);
    }
}

int main(void) {
    char command_buffer[BUFFER_SIZE];

    print_stdout(WELCOME_MSG);

    while (1) {
        print_stdout(PROMPT);
        read_command(command_buffer, BUFFER_SIZE);

        /* Ignore empty lines (when user just presses Enter) */
        if (strnlen(command_buffer, BUFFER_SIZE) > 0) {
            execute_simple_command(command_buffer);
        }
    }

    return EXIT_SUCCESS;
}