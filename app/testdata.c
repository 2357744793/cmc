#include "debugging.h"

#include <stdbool.h>

#include "light.h"
#include "deque.h"

#include "testdata.h"

#define DATAPOINT_MAX_NUMBER 180 /* it must be an even number */

typedef struct data_point {
    float force;
    float deformation;
    int time; /* 1 s */
} *DataPoint;

static int current_time;
static Deque data_points;

Range testdata_range;
bool testdata_range_is_dirty;

static void
update_testdata_range(DataPoint dp)
{
    if (testdata_range_is_dirty) {
        testdata_range.lower_force = dp->force;
        testdata_range.upper_force = dp->force;
        testdata_range.upper_deformation = dp->deformation;
        testdata_range_is_dirty = false;
        return;
    }
    if (dp->force < testdata_range.lower_force) {
        testdata_range.lower_force = dp->force;
    }
    if (dp->force > testdata_range.upper_force) {
        testdata_range.upper_force = dp->force;
    }
    if (dp->deformation > testdata_range.upper_deformation) {
        testdata_range.upper_deformation = dp->deformation;
    }
}

static int
interval()
{
    if (length_of_deque(data_points) < 2) {
        return 1;
    }

    DataPoint *dp1_r, *dp2_r;
    RENAME(nth_of_deque(data_points, 0), dp1_r);
    RENAME(nth_of_deque(data_points, 1), dp2_r);

    return (*dp2_r)->time - (*dp1_r)->time;
}

static inline DataPoint
last_data_point()
{
    return *(DataPoint *)nth_of_deque(
        data_points, length_of_deque(data_points) - 1
    );
}

void
init_test_data()
{
    data_points = new_deque();
    clear_test_data();
}

int
passed_time()
{
    return current_time;
}

int
last_time()
{
    DataPoint dp;

    dp = last_data_point();

    return dp->time;
}

float
last_deformation()
{
    DataPoint dp;

    dp = last_data_point();

    return dp->deformation;
}

void
clear_test_data()
{
    current_time = 0;
    while (!is_empty_deque(data_points)) {
        DataPoint dp;
        RENAME(pop_front(data_points), dp);
        FREE(dp);
    }
    testdata_range_is_dirty = true;
}

/* this function must be called every second when testing */
void
new_data_point(float f, float dfm)
{
    DataPoint dp;

    if (!is_empty_deque(data_points)) {
        if (current_time - last_time() < interval()) {
            ++current_time;
            return;
        }
    }

    NEW(dp);
    dp->force = f;
    if (!is_empty_deque(data_points)) {
        float ldfm = last_deformation();
        dp->deformation = dfm > ldfm ? dfm : ldfm;
    } else {
        dp->deformation = dfm;
    }
    dp->time = current_time++;
    push_back(data_points, dp);

    update_testdata_range(dp);

    if (length_of_deque(data_points) == DATAPOINT_MAX_NUMBER) {
        int n = length_of_deque(data_points);
        assert(n % 2 == 0);
        do {
            RENAME(pop_front(data_points), dp);
            push_back(data_points, dp);
            RENAME(pop_front(data_points), dp);
            FREE(dp);
        } while (n -= 2);
    }
}

float
force_at__time(float t)
{
    /* itv: interval, ofs: offset */
    int itv, ofs1;
    float ofs2;

    itv = interval();
    ofs1 = t / itv;
    ofs2 = t / itv - ofs1;

    assert(ofs1 < length_of_deque(data_points) - 1);
    DataPoint *dp1_r, *dp2_r;
    RENAME(nth_of_deque(data_points, ofs1), dp1_r);
    RENAME(nth_of_deque(data_points, ofs1 + 1), dp2_r);

    float f1, f2;
    f1 = (*dp1_r)->force;
    f2 = (*dp2_r)->force;

    return f1 + (f2 - f1) * ofs2;
}

float
force_at__deformation(float dfm)
{
    /* ofs: offset */
    int ofs;

    do { /* search |ofs| by binary searching */
        int l, r;
        l = 0;
        r = length_of_deque(data_points) - 1; /* the number of intervals */

        if (r < 1) { /* if there's only one point */
            DataPoint dp;
            RENAME(*nth_of_deque(data_points, 0), dp);
            return dp->force;
        }

        while (r - l > 1) {
            int mid = (r - l) / 2 + l;
            DataPoint *dp_r;

            RENAME(nth_of_deque(data_points, mid), dp_r);
            if (dfm >= (*dp_r)->deformation) {
                l = mid;
            } else {
                r = mid;
            }
        }
        ofs = l;
    } while (0);

    DataPoint *dp1_r, *dp2_r;
    RENAME(nth_of_deque(data_points, ofs), dp1_r);
    RENAME(nth_of_deque(data_points, ofs + 1), dp2_r);

    float f1, f2;
    f1 = (*dp1_r)->force;
    f2 = (*dp2_r)->force;

    float dfm1, dfm2;
    dfm1 = (*dp1_r)->deformation;
    dfm2 = (*dp2_r)->deformation;

    return f1 + (f2 - f1) * ((dfm - dfm1) / (dfm2 - dfm1));
}
