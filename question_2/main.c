#include "./messages2.c"

int main(void) {
    char command_buffer[BUFFER_SIZE];

    print_stdout(WELCOME_MSG);

    while (1) {
        print_stdout(PROMPT);
        read_command(command_buffer, BUFFER_SIZE);

        // Ignore empty lines (when user just presses Enter)
        if (strnlen(command_buffer, BUFFER_SIZE) > 0) {
            execute_simple_command(command_buffer);
        }
    }

    return EXIT_SUCCESS;
}