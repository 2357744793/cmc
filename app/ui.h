#ifndef UI_H
#define UI_H

#include <stdint.h>

typedef struct {
    float position;
    float force;
} RealTimeInfo;

void init_ui(void);
void update_view();
void handle_user_input(uint8_t *f_r);

#endif
