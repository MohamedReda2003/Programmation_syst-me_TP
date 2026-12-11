#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>

#define BUFFER_SIZE 1024
#define EXIT_CMD "exit"

// Writes a null-terminated message to standard output
#define WELCOME_MSG "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define BYE_MSG "Bye bye...\n"
#define ERR_FORK_MSG "Error: fork failed.\n"
#define ERR_EXEC_MSG "Command not found or execution failed.\n"

// Writes a null-terminated message to standard output
void print_stdout(const char *message) {
    write(STDOUT_FILENO, message, strnlen(message, BUFFER_SIZE));
}

// Writes a null-terminated message to standard error
void print_stderr(const char *message) {
    write(STDERR_FILENO, message, strnlen(message, BUFFER_SIZE));
}

// Reads user input from standard input and removes the trailing newline
ssize_t read_command(char *buffer, size_t max_size) {
    ssize_t bytes_read = read(STDIN_FILENO, buffer, max_size - 1);
    // Check for read errors
    if (bytes_read > 0) {
        if (buffer[bytes_read - 1] == '\n') {
            buffer[bytes_read - 1] = '\0';
        } else {
            buffer[bytes_read] = '\0';
        }
    }
    return bytes_read;
}

// Checks if the user requested to exit the shell (EOF or 'exit' command)
int should_exit(ssize_t bytes_read, const char *command) {
    if (bytes_read <= 0) {
        print_stdout("\n");
        return 1;
    }
    if (strncmp(command, EXIT_CMD, BUFFER_SIZE) == 0) {
        return 1;
    }
    return 0;
}

// Spawns a child process to run a single command
void execute_simple_command(const char *command) {
    pid_t pid = fork();

    if (pid < 0) {
        print_stderr(ERR_FORK_MSG);
        return;
    }

    if (pid == 0) {
   
        execlp(command, command, (char *)NULL);
        
  
        print_stderr(ERR_EXEC_MSG);
        exit(EXIT_FAILURE);
    } else {
   
        int status;
        wait(&status);
    }
}
// Main function implementing the shell loop
int main(void) {
    char command_buffer[BUFFER_SIZE];
    ssize_t bytes_read;

    print_stdout(WELCOME_MSG);
    // Main shell loop
    while (1) {
        print_stdout(PROMPT);
        bytes_read = read_command(command_buffer, BUFFER_SIZE);

        // Check if the user requested to exit the shell (EOF or 'exit' command)
        if (should_exit(bytes_read, command_buffer)) {
            print_stdout(BYE_MSG);
            break;
        }

    
        if (strnlen(command_buffer, BUFFER_SIZE) > 0) {
            execute_simple_command(command_buffer);
        }
    }

    return EXIT_SUCCESS;
}