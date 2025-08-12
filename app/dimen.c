#include "dimen.h"

static float force_k[NUMBER_FORCE_UNIT] = {
    [N] = 1,
    [kN] = 1000,
    [g] = 0.00980665,
    [Kg] = 9.80665,
    [lb] = 4.44822,
};

static float size_k[NUMBER_SIZE_UNIT] = {
    [mm] = 1,
    [in] = 25.4,
};

float
force_k_from_to(ForceUnit u1, ForceUnit u2)
{
    return force_k[u1] / force_k[u2];
}

float
size_k_from_to(SizeUnit u1, SizeUnit u2)
{
    return size_k[u1] / size_k[u2];
}

float
force_from(float f, ForceUnit u)
{

    return f * force_k[u];
}

float
size_from(float s, SizeUnit u)
{

    return s * size_k[u];
}

float
force_to(float f, ForceUnit u)
{
    return f / force_k[u];
}

float
size_to(float s, SizeUnit u)
{
    return s / size_k[u];
}

Period
period(int time)
{
    int sec, min, hour;
    Period prd;

    sec = time;

    min = sec / 60;
    sec = sec % 60;

    hour = min / 60;
    min = min % 60;

    prd.second = sec;
    prd.minute = min;
    prd.hour = hour;

    return prd;
}

int
decimal_place_number__force_unit(ForceUnit u)
{
    static int mapping[NUMBER_FORCE_UNIT] = {
        [N] = 3,
        [kN] = 3,
        [g] = 3,
        [Kg] = 3,
        [lb] = 3,
    };
    return mapping[u];
}

int
decimal_place_number__size_unit(SizeUnit u)
{
    static int mapping[NUMBER_SIZE_UNIT] = {
        [mm] = 3,
        [in] = 4,
    };
    return mapping[u];
}

const char *
display_name_of__force_unit(ForceUnit u)
{
    static const char force_unit_names[NUMBER_FORCE_UNIT][3] = {
        [N] = "N",
        [kN] = "kN",
        [g] = "g",
        [Kg] = "kg",
        [lb] = "lb",
    };

    return force_unit_names[u];
}

const char *
display_name_of__size_unit(SizeUnit u)
{
    static const char size_unit_names[NUMBER_SIZE_UNIT][3] = {
        [mm] = "mm",
        [in] = "in",
    };

    return size_unit_names[u];
}
