#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/wait.h>
#include "shellmemory.h"
#include "shell.h"
#include "scheduler.h"

int MAX_ARGS_SIZE = 6;

int time_counter = 1;

int badcommand() {
    printf("Unknown Command\n");
    return 1;
}

// Error for an invalid "my_mkdir" command use
int badcommandMyMkdir() {
    printf("Bad command: my_mkdir\n");
    return 2;
}

// For source command only
int badcommandFileDoesNotExist() {
    printf("Bad command: File not found\n");
    return 3;
}

// Error for an invalid "my_cd" command use
int badcommandMyCd() {
    printf("Bad command: my_cd\n");
    return 4;
}

int badcommandMissingArguments() {
    printf("Bad command: Missing Arguments\n");
    return 5;
}

int badcommandRun() {
    printf("Bad command: run\n");
    return 6;
}

int help();
int quit();
int set(char *var, char *value);
int print(char *var);
int source(char *script);
int echo(char *value);
int my_ls();
int my_mkdir(char *name);
int my_touch(char *filename);
int my_cd(char *dirname);
int run(char *args[], int args_size);
int exec(char *args[], int args_size);
int run_non_preemptive();
int run_RR(int linesPerTurn);
void sortBySJFWithBackgroundPriority(bool background);
int fetchCurrentPageNumber(int pc);
int fetchCurrentPageOffset(int pc);
void handlePageFault();
// Interpret commands and their arguments
int interpreter(char *command_args[], int args_size) {
    int i;

    if (args_size < 1 || args_size > MAX_ARGS_SIZE) {
        return badcommand();
    }

    for (i = 0; i < args_size; i++) {   // terminate args at newlines
        command_args[i][strcspn(command_args[i], "\r\n")] = 0;
    }

    if (strcmp(command_args[0], "help") == 0) {
        //help
        if (args_size != 1)
            return badcommand();
        return help();

    } else if (strcmp(command_args[0], "quit") == 0) {
        //quit
        if (args_size != 1)
            return badcommand();
        return quit();

    } else if (strcmp(command_args[0], "set") == 0) {
        //set
        if (args_size != 3)
            return badcommand();
        return set(command_args[1], command_args[2]);

    } else if (strcmp(command_args[0], "print") == 0) {
        if (args_size != 2)
            return badcommand();
        return print(command_args[1]);

    } else if (strcmp(command_args[0], "source") == 0) {
        if (args_size != 2)
            return badcommand();
        return source(command_args[1]);

    } else if (strcmp(command_args[0], "echo") == 0) {
        //echo
        if (args_size != 2)
            return badcommand();
        return echo(command_args[1]);
    } else if (strcmp(command_args[0], "my_ls") == 0) {
        //my_ls
        if (args_size != 1)
            return badcommand();
        return my_ls();
    } else if (strcmp(command_args[0], "my_mkdir") == 0) {
        //my_mkdir
        if (args_size != 2)
            return badcommand();
        return my_mkdir(command_args[1]);
    } else if (strcmp(command_args[0], "my_touch") == 0) {
        //my_touch
        if (args_size != 2)
            return badcommand();
        return my_touch(command_args[1]);
    } else if (strcmp(command_args[0], "my_cd") == 0) {
        //my_cd
        if (args_size != 2)
            return badcommand();
        return my_cd(command_args[1]);
    } else if (strcmp(command_args[0], "run") == 0) {
        //run (fork-exec-wait)
        if (args_size < 2) {
            return badcommandMissingArguments();
        }
        return run(&command_args[1], args_size - 1);
    } else if (strcmp(command_args[0], "exec") == 0) {
        //exec
        if (args_size < 3 || args_size > 6) {
            return badcommand();
        }
        return exec(command_args, args_size);
    } else
        return badcommand();
}

int help() {

    // note the literal tab characters here for alignment
    char help_string[] = "COMMAND			DESCRIPTION\n \
help			Displays all the commands\n \
quit			Exits / terminates the shell with “Bye!”\n \
set VAR STRING		Assigns a value to shell memory\n \
print VAR		Displays the STRING assigned to VAR\n \
source SCRIPT.TXT	Executes the file SCRIPT.TXT\n ";
    printf("%s\n", help_string);
    return 0;
}

int quit() {
    printf("Bye!\n");
    exit(0);
}

int set(char *var, char *value) {
    // Challenge: allow setting VAR to the rest of the input line,
    // possibly including spaces.

    // Hint: Since "value" might contain multiple tokens, you'll need to loop
    // through them, concatenate each token to the buffer, and handle spacing
    // appropriately. Investigate how `strcat` works and how you can use it
    // effectively here.

    mem_set_value(var, value);
    return 0;
}


int print(char *var) {
    printf("%s\n", mem_get_value(var));
    return 0;
}

int source(char *script) {
    int errCode = 0;

    // load source code into the OS Shell memory, save returned PCB
    PCB *pcb = load_script(script);
    if (pcb == NULL)
        return badcommandFileDoesNotExist();

    enqueue(pcb);

    errCode = run_non_preemptive();
    clear_script();

    return errCode;
}

