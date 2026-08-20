all: manager demon nomad

manager: manager.cpp cond.c
	g++ -Wall -o manager manager.cpp

demon: demon.cpp cond.c
	g++ -Wall -o demon demon.cpp

nomad: nomad.cpp cond.c
	g++ -Wall -o nomad nomad.cpp

demorun: all
	./demon 4 &
	./nomad 5

clean:
	rm -f manager demon nomad