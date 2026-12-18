#include "./messages7.c"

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