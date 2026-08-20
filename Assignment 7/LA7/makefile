compile: global.c manager.c worker.c
	gcc -Wall -o manufacture manufacture.c -pthread

run: compile
	./manufacture

rundemo: compile
	./manufacture 2 1 demofoo.txt demobar.txt

genschedule: genschedule.c
	gcc -Wall -o genschedule genschedule.c

clean:
	-rm -f genschedule manufacture
