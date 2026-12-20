CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -g -O1 \
         -fsanitize=address,undefined -fno-sanitize-recover=all \
         -Wshadow -Wconversion -Wjump-misses-init \
         -Wstrict-prototypes -Wmissing-prototypes -Wold-style-definition \
         -Wundef -Wvla -Wformat=2 -Wwrite-strings -Wcast-qual
STRICT_FLAGS = -O2 -Wmaybe-uninitialized -Wnull-dereference -Warray-bounds -fanalyzer
DEBUG_FLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -O0 -g
CPPFLAGS = -I.

TARGET = main
COMMON_SRCS = bst.c
SRCS = main.c $(COMMON_SRCS)
OBJS = $(SRCS:.c=.o)
DEPS = $(OBJS:.o=.d)

TEST_TARGET = tests/test_main
TEST_SRCS = tests/test_main.c $(COMMON_SRCS)
TEST_OBJS = $(TEST_SRCS:.c=.o)
TEST_DEPS = $(TEST_OBJS:.o=.d)

.PHONY: all run test strict debug clean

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

strict: clean
	$(MAKE) all $(TEST_TARGET) CFLAGS="$(CFLAGS) $(STRICT_FLAGS)"

debug: clean
	$(MAKE) all $(TEST_TARGET) CFLAGS="$(DEBUG_FLAGS)"

clean:
	rm -f $(TARGET) $(OBJS) $(DEPS) $(TEST_TARGET) $(TEST_OBJS) $(TEST_DEPS)

-include $(DEPS) $(TEST_DEPS)
