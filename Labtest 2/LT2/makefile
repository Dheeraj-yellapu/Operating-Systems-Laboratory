barrier: barrier.c nml.c
	gcc -Wall -o nml nml.c

brun: barrier
	./nml

prodcons: prodcons.c
	gcc -Wall -o prodcons prodcons.c -pthread

pcrun: prodcons
	./prodcons 2 3 4

clean:
	-rm -f a.out nml prodcons
