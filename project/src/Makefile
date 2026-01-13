CC=gcc
CFLAGS=
FMT=indent

framesize ?= 1000
varmemsize ?= 100
DEFS = -D FRAMESIZE=$(framesize) -D VARMEMSIZE=$(varmemsize)

mysh: shell.c interpreter.c shellmemory.c
	$(CC) $(CFLAGS) $(DEFS) -c shell.c interpreter.c shellmemory.c scheduler.c pcb.c
	$(CC) $(CFLAGS) $(DEFS) -o mysh shell.o interpreter.o shellmemory.o scheduler.o pcb.o

style: shell.c shell.h interpreter.c interpreter.h shellmemory.c shellmemory.h pcb.c pcb.h scheduler.c scheduler.h
	$(FMT) $?

clean: 
	$(RM) mysh; $(RM) *.o; $(RM) *~

