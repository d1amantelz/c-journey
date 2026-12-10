CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined
CPPFLAGS = -I.

TARGET = main
COMMON_SRCS = token.c stack.c lexer.c rpn.c
SRCS = main.c $(COMMON_SRCS)
OBJS = $(SRCS:.c=.o)
DEPS = $(OBJS:.o=.d)

TEST_TARGET = tests/test_main
TEST_SRCS = tests/test_main.c $(COMMON_SRCS)
TEST_OBJS = $(TEST_SRCS:.c=.o)
TEST_DEPS = $(TEST_OBJS:.o=.d)

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(CFLAGS) $(TEST_OBJS) -o $@

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

clean:
	rm -f $(TARGET) $(OBJS) $(DEPS) $(TEST_TARGET) $(TEST_OBJS) $(TEST_DEPS)

-include $(DEPS) $(TEST_DEPS)
