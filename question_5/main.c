#include "./messages5.c"

int main(void) {
    char command_buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    
    CommandResult last_result = {NO_COMMAND_EXECUTED, init_wait_status, init_elapsed_time};

    print_stdout(WELCOME_MSG);

    while (1) {
        display_prompt(last_result);
        bytes_read = read_command(command_buffer, BUFFER_SIZE);

        if (should_exit(bytes_read, command_buffer) == SHELL_EXIT) {
            print_stdout(BYE_MSG);
            break;
        }

        if (strnlen(command_buffer, BUFFER_SIZE) > 0) {
            last_result = execute_simple_command(command_buffer);
        }
    }

    return EXIT_SUCCESS;
}