CC:=gcc
CFLAGS:=-Wall -Werror -Wno-long-long
CLIBS:=-lm

# libpipewire
CFLAGS+=$(shell pkg-config --cflags libpipewire-0.3)
CLIBS+=$(shell pkg-config --libs libpipewire-0.3)

# libx11
CFLAGS+=$(shell pkg-config --cflags x11)
CLIBS+=$(shell pkg-config --libs x11)

TARGET:=spectrum-visualizer

OBJS:=main.o audio.o render.o proc.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ $(CLIBS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(TARGET) $(OBJS)


