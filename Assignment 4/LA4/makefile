compile: ludo.c players.c board.c
	gcc -Wall -o ludo ludo.c
	gcc -Wall -o players players.c
	gcc -Wall -o board board.c

run: compile
	./ludo 4

clean:
	-rm -f ludo players board
