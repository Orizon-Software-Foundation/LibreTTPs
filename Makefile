all: 
	gcc -o server server.c

clean: 
	rm -f server

run: all
	./server