#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>
#include "../question_2/messages2.c"

#define EXIT_CMD "exit"



#define BYE_MSG "Bye bye...\n"




// Checks if the user requested to exit the shell (EOF or 'exit' command)
int should_exit(ssize_t bytes_read, const char *command) {
    if (bytes_read <= 0) {
        // User sent EOF (Ctrl+D) or an error occurred while reading input
        print_stdout("\n");
        return 1;
    }
    if (strncmp(command, EXIT_CMD, BUFFER_SIZE) == 0) {
        return 1;
    }
    return 0;
}

