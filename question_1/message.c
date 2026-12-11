#include <unistd.h>
#include <string.h>
#include <stdlib.h>

#define BUFFER_SIZE 1024

int main(void) {
    const char *welcome_msg = "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n";
    const char *bye_msg = "Bye bye...\n";
    const char *prompt = "enseash % ";
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;

    write(STDOUT_FILENO, welcome_msg, strlen(welcome_msg));

    while (1) {
        write(STDOUT_FILENO, prompt, strlen(prompt));

        bytes_read = read(STDIN_FILENO, buffer, BUFFER_SIZE - 1);

        // Gestion de Ctrl+D (EOF)
        if (bytes_read <= 0) {
            write(STDOUT_FILENO, "\n", 1);
            write(STDOUT_FILENO, bye_msg, strlen(bye_msg));
            break;
        }

        // Remplacer le '\n' final (touche Entrée) par '\0' pour nettoyer la chaîne
        if (buffer[bytes_read - 1] == '\n') {
            buffer[bytes_read - 1] = '\0';
        } else {
            buffer[bytes_read] = '\0';
        }

        // Vérifier si l'utilisateur a tapé "exit"
        if (strcmp(buffer, "exit") == 0) {
            write(STDOUT_FILENO, bye_msg, strlen(bye_msg));
            break;
        }
    }

    return EXIT_SUCCESS;
}