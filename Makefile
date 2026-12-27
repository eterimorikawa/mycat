CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -std=c17 -g

mycat: main.o cat.o options.o
	$(CC) $^ -o mycat

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

main.o: cat.h options.h

cat.o: cat.h options.h

options.o: options.h

.PHONY: clean test

clean:
	rm -f mycat main.o cat.o options.o

test: mycat
	./tests/test.sh
