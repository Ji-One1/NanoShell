#include <stdio.h>
#include <stdlib.h>
#include "pcb.h"

// counter to assign unique pid
static int pid_counter = 1;

// Initialize PCB with length and filename
PCB *makePCB(int length, char *fileName) {
    PCB *pcb = (PCB *) malloc(sizeof(PCB));
    if (!pcb) {
        printf("Error: Unable to allocate memory for PCB.\n");
        return NULL;
    }

    pcb->pid = pid_counter++;
    pcb->program = fileName;
    pcb->length = length;
    pcb->jobLengthScore = length;
    pcb->pc = 0;
    pcb->next = NULL;

    int numPages = (length + 2) / 3;
    pcb->pageTable = malloc(sizeof(int) * (numPages));
    if (!pcb->pageTable) {
        free(pcb);
        return NULL;
    }
    // Initialize all entries to -1
    for (int i = 0; i < numPages; i++) {
        pcb->pageTable[i] = -1;
    }

    return pcb;
}
