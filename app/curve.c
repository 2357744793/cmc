#include "debugging.h"

#include <stdbool.h>

#include <os.h>

#include "screen.h"
#include "testdata.h"
#include "widget.h"
#include "curve.h"

/* Configuration */

#define DESCRIPTION_POINTER ((uint16_t)0x4000)
#define CURVE_XS ((uint16_t)60)
#define CURVE_YS ((uint16_t)276)
#define CURVE_WIDTH ((uint16_t)360)
#define CURVE_HEIGHT ((uint16_t)190)
#define CURVE_COLOR ((uint16_t)0x0000)
#define CURVE_DIS_HOR ((uint8_t)(2))

#define X_POINT_NUMBER (180)
#define Y_POINT_NUMBER (380)

#define CURVE_XE ((uint16_t)(CURVE_XS + CURVE_WIDTH))
#define CURVE_YE ((uint16_t)(CURVE_YS + CURVE_HEIGHT))
#define CURVE_Y_CENTRAL ((uint16_t)((CURVE_YS + CURVE_YE) / 2))
#define CURVE_VD_CENTRAL ((uint16_t)(Y_POINT_NUMBER / 2))
#define CURVE_MUL_Y ((uint16_t)(CURVE_HEIGHT * 256 / Y_POINT_NUMBER))

/* Registers */

#define XS_REG ((uint16_t)(DESCRIPTION_POINTER + 0x01))
#define YS_REG ((uint16_t)(DESCRIPTION_POINTER + 0x02))
#define XE_REG ((uint16_t)(DESCRIPTION_POINTER + 0x03))
#define YE_REG ((uint16_t)(DESCRIPTION_POINTER + 0x04))
#define Y_CENTRAL_REG ((uint16_t)(DESCRIPTION_POINTER + 0x05))
#define VD_CENTRAL_REG ((uint16_t)(DESCRIPTION_POINTER + 0x06))
#define COLOR_REG ((uint16_t)(DESCRIPTION_POINTER + 0x07))
#define MUL_Y_REG ((uint16_t)(DESCRIPTION_POINTER + 0x08))
#define CHANNEL_DIS_HOR_REG ((uint16_t)(DESCRIPTION_POINTER + 0x09))

/* two channels are used */
typedef enum { CHANNEL_TIME, CHANNEL_DEFORMATION } CurveChannel;

static inline uint16_t
point_number_reg(CurveChannel ch)
{
    return 0x0300 + (ch << 1) + 1;
}

static inline void
switch_to_channel(CurveType ct)
{
    switch (ct) {
    case FORCE_TIME:
        SEND_VALUE(
            CHANNEL_DIS_HOR_REG,
            (uint16_t)((CHANNEL_TIME << 8) + CURVE_DIS_HOR)
        );
        break;
    case FORCE_DEFORMATION:
        SEND_VALUE(
            CHANNEL_DIS_HOR_REG,
            (uint16_t)((CHANNEL_DEFORMATION << 8) + CURVE_DIS_HOR)
        );
        break;
    }
}

/* labels */

#define NUMBER_LABEL_X ((float)8.5)
#define NUMBER_LABEL_Y ((float)6)
#define POINTS_PER_LABEL_X ((float)X_POINT_NUMBER / NUMBER_LABEL_X)
#define POINTS_PER_LABEL_Y ((float)Y_POINT_NUMBER / NUMBER_LABEL_Y)

static inline float
interval_when_max__x(float maxv)
{
    return maxv / NUMBER_LABEL_X;
}

static inline float
interval_when_max__y(float maxv)
{
    return maxv / NUMBER_LABEL_Y;
}

static float
proper_interval(float itv)
{
    float _itv;
    float lv = 1.0;
    if (itv == 0) {
        return 0.001;
    }
    while (itv > 10) {
        itv /= 10;
        lv *= 10;
    }
    while (itv <= 1) {
        itv *= 10;
        lv /= 10;
    }
    if (itv < 2) {
        _itv = 2 * lv;
    } else if (itv < 5) {
        _itv = 5 * lv;
    } else {
        _itv = 10 * lv;
    }

    if (_itv < 0.001) {
        _itv = 0.001;
    }
    return _itv;
}

static inline float
proper_interval_when_max__x(float maxv)
{
    return proper_interval(interval_when_max__x(maxv));
}

static inline float
proper_interval_when_max__y(float maxv)
{
    return proper_interval(interval_when_max__y(maxv));
}

/* curve */

struct {
    CurveType current_type;
    float lower_range_y;
    float upper_range_y;
    float upper_range_x_time;
    float upper_range_x_deformation;

