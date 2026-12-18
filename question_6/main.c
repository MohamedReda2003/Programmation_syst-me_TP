#include "messages6.c"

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