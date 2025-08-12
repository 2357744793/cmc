#ifndef UARTPRINTTEST_H
#define UARTPRINTIEST_H
#include "stdio.h"
#include "test.h"
void PrintTensileTestResult(Language printerLanguage, uint8_t idx);
void PrintCompressTestResult(Language printerLanguage, uint8_t idx);
void PrintBendTestResult(Language printerLanguage, uint8_t idx);
void PrintPeelTestResult(Language printerLanguage, uint8_t idx);
void PrintCreepTestResult(Language printerLanguage, uint8_t idx);
void PrintTensileSummaryResult(Language printerLanguage, uint8_t idx);
void PrintCompressSummaryResult(Language printerLanguage, uint8_t idx);
void PrintBendSummaryResult(Language printerLanguage, uint8_t idx);
void PrintPeelSummaryResult(Language printerLanguage, uint8_t idx);
void PrintCreepSummaryResult(Language printerLanguage, uint8_t idx);
#endif