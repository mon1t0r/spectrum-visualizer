#ifndef SPECTRUM_VISUALIZER_DATA_H
#define SPECTRUM_VISUALIZER_DATA_H

struct audio_data {
    float *smp;
    unsigned int smp_cnt;
    unsigned int ch_cnt;
    unsigned int rate;
};

#endif

