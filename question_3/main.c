#include "./messages3.c"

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