    /* computed values */
    float interval_y;
    int offset_y;
    float interval_x_time;
    float interval_x_deformation;
    bool interval_y_is_dirty;
    bool offset_y_is_dirty;
    bool interval_x_time_is_dirty;
    bool interval_x_deformation_is_dirty;

    /* sent points */
    float current_x_time;
    float current_x_deformation;
} curve_state;

static inline void
dirtyfy_state()
{
    curve_state.interval_y_is_dirty = true;
    curve_state.offset_y_is_dirty = true;
    curve_state.interval_x_time_is_dirty = true;
    curve_state.interval_x_deformation_is_dirty = true;
}

static inline float
curve_upper_y_when(int offset, float itv)
{
    return itv / POINTS_PER_LABEL_Y * Y_POINT_NUMBER + offset * itv;
}

static inline float
curve_lower_y_when(int offset, float itv)
{
    return offset * itv;
}

static inline int
curve_offset_y_when(float itv)
{
    float r;
    r = curve_state.lower_range_y
        - (int)(curve_state.lower_range_y / itv) * itv;
    return (int)(curve_state.lower_range_y / itv) - (r < 0) * (-r / itv > 0.01)
           + (r > 0) * (1 - r / itv < 0.01);
}

static inline float
curve_upper_x_when(float itv)
{
    return itv / POINTS_PER_LABEL_X * X_POINT_NUMBER;
}

static inline float
curve_interval_y()
{
    if (!curve_state.interval_y_is_dirty) {
        return curve_state.interval_y;
    }
    float range, itv;

    range = curve_state.upper_range_y - curve_state.lower_range_y;
    itv = proper_interval_when_max__y(range);

    int offset;

    offset = curve_offset_y_when(itv);

    if (curve_upper_y_when(offset, itv) < curve_state.upper_range_y) {
        curve_state.interval_y = proper_interval_when_max__y(range + 2 * itv);
    } else {
        curve_state.interval_y = itv;
    }
    curve_state.interval_y_is_dirty = false;
    return curve_state.interval_y;
}

static inline int
curve_offset_y()
{
    if (!curve_state.offset_y_is_dirty) {
        return curve_state.offset_y;
    }
    curve_state.offset_y = curve_offset_y_when(curve_interval_y());
    curve_state.offset_y_is_dirty = false;
    return curve_state.offset_y;
}

static inline float
curve_interval_x_time()
{
    if (!curve_state.interval_x_time_is_dirty) {
        return curve_state.interval_x_time;
    }
    curve_state.interval_x_time =
        proper_interval_when_max__x(curve_state.upper_range_x_time);
    curve_state.interval_x_time_is_dirty = false;
    return curve_state.interval_x_time;
}

static inline float
curve_interval_x_deformation()
{
    if (!curve_state.interval_x_deformation_is_dirty) {
        return curve_state.interval_x_deformation;
    }
    curve_state.interval_x_deformation =
        proper_interval_when_max__x(curve_state.upper_range_x_deformation);
    curve_state.interval_x_deformation_is_dirty = false;
    return curve_state.interval_x_deformation;
}

static inline float
curve_lower_y()
{
    return curve_lower_y_when(curve_offset_y(), curve_interval_y());
}

static inline float
curve_upper_y()
{
    return curve_upper_y_when(curve_offset_y(), curve_interval_y());
}

static inline float
curve_upper_x_time()
{
    return curve_upper_x_when(curve_interval_x_time());
}

static inline float
curve_upper_x_deformation()
{
    return curve_upper_x_when(curve_interval_x_deformation());
}

static inline float
step_time()
{
    return curve_interval_x_time() / POINTS_PER_LABEL_X;
}

static inline float
step_deformation()
{
    return curve_interval_x_deformation() / POINTS_PER_LABEL_X;
}

static inline int16_t
to_data(float v)
{
    float ly = curve_lower_y();
    return (v - ly) / (curve_upper_y() - ly) * Y_POINT_NUMBER;
}

static void
update_curve_label()
{
    update_label(LABEL_TEST_X_AXIS_UNIT);
    update_table(TABLE_TEST_X_COORDINATE);
    update_table(TABLE_TEST_Y_COORDINATE);
}

static void
clear_curve()
{
    SEND_VALUE(point_number_reg(CHANNEL_TIME), (uint16_t)0);
    SEND_VALUE(point_number_reg(CHANNEL_DEFORMATION), (uint16_t)0);
    curve_state.lower_range_y = 0;
    curve_state.upper_range_y = 0;
    curve_state.upper_range_x_time = 0;
    curve_state.upper_range_x_deformation = 0;
    dirtyfy_state();
    curve_state.current_x_time = 0;
    curve_state.current_x_deformation = 0;
}

