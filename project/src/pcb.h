#ifndef PCB_H
#   define PCB_H

typedef struct PCB {
    int pid;                    // Unique pid
    char *program;              // Name of program running (filename)
    int length;                 // Length of the instructions
    int jobLengthScore;         // Job Length Score for SJF metric aging algorithm
    int pc;                     // Program Counter representing how many lines have been executed
    struct PCB *next;           // Next PCB in the queue
    int *pageTable;             // Page table
} PCB;

PCB *makePCB(int length, char *fileName);

#endif
