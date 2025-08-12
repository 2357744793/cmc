#ifndef SUMMARY_H
#define SUMMARY_H

typedef struct summary {
    float maxv;
    float minv;
    float avgv;
} Summary;

Summary *get_summary(uint8_t index, int n);

#endif
