CC = gcc
CFLAGS = -Wall -g -Iinclude
LDFLAGS = -lGLESv2 -lEGL -lm -lpthread
SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)
TARGET = OVDV

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)
	rm -f $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
