#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "shellmemory.h"
#include "scheduler.h"

struct memory_struct {
    char *var;
    char *value;
};

struct memory_struct shellmemory[VARMEMSIZE];

// Data structure for storing program lines
char *frameStore[FRAMESIZE];
char *frameToCorrespondingProgram[FRAMESIZE / 3];
int last_used[FRAMESIZE / 3];
// Number of lines in the script memory
int script_count = 0;

// Helper functions
int match(char *model, char *var) {
    int i, len = strlen(var), matchCount = 0;
    for (i = 0; i < len; i++) {
        if (model[i] == var[i])
            matchCount++;
    }
    if (matchCount == len) {
        return 1;
    } else
        return 0;
}

// Shell memory functions

void mem_init() {
    int i;
    for (i = 0; i < VARMEMSIZE; i++) {
        shellmemory[i].var = "none";
        shellmemory[i].value = "none";
    }

    for (i = 0; i < FRAMESIZE / 3; i++) {
        frameToCorrespondingProgram[i] = NULL;
    }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) {
    int i;

    for (i = 0; i < VARMEMSIZE; i++) {
        if (strcmp(shellmemory[i].var, var_in) == 0) {
            shellmemory[i].value = strdup(value_in);
            return;
        }
    }

    //Value does not exist, need to find a free spot.
    for (i = 0; i < VARMEMSIZE; i++) {
        if (strcmp(shellmemory[i].var, "none") == 0) {
            shellmemory[i].var = strdup(var_in);
            shellmemory[i].value = strdup(value_in);
            return;
        }
    }

    return;
}

//get value based on input key
char *mem_get_value(char *var_in) {
    int i;

    for (i = 0; i < VARMEMSIZE; i++) {
        if (strcmp(shellmemory[i].var, var_in) == 0) {
            return strdup(shellmemory[i].value);
        }
    }
    return "Variable does not exist";
}

// Function that takes as an input a filename, loads its lines in the memory, and returns PCB
PCB *load_script(char *filename) {
    int length = findLengthOfDuplicateProgram(filename);

    if (length != -1) {
        PCB *newPCB = makePCB(length, filename);
        allocatePageToFrameStore(newPCB, 0);    // optimization we dont need to allocate if already allocated we may have memory leaks
        allocatePageToFrameStore(newPCB, 1);
        return newPCB;
    }

    FILE *fp = fopen(filename, "rt");
    if (fp == NULL) {
        return NULL;
    }
    // Load each line of the script into memory
    length = 0;                 // first line index in shell memory
    char line[MAX_LINE_LENGTH];
    while (fgets(line, sizeof(line), fp)) {
        length++;
    }
    fclose(fp);

    // Create PCB
    PCB *newPCB = makePCB(length, filename);
    allocatePageToFrameStore(newPCB, 0);
    allocatePageToFrameStore(newPCB, 1);

    return newPCB;
}

// Depracated for now!!
// Function thats loads its stdin lines in the memory, and returns PCB
PCB *load_stdin() {
    // Load each line of the stdin into memory
    int start = script_count;   // first line index in shell memory
    char line[MAX_LINE_LENGTH];
    while (fgets(line, sizeof(line), stdin)) {
        line[strcspn(line, "\r\n")] = '\0';     // remove newline
        frameStore[script_count] = strdup(line);
        script_count++;
    }
    int length = script_count - start;  // last line index

    // Create PCB
    PCB *newPCB = makePCB(length, "stdin");
    return newPCB;
}

// Helper function to allocate new page to frame store
void allocatePageToFrameStore(PCB * pcb, int pageNumber) {
    if (pageNumber * 3 >= pcb->length) {
        return;
    }

    FILE *fp = fopen(pcb->program, "rt");
    if (fp == NULL) {
        return;
    }
    char line[MAX_LINE_LENGTH];
    int targetLine = pageNumber * 3;

    // Move fp to target line
    for (int i = 0; i < targetLine; i++) {
        if (fgets(line, sizeof(line), fp) == NULL)
            break;
    }

    int count = 0;
    int frameIndex = findAvailableFrameIndex();
    int frameLine = frameIndex * 3;

    // Store target line info into frame store
    while (fgets(line, sizeof(line), fp) && count < 3) {
        line[strcspn(line, "\r\n")] = '\0';
        frameStore[frameLine + count] = strdup(line);
        count++;
    }
    pcb->pageTable[pageNumber] = frameIndex;
    frameToCorrespondingProgram[frameIndex] = pcb->program;
    updatePageTableEntriesofAllProcesses(pcb->program, pageNumber, frameIndex);
}

int get_lru_index() {
    int lru_index = 0;
    int min_value = last_used[0];
    if (min_value == 0) {
        min_value = 10000;
    }

    for (int i = 1; i < FRAMESIZE / 3; i++) {
        if (last_used[i] < min_value && last_used[i] != 0) {
            min_value = last_used[i];
            lru_index = i;
        }
    }

    last_used[lru_index] = 0;
    return lru_index;
}

// Find available page in memory or evict to create new available page
int findAvailableFrameIndex() {
    for (int i = 0; i < FRAMESIZE / 3; i++) {
        if (frameToCorrespondingProgram[i] == NULL) {
            return i;
        }
    }
    // MINHUI U CHANGE THIS LATER LOL
    int frameToReplace = get_lru_index();
    printf("Victim page contents:\n");

    printf("%s\n", frameStore[frameToReplace * 3]);
    printf("%s\n", frameStore[frameToReplace * 3 + 1]);
    printf("%s\n", frameStore[frameToReplace * 3 + 2]);
    printf("End of victim page contents.\n");
    invalidatePageTableEntryOfAllProcesses(frameToCorrespondingProgram
                                           [frameToReplace], frameToReplace);
    return frameToReplace;
}

void clear_script() {
    for (int i = 0; i < FRAMESIZE; i++)
        free(frameStore[i]);
}
