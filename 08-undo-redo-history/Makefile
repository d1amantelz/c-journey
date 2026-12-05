CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -fsanitize=address,undefined
TARGET = main
SRCS = main.c history.c utils.c

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
