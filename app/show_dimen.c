#include <stdio.h>
#include <math.h>
#include <string.h>
#include "show_dimen.h"

static inline char *
format_string__dimension(int dec)
{
    static char mapping[4][8] = {
        "%.1f %s",
        "%.2f %s",
        "%.3f %s",
        "%.4f %s",
    };
    return mapping[dec - 1];
}

void
print_force(char *str, float f, DimensionParameter *para_r)
{
    sprintf(
        str,
        format_string__dimension(
            decimal_place_number__force_unit(para_r->force_unit)
        ),
        force_to(f, para_r->force_unit),
        display_name_of__force_unit(para_r->force_unit)
    );
}

void
print_size(char *str, float s, DimensionParameter *para_r)
{
    sprintf(
        str,
        format_string__dimension(
            decimal_place_number__size_unit(para_r->size_unit)
        ),
        size_to(s, para_r->size_unit),
        display_name_of__size_unit(para_r->size_unit)
    );
}

void
print_percentage(char *str, float p)
{
    sprintf(str, "%.3f %%", p);
}

void
print_seconds(char *str, float s)
{
    sprintf(str, "%.1f s", s);
}

void
print_period(char *str, int tick)
{
    Period prd;
    prd = period(tick / 1000);
    sprintf(str, "%02d:%02d:%02d", prd.hour, prd.minute, prd.second);
}

void
print_stress(char *str, float s)
{
    if (s >= 1000) {
        sprintf(str, "%.3f GPa", s / 1000);
    } else {
        sprintf(str, "%.3f MPa", s);
    }
}

void
print_N_mm(char *str, float s, DimensionParameter *para_r)
{
    sprintf(
        str,
	"%.3f %s/%s",
	s * force_k_from_to(N, para_r->force_unit) / size_k_from_to(mm, para_r->size_unit),
        display_name_of__force_unit(para_r->force_unit),
	display_name_of__size_unit(para_r->size_unit)
    );
}

void
print_area(char *str, float a, DimensionParameter *para_r)
{
    sprintf(
        str,
        format_string__dimension(
            decimal_place_number__size_unit(para_r->size_unit)
        ),
        a * powf(size_k_from_to(mm, para_r->size_unit), 2),
        display_name_of__size_unit(para_r->size_unit)
    );
    strcat(str, "2");
}

void
print_speed(char *str, float spd, DimensionParameter *para_r)
{
    sprintf(
        str,
        format_string__dimension(
            decimal_place_number__size_unit(para_r->size_unit)
        ),
        size_to(spd, para_r->size_unit),
        display_name_of__size_unit(para_r->size_unit)
    );
    strcat(str, "/min");
}

void
print_force_rate(char *str, float spd, DimensionParameter *para_r)
{
    sprintf(
        str,
        format_string__dimension(
            decimal_place_number__force_unit(para_r->force_unit)
        ),
        force_to(spd, para_r->force_unit),
        display_name_of__force_unit(para_r->force_unit)
    );
    strcat(str, "/s");
}
