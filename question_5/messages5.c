#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include "../question_4/messages4.c"


#define MS_PER_SEC 1000L
#define NS_PER_MS 1000000L

// Constants for prompt formatting
#define EXIT_PROMPT_FMT old_EXIT_PROMPT_FMT
#define SIGN_PROMPT_FMT old_SIGN_PROMPT_FMT


#define display_prompt old_display_prompt
#define execute_simple_command old_execute_simple_command

#define EXIT_PROMPT_FMT "enseash [exit:%d|%ldms] %% "
#define SIGN_PROMPT_FMT "enseash [sign:%d|%ldms] %% "


//Structure holding the execution outcome of the last command 
typedef struct {
    int has_executed;
    int wait_status;
    long elapsed_ms;
} CommandResult;

//Computes the elapsed duration in milliseconds between two monotonic timestamps
long compute_elapsed_ms(struct timespec start, struct timespec end) {
    long seconds_diff = (end.tv_sec - start.tv_sec) * MS_PER_SEC;
    long nanoseconds_diff = (end.tv_nsec - start.tv_nsec) / NS_PER_MS;
    return seconds_diff + nanoseconds_diff;
}

//Formats and displays the shell prompt with exit/signal status and execution time
void display_prompt(CommandResult last_result) {
    char prompt_buffer[PROMPT_SIZE];

    if (last_result.has_executed == NO_COMMAND_EXECUTED) {
        print_stdout(BASE_PROMPT);
        return;
    }

    if (WIFEXITED(last_result.wait_status)) {
        snprintf(prompt_buffer, PROMPT_SIZE, EXIT_PROMPT_FMT,
                 WEXITSTATUS(last_result.wait_status), last_result.elapsed_ms);
    } else if (WIFSIGNALED(last_result.wait_status)) {
        snprintf(prompt_buffer, PROMPT_SIZE, SIGN_PROMPT_FMT,
                 WTERMSIG(last_result.wait_status), last_result.elapsed_ms);
    } else {
        snprintf(prompt_buffer, PROMPT_SIZE, "%s", BASE_PROMPT);
    }

    print_stdout(prompt_buffer);
}




// Executes a single command in a child process and measures its execution duration
CommandResult execute_simple_command(const char *command) {
    struct timespec start_time;
    struct timespec end_time;
    CommandResult result;

    check_syscall(clock_gettime(CLOCK_MONOTONIC, &start_time), "clock_gettime");

    pid_t pid = fork();
    check_syscall(pid, "fork");

    if (pid == CHILD_PID) {
        execlp(command, command, (char *)NULL);
        perror("execlp");
        exit(EXIT_FAILURE);
    } else {
        int status;
        pid_t waited_pid = wait(&status);
        check_syscall(waited_pid, "wait");
        check_syscall(clock_gettime(CLOCK_MONOTONIC, &end_time), "clock_gettime");

        result.has_executed = COMMAND_EXECUTED;
        result.wait_status = status;
        result.elapsed_ms = compute_elapsed_ms(start_time, end_time);
        return result;
    }
}

