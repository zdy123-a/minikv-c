CC = gcc
CFLAGS = -Wall -Wextra -O2 -Isrc

all: minikv.exe

minikv.exe: src/main.c src/kv.c src/kv.h
	$(CC) $(CFLAGS) src/main.c src/kv.c -o minikv.exe

clean:
	del /Q minikv.exe 2>NUL