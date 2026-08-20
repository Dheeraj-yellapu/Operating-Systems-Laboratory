compile: common.c cond.c manager.c demon.c nomad.c
	gcc -Wall -o manager manager.c
	gcc -Wall -o demon demon.c
	gcc -Wall -o nomad nomad.c

runmgr:
	./manager

run:
	./demon &
	./nomad

demorun:
	./demon 4 &
	./nomad 5

clean:
	-rm -f manager demon nomad
