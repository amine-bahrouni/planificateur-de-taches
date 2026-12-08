CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = planificateur.exe
TEST_TARGET = tests.exe

OBJS = main.o activity.o date_utils.o storage.o ui.o undo.o reminder.o
TEST_OBJS = tests.o activity.o date_utils.o storage.o undo.o reminder.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $(TEST_TARGET) $(TEST_OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	del /Q $(OBJS) $(TEST_OBJS) $(TARGET) $(TEST_TARGET) *.o 2>NUL || rm -f $(OBJS) $(TEST_OBJS) $(TARGET) $(TEST_TARGET) *.o

.PHONY: all test clean

