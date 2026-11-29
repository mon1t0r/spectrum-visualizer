## Overview
A program for visualizing audio signal by rendering a Fourier transform graph
for each channel. Signal is sampled using `libpipewire` on the default sink,
transformed using `libkissfft` and rendered in a X11 window using `libx11`.
Main loop is organized using an I/O multiplexing technique.

## Build and run
### Requirements
```
gcc
GNU/make
libpipewire
libx11
```

### Setup
```
git clone https://github.com/mon1t0r/spectrum-visualizer.git
cd spectrum-visualizer/
```

### Build
Build using default spectrum visualization:
```
make
```

Build using mirrored spectrum visualization:
```
make SPECTRUM_MIRROR=1
```

### Run
```
./spectrum-visualizer
```

## Screenshots
Below are screenshots of the default and mirrored spectrum while playing an
audio file:

![Spectrum - Default](./info/demo_1.png)
![Spectrum - Mirrored](./info/demo_2.png)

