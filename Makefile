CC = gcc
CFLAGS = -Wall -g -Iinclude
LDFLAGS = -lGLESv2 -lEGL -lm
SRCS = $(wildcard *.c)
OBJS = $(SRCS:.c=.o)
TARGET = texture

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
