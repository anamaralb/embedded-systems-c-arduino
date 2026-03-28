CC=gcc
CFLAGS=-I -Wall -Wshadow -o -lpthread
DEPS = 

%.o: %.c $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS)

all: practica1 

practica1: practica1.c
	gcc -g -Wall -o practica1 practica1.c

clean:
	rm -f *.o server client