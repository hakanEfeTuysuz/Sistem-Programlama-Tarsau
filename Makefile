CC = gcc
CFLAGS = -Wall -Wextra -O2

all: tarsau

tarsau: tarsau.c
		$(CC) $(CFLAGS) -o tarsau tarsau.c

clean:
		rm -f tarsau *.sau