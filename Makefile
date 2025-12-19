CC = gcc
ARGS = -Wall -Wextra -ggdb
LIBS = -lsqlite3

main: main.c
	$(CC) $(ARGS) main.c -o main $(LIBS)
