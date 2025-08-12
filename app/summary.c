#include "test.h"
#include "fs_report.h"
#include "summary.h"

static uint8_t cached_index;
static Summary cached[4];

Summary *
get_summary(uint8_t index, int n)
{
    if (index == cached_index) {
        return &cached[n];
    }

    uint8_t idx;
    int n_cd; /* number of data cached */

    idx = index;
    n_cd = 0;
    while (idx != 0) {
        static TestReport rep;
        int n_c = 0; /* number of data to cache */
        float *ds; /* datas */

        get_report(idx, &rep);
        switch (rep.type) {
        case TensileTest:
            n_c = sizeof(TensileTestResult) / sizeof(float);
            ds = (float *)&rep.result.tensile;
            break;
        case CompressTest:
            n_c = sizeof(CompressTestResult) / sizeof(float);
            ds = (float *)&rep.result.compress;
            break;
        case BendTest:
            n_c = sizeof(BendTestResult) / sizeof(float);
            ds = (float *)&rep.result.bend;
            break;
        case PeelTest:
            n_c = sizeof(PeelTestResult) / sizeof(float);
            ds = (float *)&rep.result.peel;
            break;
        case CreepTest:
            n_c = sizeof(CreepTestResult) / sizeof(float);
            ds = (float *)&rep.result.creep;
            break;
        default:
        }

        if (n_cd == 0) {
            for (int i = 0; i < n_c; ++i) {
                cached[i].maxv = ds[i];
                cached[i].minv = ds[i];
                cached[i].avgv = ds[i];
            }
        } else {
            for (int i = 0; i < n_c; ++i) {
                if (ds[i] > cached[i].maxv) {
                    cached[i].maxv = ds[i];
                }
                if (ds[i] < cached[i].minv) {
                    cached[i].minv = ds[i];
                }
                cached[i].avgv = cached[i].avgv * ((float)n_cd / (n_cd + 1))
                                 + ds[i] / (n_cd + 1);
            }
        }
        ++n_cd;
        idx = previous_report(idx);
    }

    cached_index = index;
    return &cached[n];
}
