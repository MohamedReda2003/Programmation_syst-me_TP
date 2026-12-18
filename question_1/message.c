#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define BUFFER_SIZE 1024

int main(void) {
    const char *welcome_msg = "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"; // Welcome message
    const char *prompt = "enseash % ";// Prompt
    char buffer[BUFFER_SIZE];// Buffer to store user input: 1024 characters maximum =2^10
    ssize_t bytes_read; // Number of bytes read from standard input

    // Display welcome message
    write(STDOUT_FILENO, welcome_msg, strlen(welcome_msg)); // Display welcome message

    while (1) {
        // Display prompt and read user input
        write(STDOUT_FILENO, prompt, strlen(prompt)); // Display prompt

        // Read user input from standard input and store the result in the buffer
        bytes_read = read(STDIN_FILENO, buffer, BUFFER_SIZE - 1); 


        // Replace the newline character with a null character to terminate the string
        if (buffer[bytes_read - 1] == '\n') {
            buffer[bytes_read - 1] = '\0';
        } else {
            buffer[bytes_read] = '\0';
        }

     
    }

    return EXIT_SUCCESS; // Indicate that the program has finished successfully
}