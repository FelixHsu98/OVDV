CC = gcc
CFLAGS = -Wall -g
LDFLAGS = -lGLESv2 -lEGL -lm
TARGET = texture
SRCS = main.c

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET)
