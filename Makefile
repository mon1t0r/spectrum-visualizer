CC:=gcc
CFLAGS:=-Wall -Werror -Wno-long-long -ansi
CLIBS:=-lm

TARGET:=spectrum-visualizer

OBJS:=main.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ $(CLIBS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(TARGET) $(OBJS)


