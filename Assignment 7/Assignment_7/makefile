compile:
	g++ -Wall -pthread -o manufacture foobar.cpp

genschedule:
	gcc -Wall -o genschedule genschedule.c
	./genschedule 16 20 3 5 demofoo.txt demobar.txt

rundemo: compile genschedule
	./manufacture 2 1 demofoo.txt demobar.txt

clean:
	rm -f manufacture genschedule demofoo.txt demobar.txt