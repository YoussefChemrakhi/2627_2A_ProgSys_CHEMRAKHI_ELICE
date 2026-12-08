/*
*enseash - ENSEA micro shell
*Question 2: REPL executing simple commands (without arguments). 
*/

#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <sys/types.h>
#include <sys/wait.h>



#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n "
#define PROMPT "enseash %"
#define MAX_MESSAGE_LENGTH 256

#define UNKNOWN_COMMAND_MESSAGE "Command not found\n"
#define COMMAND_BUFFER_SIZE 128


/* Write a whole string on the standard output, exit on failure */


void write_message(const char *message)
{
    size_t length = strnlen(message, MAX_MESSAGE_LENGTH); 

    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE); 
    }
}

/*
*Read one line typed by the user into command (without the final '\n').
*Return the number of characters read, 0 on end of file (<ctrl>+d).
*/

ssize_t read_command(char *command,size_t buffer_size)
{
    ssize_t bytes_read = read(STDIN_FILENO,command, buffer_size -1);

    if(bytes_read==-1){
        perror("read"); 
        exit(EXIT_FAILURE);
    }
    command[bytes_read] = '\0'; 
    if (bytes_read >0 && command[bytes_read-1]=='\n'){
        command[bytes_read -1] = '\0';
    }
    return bytes_read;
}

/* Run a command without arguments in a child process and wait for its end.*/


void execute_command(const char *command)
{
    int status; 
    pid_t pid = fork(); 

    if (pid==-1){
        perror("fork");
        exit(EXIT_FAILURE);
    
    }
    if (pid==0){
        /*Child: replace its code with the requested program, searched in PATH*/
        execlp(command,command, (char *)NULL);
        /*Only reached if execlp failed*/
        write_message(UNKNOWN_COMMAND_MESSAGE);
        exit(EXIT_FAILURE);
    }
    if (wait(&status)==-1){
        perror("wait");
        exit(EXIT_FAILURE);
    }
}

int main(void)
{
    char command[COMMAND_BUFFER_SIZE];
    
    write_message(WELCOME_MESSAGE);
    while(1){
        write_message(PROMPT);
        read_command(command,COMMAND_BUFFER_SIZE); 
        if(command[0] != '\0'){       /*ignore empty lines*/
            execute_command(command); 

        }
    }
    return EXIT_SUCCESS;
}

