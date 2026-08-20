compile: rundfa.c
	gcc -Wall -o rundfa rundfa.c

vcompile: rundfa.c
	gcc -Wall -o rundfa -D_VERBOSE rundfa.c

gendfa: gendfa.c
	gcc -Wall -o gendfa gendfa.c

clean:
	-rm -f gendfa rundfa
