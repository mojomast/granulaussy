CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
AR = ar
ARFLAGS = rcs
TARGET = granula
LIB = libgranula.a
LIB_OBJ = granula.o
SRC = main.c granula.c
TEST_SRC = test_granula.c granula.c

.PHONY: all test clean

all: $(LIB) $(TARGET)

$(LIB_OBJ): granula.c granula.h
	$(CC) $(CFLAGS) -c granula.c -o $(LIB_OBJ)

$(LIB): $(LIB_OBJ)
	$(AR) $(ARFLAGS) $(LIB) $(LIB_OBJ)

$(TARGET): main.c $(LIB)
	$(CC) $(CFLAGS) -o $(TARGET) main.c $(LIB)

test: $(TEST_SRC) granula.h
	$(CC) $(CFLAGS) -o test_runner $(TEST_SRC)
	./test_runner

clean:
	rm -f $(TARGET) test_runner $(LIB_OBJ) $(LIB) *.o
