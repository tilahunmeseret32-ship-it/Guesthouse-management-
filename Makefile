CC = gcc
CFLAGS = -Wall -O2

guesthouse: guesthouse_management.c
	$(CC) $(CFLAGS) -o guesthouse guesthouse_management.c

clean:
	rm -f guesthouse
