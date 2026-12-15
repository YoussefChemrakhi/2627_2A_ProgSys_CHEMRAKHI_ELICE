/*
 * enseash - ENSEA micro shell
 * Question 6: execute complex commands (with arguments).
 */
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>      /* perror and snprintf only, printf is not used */
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>

#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n"
#define PROMPT "enseash % "
#define UNKNOWN_COMMAND_MESSAGE "Command not found\n"
#define GOODBYE_MESSAGE "Bye bye...\n"
#define EXIT_COMMAND "exit"
#define PROMPT_EXIT "enseash [exit:%d|%ldms] %% "
#define PROMPT_SIGNAL "enseash [sign:%d|%ldms] %% "
#define MS_PER_SECOND 1000
#define NS_PER_MS 1000000
#define PROMPT_SIZE 64
#define MAX_MESSAGE_LENGTH 256
#define COMMAND_BUFFER_SIZE 128
#define MAX_ARGUMENTS 32
#define ARGUMENT_SEPARATORS " \t"

/* Write a whole string on the standard output, exit on failure. */
void write_message(const char *message)
{
    size_t length = strnlen(message, MAX_MESSAGE_LENGTH);

    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE);
    }
}

/*
 * Read one line typed by the user into command (without the final '\n').
 * Return the number of bytes read: 0 means end of file (<ctrl>+d).
 */
ssize_t read_command(char *command, size_t buffer_size)
{
    ssize_t bytes_read = read(STDIN_FILENO, command, buffer_size - 1);

    if (bytes_read == -1) {
        perror("read");
        exit(EXIT_FAILURE);
    }
    command[bytes_read] = '\0';
    if (bytes_read > 0 && command[bytes_read - 1] == '\n') {
        command[bytes_read - 1] = '\0';
    }
    return bytes_read;
}

/* Return 1 if the user typed the exit command, 0 otherwise. */
int is_exit_command(const char *command)
{
    return strncmp(command, EXIT_COMMAND, COMMAND_BUFFER_SIZE) == 0;
}

/*
 * Cut the command into words: "ls -l" gives arguments = {"ls", "-l", NULL}.
 * Warning: strtok modifies command (it puts '\0' between the words).
 */
void split_arguments(char *command, char *arguments[])
{
    int count = 0;
    char *word = strtok(command, ARGUMENT_SEPARATORS);

    while (word != NULL && count < MAX_ARGUMENTS - 1) {
        arguments[count] = word;
        count++;
        word = strtok(NULL, ARGUMENT_SEPARATORS);
    }
    arguments[count] = NULL;   /* execvp needs a NULL at the end of the list */
}

/* Run a command, wait for its end and return how it ended (status). */
int execute_command(char *command)
{
    int status;
    char *arguments[MAX_ARGUMENTS];
    pid_t pid;

    split_arguments(command, arguments);
    pid = fork();

    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }
    if (pid == 0) {
        /* Child: replace its code with the requested program, searched in PATH */
        execvp(arguments[0], arguments);
        /* Only reached if execvp failed */
        write_message(UNKNOWN_COMMAND_MESSAGE);
        exit(EXIT_FAILURE);
    }
    /* Father: wait for the child before printing the next prompt */
    if (wait(&status) == -1) {
        perror("wait");
        exit(EXIT_FAILURE);
    }
    return status;
}

/* Store the current time in *time, exit on failure. */
void get_time(struct timespec *time)
{
    if (clock_gettime(CLOCK_MONOTONIC, time) == -1) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
}

/* Return the time between start and end, in milliseconds. */
long elapsed_ms(struct timespec start, struct timespec end)
{
    return (end.tv_sec - start.tv_sec) * MS_PER_SECOND
           + (end.tv_nsec - start.tv_nsec) / NS_PER_MS;
}

/* Write the prompt with the exit code (or signal) and the time of the previous command. */
void write_status_prompt(int status, long time_ms)
{
    char prompt[PROMPT_SIZE];

    if (WIFEXITED(status)) {
        snprintf(prompt, PROMPT_SIZE, PROMPT_EXIT, WEXITSTATUS(status), time_ms);
    } else {
        snprintf(prompt, PROMPT_SIZE, PROMPT_SIGNAL, WTERMSIG(status), time_ms);
    }
    write_message(prompt);
}

int main(void)
{
    char command[COMMAND_BUFFER_SIZE];
    int status;
    struct timespec start;
    struct timespec end;

    write_message(WELCOME_MESSAGE);
    write_message(PROMPT);
    while (1) {
        /* 0 bytes read: the user pressed <ctrl>+d */
        if (read_command(command, COMMAND_BUFFER_SIZE) == 0) {
            break;
        }
        if (is_exit_command(command)) {
            break;
        }
        if (command[0] != '\0') {
            get_time(&start);
            status = execute_command(command);
            get_time(&end);
            write_status_prompt(status, elapsed_ms(start, end));
        } else {
            write_message(PROMPT);   /* empty line: plain prompt */
        }
    }
    write_message(GOODBYE_MESSAGE);
    return EXIT_SUCCESS;
}