int echo(char *value) {
    // check if the input is a variable
    if (value[0] == '$') {
        char *varName = value + 1;
        char *varValue = mem_get_value(varName);
        // if the variable doesn't exist, then print empty line
        if (strcmp(varValue, "Variable does not exist") == 0) {
            printf("\n");
        }
        // if the variable does exist, print its value
        else {
            printf("%s\n", varValue);
            free(varValue);
        }
    }
    // input is a plain string, just print it
    else {
        printf("%s\n", value);
    }

    return 0;
}

// Comparison function for qsort used in my_ls()
// Compares two strings and determines their order.
// Special handling: always place "." and ".." at the beginning.
// Otherwise, sort alphabetically in ASCII order (numbers → uppercase → lowercase).
// Returns:
//   - Negative value if name1 should come before name2
//   - Zero if they are equal
//   - Positive value if name1 should come after name2
int cmp(const void *a, const void *b) {
    const char *name1 = *(const char **) a;
    const char *name2 = *(const char **) b;

    // Special handling: put "." and ".." first
    if (strcmp(name1, ".") == 0)
        return -1;
    if (strcmp(name2, ".") == 0)
        return 1;
    if (strcmp(name1, "..") == 0)
        return -1;
    if (strcmp(name2, "..") == 0)
        return 1;

    char c1 = name1[0];
    char c2 = name2[0];

    // If both first characters are letters, compare them case-insensitively
    // This ensures alphabetical order takes priority over ASCII values,
    // so that, for example, 'a', 'B', 'b' will sort as 'a', 'B', 'b' 
    // instead of 'B', 'a', 'b' (which would happen with plain ASCII comparison)
    if (isalpha(c1) && isalpha(c2)) {
        char lc1 = tolower(c1);
        char lc2 = tolower(c2);
        if (lc1 != lc2)
            return lc1 - lc2;
    }
    // Otherwise, fall back to ASCII comparison
    return strcmp(name1, name2);
}

int my_ls() {
    DIR *dir = opendir(".");

    struct dirent *entry;
    char *names[1024];          // store names
    int count = 0;

    // Read all entries in the current directory
    while ((entry = readdir(dir)) != NULL) {
        names[count++] = strdup(entry->d_name); // copy name to array
        if (count >= 1024)
            break;              // prevent overflow
    }

    closedir(dir);

    // Sort the names with cmp()
    qsort(names, count, sizeof(char *), cmp);

    // Print all names
    for (int i = 0; i < count; i++) {
        printf("%s\n", names[i]);
        free(names[i]);         // free allocated memory
    }

    return 0;
}

int my_mkdir(char *name) {
    char dirname[100];          // final directory name to create

    // Check if the input starts with '$' → use variable from shell memory
    if (name[0] == '$') {
        char *varName = name + 1;       // remove '$' to get variable name
        char *varValue = mem_get_value(varName);        // get value from shell memory

        // Check if variable exists
        if (strcmp(varValue, "Variable does not exist") == 0) {
            return badcommandMyMkdir();
        }
        // Check if variable contains only a single alphanumeric token
        for (int i = 0; varValue[i] != '\0'; i++) {
            if (!isalnum(varValue[i])) {        // if any char is not alphanumeric
                free(varValue);
                return badcommandMyMkdir();
            }
        }

        strcpy(dirname, varValue);      // valid → use as directory name
        free(varValue);
    } else {
        // Input is plain string → use directly
        strcpy(dirname, name);
    }

    // Create the directory with full permissions (read/write/execute)
    mkdir(dirname, 0777);

    return 0;
}

int my_touch(char *filename) {
    // Open the file in "write" mode; creates file if it doesn't exist
    FILE *fp = fopen(filename, "w");

    // Close the file immediately (empty file created)
    fclose(fp);

    return 0;
}

int my_cd(char *dirname) {
    // Attempt to change directory
    if (chdir(dirname) != 0) {
        // directory does not exist
        return badcommandMyCd();
    }

    return 0;
}

int run(char *args[], int args_size) {
    fflush(stdout);
    pid_t pid = fork();
    if (pid == -1) {
        // Forking process error
        return badcommandRun();
    } else if (pid == 0) {
        //Child processs

        //Need to init exec_args param
        char *exec_args[args_size + 1];
        for (int i = 0; i < args_size; i++) {
            exec_args[i] = args[i];
        }
        exec_args[args_size] = NULL;
        execvp(exec_args[0], exec_args);

    } else {
        // Parent process
        waitpid(pid, NULL, 0);
    }
    return 0;
}

