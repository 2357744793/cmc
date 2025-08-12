#include "stdio.h"
#include "test.h"
#include "UartPrinter.h"
#include <math.h>
#include <os.h>
#include "debugging.h"
#include "PCF8563.h"
#include "fs_report.h"
#include "ui.h"
#include "stdlib.h"
#include "string.h"
#include "summary.h"
#include "show_dimen.h"

char strBuffer[64] = {0};

static TestReport report_showing;

typedef enum { force = 0, size, stress, percentage } summaryUnit;

static void
print_line_colon(const char *buf1, const char *buf2)
{
    OS_ERR err;

    writePrinterBuffer(buf1);
    writePrinterBuffer(": ");
    writePrinterBuffer(buf2);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
print_summary(
    Summary *smr_r,
    TestReport *report_showing,
    Language printerLanguage,
    uint16_t a,
    uint8_t s
)
{
    OS_ERR err;

    writePrinterBuffer(get_text(printerLanguage, a));
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);

    switch (s) {
    case force:
        print_force(
            strBuffer, smr_r->maxv, dimen_parameter_of(report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_MAXIMUM), strBuffer);
        print_force(
            strBuffer, smr_r->minv, dimen_parameter_of(report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_MINIMUM), strBuffer);
        print_force(
            strBuffer, smr_r->avgv, dimen_parameter_of(report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_AVERAGE), strBuffer);
        break;

    case size:
        print_size(strBuffer, smr_r->maxv, dimen_parameter_of(report_showing));
        print_line_colon(get_text(printerLanguage, WORD_MAXIMUM), strBuffer);
        print_size(strBuffer, smr_r->minv, dimen_parameter_of(report_showing));
        print_line_colon(get_text(printerLanguage, WORD_MINIMUM), strBuffer);
        print_size(strBuffer, smr_r->avgv, dimen_parameter_of(report_showing));
        print_line_colon(get_text(printerLanguage, WORD_AVERAGE), strBuffer);
        break;

    case stress:
        print_stress(strBuffer, smr_r->maxv);
        print_line_colon(get_text(printerLanguage, WORD_MAXIMUM), strBuffer);
        print_stress(strBuffer, smr_r->minv);
        print_line_colon(get_text(printerLanguage, WORD_MINIMUM), strBuffer);
        print_stress(strBuffer, smr_r->avgv);
        print_line_colon(get_text(printerLanguage, WORD_AVERAGE), strBuffer);
        break;

    case percentage:
        print_percentage(strBuffer, smr_r->maxv);
        print_line_colon(get_text(printerLanguage, WORD_MAXIMUM), strBuffer);
        print_percentage(strBuffer, smr_r->minv);
        print_line_colon(get_text(printerLanguage, WORD_MINIMUM), strBuffer);
        print_percentage(strBuffer, smr_r->avgv);
        print_line_colon(get_text(printerLanguage, WORD_AVERAGE), strBuffer);
        break;
    default:
        break;
    }
}

