compile: manager timer launcher process

manager: common.c manager.c
	gcc -Wall -o manager manager.c

timer: common.c timer.c
	gcc -Wall -o timer timer.c

launcher: common.c launcher.c
	gcc -Wall -o launcher launcher.c

process: common.c process.c
	gcc -Wall -o process process.c

genbursts: common.c genbursts.c
	gcc -Wall -o genbursts genbursts.c

run: compile
	./manager &
	sleep 0.5s
	./timer &
	sleep 0.5s
	./launcher

genproc: genproc.c
	gcc -Wall -o  genproc genproc.c

clean:
	-rm -f manager timer launcher process genbursts
