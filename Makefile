# Project:IFJ26 language compiler
# Author:Sava Rakic(xrakic00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2

TARGET = ifj26
SRCS = $(wildcard src/*.c)
OBJS = $(SRCS:.c=.o)
HDRS = $(wildcard src/*.h)

.PHONY: build clean

build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(TARGET).exe src/*.o
