CC:=gcc
CFLAGS:=-Wall -Werror -Wno-long-long -O2
CLIBS:=-lm

# kissfft
CFLAGS+=-Ikissfft/ -mtune=native -ffast-math -fomit-frame-pointer -unroll-loops

# libpipewire
CFLAGS+=$(shell pkg-config --cflags libpipewire-0.3)
CLIBS+=$(shell pkg-config --libs libpipewire-0.3)

# libx11
CFLAGS+=$(shell pkg-config --cflags x11)
CLIBS+=$(shell pkg-config --libs x11)


OBJS:=main.o audio.o render.o proc.o
# kissfft sources
OBJS+=kissfft/kiss_fft.o


TARGET:=spectrum-visualizer


ifeq ($(SPECTRUM_MIRROR),1)
CFLAGS+=-DSPECTRUM_MIRROR
endif


.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ $(CLIBS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(TARGET) $(OBJS)

