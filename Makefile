CC = gcc
SAN_FLAGS = -fsanitize=address,undefined

CFLAGS = -std=gnu11 -Wall -Wextra -Wpedantic -g -O0 -Ideps/memkit/include $(SAN_FLAGS)
LDFLAGS = $(SAN_FLAGS)

SRCS = response.c net.c http_parse.c main.c deps/memkit/src/arena.c
OBJS = $(SRCS:.c=.o)
TARGET = main

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)
