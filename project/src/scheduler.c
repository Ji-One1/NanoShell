#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "pcb.h"

// PCB ready queue
PCB *readyQueueHead = NULL;

// Enqueue new PCB at the end of the queue
void enqueue(PCB * newPCB) {
    if (!readyQueueHead) {
        readyQueueHead = newPCB;
        newPCB->next = NULL;
    } else {
        PCB *current = readyQueueHead;
        while (current->next)
            current = current->next;
        current->next = newPCB;
        newPCB->next = NULL;
    }
}

// Prepend new PCB to the front of the queue
void prependQueue(PCB * newPCB) {
    if (!readyQueueHead) {
        readyQueueHead = newPCB;
        newPCB->next = NULL;
    } else {
        newPCB->next = readyQueueHead;
        readyQueueHead = newPCB;
    }
}

// Dequeue from the front of the queue
PCB *dequeue() {
    if (!readyQueueHead)
        return NULL;
    PCB *front = readyQueueHead;
    readyQueueHead = readyQueueHead->next;
    front->next = NULL;
    return front;
}

// Function to sort Ready Queue so that shortest jobs (by length) are in front of the queue 
void sortBySJF() {
    if (!readyQueueHead || !readyQueueHead->next)
        return;                 // 0 or 1 element, already sorted

    PCB *sorted = NULL;         // New head of sorted list
    PCB *current = readyQueueHead;

    while (current) {
        PCB *next = current->next;      // Save next node
        // Insert current into sorted list
        if (!sorted || current->length < sorted->length) {
            // Insert at head
            current->next = sorted;
            sorted = current;
        } else {
            // Insert somewhere after head
            PCB *ptr = sorted;
            while (ptr->next && ptr->next->length <= current->length) {
                ptr = ptr->next;
            }
            current->next = ptr->next;
            ptr->next = current;
        }
        current = next;         // Move to next node
    }

    readyQueueHead = sorted;    // Update head
}

// Insert PCB in order to Ready Queue based on job length score
void insertByJLS(PCB * newPCB) {
    newPCB->next = NULL;
    if (!readyQueueHead) {
        readyQueueHead = newPCB;
        return;
    }
    // If newPCB JLS is shorter or equal than current head
    if (newPCB->jobLengthScore <= readyQueueHead->jobLengthScore) {
        newPCB->next = readyQueueHead;
        readyQueueHead = newPCB;
        return;
    }
    // Else
    PCB *current = readyQueueHead;
    while (current->next &&
           current->next->jobLengthScore < newPCB->jobLengthScore)
        current = current->next;

    newPCB->next = current->next;
    current->next = newPCB;
}

// Ages all PCBs in Ready Queue by decreasing their Job Length Score by 1
void ageReadyQueue() {
    PCB *ptr = readyQueueHead;
    while (ptr) {
        if (ptr->jobLengthScore > 0) {
            ptr->jobLengthScore--;
        }
        ptr = ptr->next;
    }
}

// Helper function for debugging
void printReadyQueue() {
    PCB *ptr = readyQueueHead;
    printf("Ready Queue: ");
    while (ptr) {
        printf("(%d, %d)", ptr->length, ptr->jobLengthScore);
        if (ptr->next)
            printf(" ");
        ptr = ptr->next;
    }
    printf("\n");
}

// Helper function to update all page table entries of all processes with same program
void updatePageTableEntriesofAllProcesses(char *program, int pageNumber,
                                          int frameIndex) {
    PCB *ptr = readyQueueHead;
    while (ptr) {
        if (strcmp(ptr->program, program) == 0) {
            ptr->pageTable[pageNumber] = frameIndex;
        }
        ptr = ptr->next;
    }
}

// Helper function to invalidate page table entries of frameIndex of all processes with same program
void invalidatePageTableEntryOfAllProcesses(char *program, int frameIndex) {
    PCB *ptr = readyQueueHead;
    while (ptr) {
        if (strcmp(ptr->program, program) == 0) {
            for (int i = 0; i < (ptr->length + 2) / 3; i++) {
                if (ptr->pageTable[i] == frameIndex) {
                    ptr->pageTable[i] = -1;
                    break; // only invalidate this frame once
                }
            }
        }
        ptr = ptr->next; // advance pointer
    }
}

// Find duplicate program length in shell memory or return -1 if duplicate not found
int findLengthOfDuplicateProgram(char *fileName) {
    PCB *ptr = readyQueueHead;
    while (ptr) {
        if (strcmp(ptr->program, fileName) == 0) {
            return ptr->length;
        }
        ptr = ptr->next;
    }
    return -1;
}
