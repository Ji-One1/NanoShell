#include "pcb.h"

void enqueue(PCB * newPCB);
void prependQueue(PCB * newPCB);
PCB *dequeue();
void sortBySJF();
void insertByJLS(PCB * newPCB);
void ageReadyQueue();
void printReadyQueue();
int findStartOfDuplicateProgram(char *fileName);
int findLengthOfDuplicateProgram(char *fileName);
void updatePageTableEntriesofAllProcesses(char *program, int pageNumber,
                                          int frameIndex);
void invalidatePageTableEntryOfAllProcesses(char *program, int frameIndex);
