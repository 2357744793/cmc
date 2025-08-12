/*
 * 文件名称：DateTime.c
 * 最后修改：
 * 功能说明：跟试验机相关的时钟操作模块
 */
#include "datetime.h"

/*
 * 参数：
 * 返回：
 * 说明：检测设置的日期是否否合法
 */
bool
check_date(uint16_t year, uint8_t month, uint8_t date)
{
    bool ret;

    ret = false;

    switch (month) {
    case 1:
    case 3:
    case 5:
    case 7:
    case 8:
    case 10:
    case 12:
        if ((date >= 1) && (date <= 31)) {
            ret = true;
        }
        break;
    case 4:
    case 6:
    case 9:
    case 11:
        if ((date >= 1) && (date <= 30)) {
            ret = true;
        }
        break;
    case 2:
        // 2000~2099年的闰年可以被4整除
        if (0 == (year % 4)) {
            if ((date >= 1) && (date <= 29)) {
                ret = true;
            }
        } else {
            if ((date >= 1) && (date <= 28)) {
                ret = true;
            }
        }
        break;
    default:
        break;
    }

    return ret;
}
