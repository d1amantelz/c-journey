CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address
TARGET = main
SRCS = main.c playlist.c

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
