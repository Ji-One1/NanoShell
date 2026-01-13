#include "pcb.h"
#ifndef FRAMESIZE
#   define FRAMESIZE 1000
#endif

#ifndef VARMEMSIZE
#   define VARMEMSIZE 100
#endif
#define MAX_LINE_LENGTH 100

extern char *frameStore[FRAMESIZE];
extern int script_count;
extern int last_used[FRAMESIZE / 3];

void mem_init();
char *mem_get_value(char *var);
void mem_set_value(char *var, char *value);
PCB *load_script(char *filename);
PCB *load_stdin();
void allocatePageToFrameStore(PCB * pcb, int pageNumber);
int findAvailableFrameIndex();
void clear_script();