int exec(char *args[], int args_size) {
    int errCode = 0;

    // Parse command
    bool background = (strcmp(args[args_size - 1], "#") == 0);
    char *policy = background ? args[args_size - 2] : args[args_size - 1];

    char *prog1 = args[1];

    int offset = background ? 1 : 0;
    char *prog2 = (args_size >= 4 + offset) ? args[2] : NULL;
    char *prog3 = (args_size == 5 + offset) ? args[3] : NULL;

    // Prepend rest of lines of stdin as new process if background mode is enabled
    if (background) {
        PCB *pcb = load_stdin();
        prependQueue(pcb);
    }
    // Validate policy
    if (strcmp(policy, "FCFS") && strcmp(policy, "SJF") &&
        strcmp(policy, "RR") && strcmp(policy, "AGING")
        && strcmp(policy, "RR30")) {
        printf("Error: Invalid scheduling policy.\n");
        return 1;
    }
    // Load all program files into the OS Shell memory, enqueue PCBs on FCFS basis
    for (int i = 1; i < args_size - 1 - offset; i++) {
        PCB *pcb = load_script(args[i]);
        // Verify that File exists
        if (pcb == NULL) {
            printf("Error: Load Script Failed\n");
            return 1;
        }
        enqueue(pcb);
    }
    // For FCFS, just follow the queue
    if (strcmp(policy, "FCFS") == 0) {
        errCode = run_non_preemptive();
    }
    // For SJF, sort the Ready Queue by its length then run
    else if (strcmp(policy, "SJF") == 0) {
        sortBySJFWithBackgroundPriority(background);
        errCode = run_non_preemptive();
    }
    // For RR, switch process every two lines
    else if (strcmp(policy, "RR") == 0) {
        errCode = run_RR(2);
    }
    // For RR30, switch process every 30 lines
    else if (strcmp(policy, "RR30") == 0) {
        errCode = run_RR(30);
    }
    // For Aging, after executing one line of the current process, age the ready queue and select the PCB with the shortest Job Length Score next
    else if (strcmp(policy, "AGING") == 0) {
        sortBySJFWithBackgroundPriority(background);
        PCB *running;
        while ((running = dequeue()) != NULL) {
            // Verify PCB should execute and execute
            if (running->pc < running->length) {
                int frameIndex =
                    running->pageTable[fetchCurrentPageNumber(running->pc)];
                if (frameIndex == -1) {
                    handlePageFault(running);
                    break;
                }
                errCode =
                    parseInput(frameStore
                               [frameIndex * 3 +
                                fetchCurrentPageOffset(running->pc)]);
                running->pc++;
            }
            ageReadyQueue();
            // If more lines to execute, insert again in order of shortest JLS
            if (running->pc < running->length)
                insertByJLS(running);
            else {
                free(running->pageTable);
                free(running);
            }
        }
        clear_script();
    }

    return errCode;
}

// Helper function to run processes in ready Queue in a non-preemptive way
int run_non_preemptive() {
    int errCode = 0;
    PCB *running;
    // Run until nothing in the queue
    while ((running = dequeue()) != NULL) {
        int isPCBDone = 1;
        for (; running->pc < running->length; running->pc++) {
            int frameIndex =
                running->pageTable[fetchCurrentPageNumber(running->pc)];
            if (frameIndex == -1) {
                handlePageFault(running);
                enqueue(running);
                isPCBDone = 0;
                break;
            }
            errCode =
                parseInput(frameStore
                           [frameIndex * 3 +
                            fetchCurrentPageOffset(running->pc)]);
        }
        if (isPCBDone) {
            free(running->pageTable);
            free(running);
        }
    }
    return errCode;
}

// Helper Function to Run processes in the ready queue using Round Robin, executing up to linesPerTurn lines per process.
int run_RR(int linesPerTurn) {
    PCB *running;
    int errCode = 0;
    while ((running = dequeue()) != NULL) {
        int line = 0;
        // Switch process after full execution or after executing linesPerTurn
        for (int i = 0; i < linesPerTurn && running->pc < running->length; i++) {
            int frameIndex =
                running->pageTable[fetchCurrentPageNumber(running->pc)];
            if (frameIndex == -1) {
                handlePageFault(running);
                break;
            }
            errCode =
                parseInput(frameStore
                           [frameIndex * 3 +
                            fetchCurrentPageOffset(running->pc)]);
            running->pc++;
            last_used[frameIndex] = time_counter;
            time_counter++;
        }
        // If more lines to execute, enqueue again
        if (running->pc < running->length)
            enqueue(running);
        else {
            free(running->pageTable);
            free(running);
        }
    }

    clear_script();
    return errCode;
}

// Helper Function to sort by Shortest Job First and place backgroundPCB in front if background mode
void sortBySJFWithBackgroundPriority(bool background) {
    if (background) {
        PCB *backgroundPCB = dequeue();
        sortBySJF();
        prependQueue(backgroundPCB);
    } else {
        sortBySJF();
    }
}

// Helper function to calculate corresponding pageNumber
int fetchCurrentPageNumber(int pc) {
    return pc / 3;
}

// Helper function to calculate corresponding page Offset
int fetchCurrentPageOffset(int pc) {
    return pc % 3;
}

// Helper function to allocate a new page to frame
void handlePageFault(PCB * pcb) {
    printf("Page fault!\n");
    allocatePageToFrameStore(pcb, pcb->pc / 3);
}