static void
PrintTime(DateTime *timeStamp)
{
    OS_ERR err;
    sprintf(
        strBuffer,
        "%d-%02d-%02d %02d:%02d:%02d",
        timeStamp->year,
        timeStamp->month,
        timeStamp->date,
        timeStamp->hour,
        timeStamp->minute,
        timeStamp->second
    );
    writePrinterBuffer(strBuffer);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

/*
 * 参数：
 * 返回：
 * 说明：打印拉伸试验结果
 */
void
PrintTensileTestResult(Language printerLanguage, uint8_t idx)
{
    OS_ERR err;
    int number;
    // float f;

    get_report(idx, &report_showing);
    number = report_number_of(idx);
    writePrinterBuffer(get_text(printerLanguage, WORD_TENSILE_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    // 试样编号
    sprintf(strBuffer, "%d", number);
    print_line_colon(get_text(printerLanguage, WORD_SPECIMEN_NO), strBuffer);

    // 标距

    print_size(
        strBuffer,
        size_to(
            report_showing.parameter.tensile.gauge,
            report_showing.parameter.tensile.dimen.size_unit
        ),
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_GAUGE), strBuffer);

    if (tensile_parameter.specimen_type == TensileSpecimenBar) {// 棒状
        print_size(
            strBuffer,
            size_to(
                report_showing.parameter.tensile.size.bar.diameter,
                report_showing.parameter.tensile.dimen.size_unit
            ),
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_DIAMETER), strBuffer);
    } else if (tensile_parameter.specimen_type == TensileSpecimenPlate) {
        // 板状

        print_size(
            strBuffer,
            size_to(
                report_showing.parameter.tensile.size.plate.width,
                report_showing.parameter.tensile.dimen.size_unit
            ),
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_WIDTH), strBuffer);

        print_size(
            strBuffer,
            size_to(
                report_showing.parameter.tensile.size.plate.thickness,
                report_showing.parameter.tensile.dimen.size_unit
            ),
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_THICHNESS), strBuffer);
    } else {// 管状
        print_size(
            strBuffer,
            size_to(
                report_showing.parameter.tensile.size.pipe.inner_diameter,
                report_showing.parameter.tensile.dimen.size_unit
            ),
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(
            get_text(printerLanguage, WORD_INNER_DIAMETER), strBuffer
        );

        print_size(
            strBuffer,
            report_showing.parameter.tensile.size.pipe.outer_diameter,
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(
            get_text(printerLanguage, WORD_OUTER_DIAMETER), strBuffer
        );
    }

    // 试验速度
    switch (report_showing.parameter.tensile.motion.mode)
    {
    case ConstVelocity:
        print_speed(strBuffer, report_showing.parameter.tensile.motion.degree.speed,
                dimen_parameter_of(&report_showing)
                );
        break;
    
    case ConstForceRate:
        print_force_rate(strBuffer, report_showing.parameter.tensile.motion.degree.speed,
                dimen_parameter_of(&report_showing)
            );
        break;

    default:
        break;
    }
    
    print_line_colon(
        get_text(printerLanguage, WORD_TEST_SPEED), strBuffer
    );

    // 最大力
    print_force(
        strBuffer,
        report_showing.result.tensile.Fm,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_FM), strBuffer);

    // 拉伸强度
    print_stress(strBuffer, report_showing.result.tensile.Rm);
    print_line_colon(get_text(printerLanguage, WORD_RM), strBuffer);

    print_stress(strBuffer, report_showing.result.tensile.Re);
    print_line_colon(get_text(printerLanguage, WORD_RE), strBuffer);

    // 变形
    print_size(
        strBuffer,
        report_showing.result.tensile.dfm,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_DEFORMATION), strBuffer);

    // 断裂形变
    print_percentage(strBuffer, report_showing.result.tensile.A);
    print_line_colon(get_text(printerLanguage, WORD_A), strBuffer);

    // 横截面积
    print_area(
        strBuffer,
        cross_sectional_area(&report_showing),
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_CSA), strBuffer);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintCompressTestResult(Language printerLanguage, uint8_t idx)
{
    OS_ERR err;
    int number;

    get_report(idx, &report_showing);
    number = report_number_of(idx);
    writePrinterBuffer(get_text(printerLanguage, WORD_COMPRESS_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    // 试样编号
    sprintf(strBuffer, "%d", number);
    print_line_colon(get_text(printerLanguage, WORD_SPECIMEN_NO), strBuffer);

    // 最大力
    print_force(
        strBuffer,
        report_showing.result.compress.Fm,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_FM), strBuffer);

    // 抗压强度
    print_stress(strBuffer, report_showing.result.compress.Sigma_M);
    print_line_colon(get_text(printerLanguage, WORD_C_STRENGTH), strBuffer);

    // 变形
    print_size(
        strBuffer,
        report_showing.result.compress.dfm,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_DEFORMATION), strBuffer);

    // 破坏应变
    print_percentage(strBuffer, report_showing.result.compress.Epsilon_cB);
    print_line_colon(get_text(printerLanguage, WORD_RU_STRAIN), strBuffer);

    // 横截面积
    print_area(
        strBuffer,
        cross_sectional_area(&report_showing),
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_CSA), strBuffer);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintBendTestResult(Language printerLanguage, uint8_t idx)
{
    OS_ERR err;
    int number;

    get_report(idx, &report_showing);
    number = report_number_of(idx);
    writePrinterBuffer(get_text(printerLanguage, WORD_BEND_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    // 试样编号
    sprintf(strBuffer, "%d", number);
    print_line_colon(get_text(printerLanguage, WORD_SPECIMEN_NO), strBuffer);

    // 试样长度
    print_size(
        strBuffer,
        report_showing.parameter.bend.span,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_SPAN), strBuffer);

    if (bend_parameter.specimen_type == BendSpecimenBar) {// 棒状
        print_size(
            strBuffer,
            report_showing.parameter.bend.size.bar.diameter,
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_DIAMETER), strBuffer);

    } else if (bend_parameter.specimen_type == BendSpecimenPlate) {
        // 板状
        print_size(
            strBuffer,
            report_showing.parameter.bend.size.plate.width,
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_WIDTH), strBuffer);

        print_size(
            strBuffer,
            report_showing.parameter.bend.size.plate.thickness,
            dimen_parameter_of(&report_showing)
        );
        print_line_colon(get_text(printerLanguage, WORD_THICHNESS), strBuffer);
    }

    // 试验速度
    switch (report_showing.parameter.bend.motion.mode)
    {
    case ConstVelocity:
        print_speed(strBuffer, report_showing.parameter.bend.motion.degree.speed,
                dimen_parameter_of(&report_showing)
                );
        break;
    
    case ConstForceRate:
        print_force_rate(strBuffer, report_showing.parameter.bend.motion.degree.speed,
                dimen_parameter_of(&report_showing)
            );
        break;

    default:
        break;
    }
    print_line_colon(
        get_text(printerLanguage, WORD_TEST_SPEED), strBuffer
    );

    // 最大力
    print_force(
        strBuffer,
        report_showing.result.bend.Fm,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_FM), strBuffer);

    // 弯曲强度
    print_stress(strBuffer, report_showing.result.bend.Sigma_fM);
    print_line_colon(get_text(printerLanguage, WORD_F_STRENGTH), strBuffer);

    print_stress(strBuffer, report_showing.result.bend.Ef);
    print_line_colon(get_text(printerLanguage, WORD_EF), strBuffer);

    // 挠度
    print_size(
        strBuffer,
        report_showing.result.bend.dfl,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_DEFLECTION), strBuffer);

    // 断裂应变
    print_percentage(strBuffer, report_showing.result.bend.Epsilon_fB);
    print_line_colon(get_text(printerLanguage, WORD_BR_STRAIN), strBuffer);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintPeelTestResult(Language printerLanguage, uint8_t idx)
{
    OS_ERR err;
    int number;

    get_report(idx, &report_showing);
    number = report_number_of(idx);
    writePrinterBuffer(get_text(printerLanguage, WORD_PEEL_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    // 试样编号
    sprintf(strBuffer, "%d", number);
    print_line_colon(get_text(printerLanguage, WORD_SPECIMEN_NO), strBuffer);

    // 宽度
    print_size(
        strBuffer,
        report_showing.parameter.peel.width,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_WIDTH), strBuffer);

    // 长度
    print_size(
        strBuffer,
        report_showing.parameter.peel.length,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_LENGTH), strBuffer);

    // 试样速度
    print_speed(strBuffer, report_showing.parameter.peel.motion.degree.speed,
                dimen_parameter_of(&report_showing)
                );
    print_line_colon(
        get_text(printerLanguage, WORD_TEST_SPEED), strBuffer
    );

    // 平均力
    print_force(
        strBuffer,
        report_showing.result.peel.Favg,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_AVG_FORCE), strBuffer);

    // 最大力
    print_force(
        strBuffer,
        report_showing.result.peel.Fmax,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_FM), strBuffer);

    // 最小力
    print_force(
        strBuffer,
        report_showing.result.peel.Fmin,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_MIN_FORCE), strBuffer);

    print_N_mm(
        strBuffer,
        report_showing.result.peel.Rp,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_RP), strBuffer);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintCreepTestResult(Language printerLanguage, uint8_t idx)
{
    OS_ERR err;
    int number;

    get_report(idx, &report_showing);
    number = report_number_of(idx);
    writePrinterBuffer(get_text(printerLanguage, WORD_CREEP_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);

    // 日期
    PrintTime(&report_showing.time);

    // 试样编号

    sprintf(strBuffer, "%d", number);
    print_line_colon(get_text(printerLanguage, WORD_SPECIMEN_NO), strBuffer);

    // 保持秒数
    sprintf(strBuffer, "%.1fs", report_showing.result.creep.seconds);
    print_line_colon(get_text(printerLanguage, WORD_SECONDS), strBuffer);

    // 蠕变
    print_size(
        strBuffer,
        report_showing.result.creep.l,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_CREEP), strBuffer);

    // 最大力
    print_force(
        strBuffer,
        report_showing.result.creep.Fm,
        dimen_parameter_of(&report_showing)
    );
    print_line_colon(get_text(printerLanguage, WORD_FM), strBuffer);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);

    // writePrinterBuffer();
    // writePrinterBuffer(strBuffer);
    // printerLF();
    // OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintTensileSummaryResult(Language printerLanguage, uint8_t idx)
{
    Summary *smr_r;
    OS_ERR err;

    get_report(idx, &report_showing);

    writePrinterBuffer(get_text(printerLanguage, WORD_TENSILE_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    sprintf(strBuffer, "%d", number_report_in_group(idx));
    print_line_colon(
        get_text(printerLanguage, WORD_SPECIMEN_NUMBER), strBuffer
    );

    smr_r = get_summary(idx, 0);

    // 最大力
    print_summary(smr_r, &report_showing, printerLanguage, WORD_FM, force);

    smr_r = get_summary(idx, 1);

    // 抗拉强度
    print_summary(smr_r, &report_showing, printerLanguage, WORD_RM, stress);

    smr_r = get_summary(idx, 2);

    // 变形
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_DEFORMATION, size
    );

    smr_r = get_summary(idx, 3);

    // 断后伸长率
    print_summary(smr_r, &report_showing, printerLanguage, WORD_A, percentage);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintCompressSummaryResult(Language printerLanguage, uint8_t idx)
{
    Summary *smr_r;
    OS_ERR err;

    get_report(idx, &report_showing);

    writePrinterBuffer(get_text(printerLanguage, WORD_COMPRESS_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    sprintf(strBuffer, "%d", number_report_in_group(idx));
    print_line_colon(
        get_text(printerLanguage, WORD_SPECIMEN_NUMBER), strBuffer
    );

    smr_r = get_summary(idx, 0);

    // 最大力
    print_summary(smr_r, &report_showing, printerLanguage, WORD_FM, force);

    smr_r = get_summary(idx, 1);

    // 抗拉强度
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_C_STRENGTH, stress
    );

    smr_r = get_summary(idx, 2);

    // 变形
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_DEFORMATION, size
    );

    smr_r = get_summary(idx, 3);

    // 破坏后应变
    print_summary(smr_r, &report_showing, printerLanguage, WORD_RU_STRAIN, percentage);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintBendSummaryResult(Language printerLanguage, uint8_t idx)
{
    Summary *smr_r;
    OS_ERR err;

    get_report(idx, &report_showing);
    writePrinterBuffer(get_text(printerLanguage, WORD_BEND_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    sprintf(strBuffer, "%d", number_report_in_group(idx));
    print_line_colon(
        get_text(printerLanguage, WORD_SPECIMEN_NUMBER), strBuffer
    );

    smr_r = get_summary(idx, 0);

    // 最大力
    print_summary(smr_r, &report_showing, printerLanguage, WORD_FM, force);

    smr_r = get_summary(idx, 1);

    // 弯曲强度
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_F_STRENGTH, stress
    );

    smr_r = get_summary(idx, 2);

    // 挠度
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_DEFLECTION, size
    );

    smr_r = get_summary(idx, 3);

    // 断裂应变
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_BR_STRAIN, percentage
    );

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintPeelSummaryResult(Language printerLanguage, uint8_t idx)
{
    Summary *smr_r;
    OS_ERR err;

    get_report(idx, &report_showing);

    writePrinterBuffer(get_text(printerLanguage, WORD_PEEL_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    sprintf(strBuffer, "%d", number_report_in_group(idx));
    print_line_colon(
        get_text(printerLanguage, WORD_SPECIMEN_NUMBER), strBuffer
    );

    smr_r = get_summary(idx, 0);

    // 最大力
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_MAX_FORCE, force
    );

    smr_r = get_summary(idx, 1);

    // 最小力
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_MIN_FORCE, force
    );

    smr_r = get_summary(idx, 2);

    // 平均力
    print_summary(
        smr_r, &report_showing, printerLanguage, WORD_AVG_FORCE, force
    );

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}

void
PrintCreepSummaryResult(Language printerLanguage, uint8_t idx)
{
    Summary *smr_r;
    OS_ERR err;

    get_report(idx, &report_showing);
    writePrinterBuffer(get_text(printerLanguage, WORD_CREEP_TEST));

    // 空行
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    // 日期
    PrintTime(&report_showing.time);

    sprintf(strBuffer, "%d", number_report_in_group(idx));
    print_line_colon(
        get_text(printerLanguage, WORD_SPECIMEN_NUMBER), strBuffer
    );

    smr_r = get_summary(idx, 0);

    // 保载秒数
    writePrinterBuffer(get_text(printerLanguage, WORD_SECONDS));
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    print_seconds(strBuffer, smr_r->maxv);
    print_line_colon(get_text(printerLanguage, WORD_MAXIMUM), strBuffer);
    print_seconds(strBuffer, smr_r->minv);
    print_line_colon(get_text(printerLanguage, WORD_MINIMUM), strBuffer);
    print_seconds(strBuffer, smr_r->avgv);
    print_line_colon(get_text(printerLanguage, WORD_AVERAGE), strBuffer);

    smr_r = get_summary(idx, 1);

    // 蠕变
    print_summary(smr_r, &report_showing, printerLanguage, WORD_CREEP, size);

    smr_r = get_summary(idx, 2);

    // 最大力
    print_summary(smr_r, &report_showing, printerLanguage, WORD_FM, force);

    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
    printerLF();
    OSTimeDly(20, OS_OPT_TIME_DLY, &err);
}