void
init_curve()
{
    do { /* initialize displaying parameters */
        SEND_VALUE(XS_REG, CURVE_XS);
        SEND_VALUE(YS_REG, CURVE_YS);
        SEND_VALUE(XE_REG, CURVE_XE);
        SEND_VALUE(YE_REG, CURVE_YE);
        SEND_VALUE(Y_CENTRAL_REG, CURVE_Y_CENTRAL);
        SEND_VALUE(VD_CENTRAL_REG, CURVE_VD_CENTRAL);
        SEND_VALUE(COLOR_REG, CURVE_COLOR);
        SEND_VALUE(MUL_Y_REG, CURVE_MUL_Y);
        SEND_VALUE(
            CHANNEL_DIS_HOR_REG,
            (uint16_t)((CHANNEL_TIME << 8) + CURVE_DIS_HOR)
        );
    } while (0);

    curve_state.current_type = FORCE_TIME;
    clear_curve();
    update_curve_label();
}

float
curve_interval__x()
{
    float itv = 1;
    switch (curve_state.current_type) {
    case FORCE_TIME:
        itv = curve_interval_x_time();
        break;
    case FORCE_DEFORMATION:
        itv = curve_interval_x_deformation();
        break;
    }
    return itv;
}

float
curve_offset__y()
{
    return curve_offset_y();
}

float
curve_interval__y()
{
    return curve_interval_y();
}

static void
send_datas(CurveChannel ch, uint16_t *datas, int len)
{
    OS_ERR err;
    OSTimeDly(30, OS_OPT_TIME_DLY, &err);
    init_buffer(CMD_WRITE_REG, 0x0310);
    PUSH_VALUE((uint16_t)0x5AA5);
    PUSH_VALUE((uint16_t)0x0100);
    PUSH_VALUE((uint16_t)((ch << 8) + len));

    for (int i = 0; i < len; ++i) {
        PUSH_REGISTER(datas[i]);
    }
    send_buffer();
}

void
show_curve(CurveType ct)
{
    if (passed_time() == 1) {
        clear_curve();
        update_curve_label();
    }
    if (curve_state.current_type != ct) {
        switch_to_channel(ct);
        curve_state.current_type = ct;
        update_curve_label();
    }

    if (passed_time() == 0) {
        return;
    }

    do { /* adjust displaying area */
        float l_y, u_y, u_x_t, u_x_dfm;

        dirtyfy_state();
        l_y = curve_lower_y();
        u_y = curve_upper_y();
        u_x_t = curve_upper_x_time();
        u_x_dfm = curve_upper_x_deformation();

        curve_state.lower_range_y = testdata_range.lower_force;
        curve_state.upper_range_y = testdata_range.upper_force;
        curve_state.upper_range_x_time = last_time();
        curve_state.upper_range_x_deformation =
            testdata_range.upper_deformation;
        dirtyfy_state();

        if (l_y != curve_lower_y() || u_y != curve_upper_y()
            || u_x_t != curve_upper_x_time()
            || u_x_dfm != curve_upper_x_deformation()) {
            update_curve_label();
            SEND_VALUE(point_number_reg(CHANNEL_TIME), (uint16_t)0);
            SEND_VALUE(point_number_reg(CHANNEL_DEFORMATION), (uint16_t)0);
            curve_state.current_x_time = 0;
            curve_state.current_x_deformation = 0;
        }
    } while (0);

    do { /* send data */
        float s_t, s_d;
        s_t = step_time();
        s_d = step_deformation();

        static uint16_t buffer[60];
        int sent;

        sent = 0;
        if (curve_state.current_type == FORCE_TIME) {
            while (curve_state.current_x_time < curve_state.upper_range_x_time
            ) {
                buffer[sent++] =
                    to_data(force_at__time(curve_state.current_x_time));
                if (sent == 60) {
                    send_datas(CHANNEL_TIME, buffer, sent);
                    sent = 0;
                }
                curve_state.current_x_time += s_t;
            }
            if (sent != 0) {
                send_datas(CHANNEL_TIME, buffer, sent);
                sent = 0;
            }
        } else {
            while (curve_state.current_x_deformation
                   < curve_state.upper_range_x_deformation) {
                buffer[sent++] = to_data(
                    force_at__deformation(curve_state.current_x_deformation)
                );
                if (sent == 60) {
                    send_datas(CHANNEL_DEFORMATION, buffer, sent);
                    sent = 0;
                }
                curve_state.current_x_deformation += s_d;
            }
            if (sent != 0) {
                send_datas(CHANNEL_DEFORMATION, buffer, sent);
                sent = 0;
            }
        }
    } while (0);
}
