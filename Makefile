all:
	gcc -Wall -Wextra -g main.c manager.c atd.c -o main

clean:
	rm -f main
