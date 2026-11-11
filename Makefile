CC:=gcc
CFLAGS:=-Wall -Werror -Wno-long-long \
		$(shell pkg-config --cflags libpipewire-0.3)
CLIBS:=-lm $(shell pkg-config --libs libpipewire-0.3)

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


