/*
*enseash - ENSEA micro shell
*Question 1: display a welcome message and a prompt.
*/

#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>



#define WELCOME_MESSAGE "Bienvenue dans le Shell ENSEA.\nPour quitter, tapez 'exit'.\n "
#define PROMPT "enseash %"
#define MAX_MESSAGE_LENGTH 256


/* Write a whole string on the standard output, exit on failure */


void write_message(const char *message)
{
    size_t length = strnlen(message, MAX_MESSAGE_LENGTH); 

    if (write(STDOUT_FILENO, message, length) == -1) {
        perror("write");
        exit(EXIT_FAILURE); 
    }
}

int main(void)
{
    write_message(WELCOME_MESSAGE); 
    write_message(PROMPT); 
    return EXIT_SUCCESS; 
}