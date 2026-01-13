#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell.h"
#include "interpreter.h"
#include "shellmemory.h"

int parseInput(char ui[]);

// Start of everything
int main(int argc, char *argv[]) {
    // Print shell memory size at startup
    printf("Frame Store Size = %i; Variable Store Size = %i\n", FRAMESIZE,
           VARMEMSIZE);
    char prompt = '$';          // Shell prompt
    char userInput[MAX_USER_INPUT];     // user's input stored here
    int errorCode = 0;          // zero means no error, default

    //init user input
    for (int i = 0; i < MAX_USER_INPUT; i++) {
        userInput[i] = '\0';
    }

    //init shell memory
    mem_init();
    while (1) {
        // using isatty from unistd library to check if the input is from terminal
        // if the input is not from terminal, we are in batch mode                      
        if (isatty(fileno(stdin))) {
            printf("%c ", prompt);      // only show $ in interactive mode
        }
        // detect end of file for batch mode and terminate
        if (fgets(userInput, MAX_USER_INPUT - 1, stdin) == NULL) {
            break;              // EOF → exit loop (batch file finished)
        }
        // here you should check the unistd library 
        // so that you can find a way to not display $ in the batch mode
        errorCode = parseInput(userInput);
        if (errorCode == -1)
            exit(99);           // ignore all other errors
        memset(userInput, 0, sizeof(userInput));
    }

    return 0;
}

int wordEnding(char c) {
    // You may want to add ';' to this at some point,
    // or you may want to find a different way to implement chains.
    return c == '\0' || c == '\n' || c == ' ';
}

int parseInput(char inp[]) {
    char tmp[200], *words[100];
    int ix = 0, w;
    int wordlen;
    int errorCode;
    int length = 0;
    int command_count = 0;
    char inp_copy[200];
    strcpy(inp_copy, inp);

    // split input into seperate commands with delimiter ;
    char *curr_command = strtok(inp_copy, ";");
    while (curr_command != NULL && command_count < 10) {
        w = 0;
        for (ix = 0; curr_command[ix] == ' ' && length < 1000; ix++, length++); // skip white spaces
        // extract curr_command
        while (curr_command[ix] != '\n' && curr_command[ix] != '\0'
               && length < 1000) {
            // extract a word
            for (wordlen = 0; !wordEnding(curr_command[ix]) && length < 1000;
                 ix++, wordlen++, length++) {
                tmp[wordlen] = curr_command[ix];
            }
            tmp[wordlen] = '\0';
            words[w] = strdup(tmp);
            w++;
            if (curr_command[ix] == '\0')
                break;
            ix++;
        }

        errorCode = interpreter(words, w);
        curr_command = strtok(NULL, ";");
        command_count++;
    }
    return errorCode;
}
