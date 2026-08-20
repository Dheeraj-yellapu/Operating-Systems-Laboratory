all: diskmanager foosh

diskmanager: global.c diskmanager.c
	gcc -Wall -o diskmanager diskmanager.c

mkdisk: disk
	./diskmanager c

rmdisk: disk
	./diskmanager r

foosh: global.c diskutils.c foosh.c
	gcc -Wall -o foosh foosh.c

clean:
	-rm -f diskmanager foosh a.out
