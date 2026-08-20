all: ludo board players

ludo: ludo.cpp
	g++ -o ludo ludo.cpp

board: board.cpp
	g++ -o board board.cpp

players: players.cpp
	g++ -o players players.cpp

clean:
	rm -f ludo board players

run: all
	./ludo 4