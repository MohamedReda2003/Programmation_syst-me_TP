#include "./messages4.c"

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