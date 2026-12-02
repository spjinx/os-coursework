CC     = gcc
CFLAGS = -Wall -Wextra -std=c99
TARGET = pagerep

all: $(TARGET)

$(TARGET): pagerep.c
	$(CC) $(CFLAGS) -o $(TARGET) pagerep.c

clean:
	rm -f $(TARGET)

.PHONY: all clean
