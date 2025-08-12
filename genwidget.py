#!/usr/bin/python

import sys
import time
from typing import NamedTuple
from collections import defaultdict
from enum import Enum

class DataType(Enum):
    OPTION = 1
    SIZE = 2
    FORCE = 3
    SPEED = 4
    PERCENTAGE = 5
    FIXED = 6

class Page(NamedTuple):
    name: str

class Button(NamedTuple):
    page: Page
    name: str

class Label(NamedTuple):
    page: Page
    name: str

class Input(NamedTuple):
    page: Page
    name: str

class Table(NamedTuple):
    page: Page
    name: str

page_addr = {}
widgets = []
label_size = {}
input_datatype = {}
table_row = {}
table_column = {}

def input_size(ipt):
    if input_datatype[ipt] == DataType.OPTION:
        return 1
    else:
        return 2

def new_page(name, addr):
    page_addr[Page(name)] = addr

def new_button(page, name):
    widgets.append(Button(page, name))

def new_label(page, name, size):
    lbl = Label(page, name)
    widgets.append(lbl)
    label_size[lbl] = size

def new_input(page, name, datatype):
    ipt = Input(page, name)
    widgets.append(ipt)
    input_datatype[ipt] = datatype

def new_table(page, name, row, column):
    t = Table(page, name)
    widgets.append(t)
    table_row[t] = row
    table_column[t] = column


# Test Choosing Page

new_page("Test Choosing", 2)
for test in [
        "Tensile Test",
        "Compress Test",
        "Bend Test",
        "Peel Test",
        "Creep Test",
        "Language"
        ]:
    new_button(Page("Test Choosing"), f"Choose {test}")
new_label(Page("Test Choosing"), "Version Number", 3)


# Test Page

new_page("Test", 3)
for button in [
        "Return",
        "Settings",
        "Print",
        "Query",
        "Up",
        "Down",
        "Start",
        "Stop",
        "Reset",
        ]:
    new_button(Page("Test"), button)
new_label(Page("Test"), "Test Type", 8)
new_label(Page("Test"), "Specimen Number", 1)
new_label(Page("Test"), "Test Status", 11)
new_table(Page("Test"), "Realtime Infomation", 1, [5, 5, 5, 5])
new_table(Page("Test"), "x coordinate",8 ,[5])
new_table(Page("Test"), "y coordinate",6 ,[5])
new_label(Page("Test"), "Force", 3)
new_label(Page("Test"), "x axis unit", 3)
new_button(Page("Test"), "switch x axis unit")
new_table(Page("Test"), "Test Info", 7, [3, 5, 5, 5])
new_button(Page("Test"), "Force Reset")
new_button(Page("Test"), "Displacement Reset")
new_label(Page("Test"), "Auxiliary Info", 6)

# Query Page

new_page("Query", 4)
new_table(Page("Query"), "report", 18, [6, 6, 6])
for btn in [
        "Return",
        "Previous_Group",
        "Next_Group",
        "Previous",
        "Next",
        "Delete",
        "Print"
        ]:
    new_button(Page("Query"), btn)

# Tensile Test Parameter Page

new_page("Tensile Test Parameters", 15)
for ipt in [
        ("Force Unit", DataType.OPTION),
        ("Take the Negative", DataType.OPTION),
        ("Size Unit", DataType.OPTION),
        ("Direction", DataType.OPTION),
        ("Mode", DataType.OPTION),
        ("Reset", DataType.OPTION),
        ("Speed", DataType.SPEED),
        ("Preload", DataType.FORCE),
        ("Type", DataType.OPTION),
        ("Gauge", DataType.SIZE),
        ("Field1", DataType.SIZE),
        ("Field2", DataType.SIZE),
        ("Stop when Displacement", DataType.SIZE),
        ("Stop when Deformation", DataType.SIZE),
        ("Stop when Force", DataType.FORCE),
        ("Force dropping at fracture", DataType.PERCENTAGE),
        ("Material Quality",DataType.OPTION)
        ]:
    new_input(Page("Tensile Test Parameters"), ipt[0], ipt[1])
new_button(Page("Tensile Test Parameters"), "Return")
new_button(Page("Tensile Test Parameters"), "Calibration")
new_button(Page("Tensile Test Parameters"), "Admin")

# Bend Test Parameters Page

new_page("Bend Test Parameters", 17)
for ipt in [
        ("Force Unit", DataType.OPTION),
        ("Take the Negative", DataType.OPTION),
        ("Size Unit", DataType.OPTION),
        ("Direction", DataType.OPTION),
        ("Mode", DataType.OPTION),
        ("Reset", DataType.OPTION),
        ("Speed", DataType.SPEED),
        ("Preload", DataType.FORCE),
        ("Type", DataType.OPTION),
        ("Field1", DataType.SIZE),
        ("Field2", DataType.SIZE),
        ("Support Span", DataType.SIZE),
        ("Stop when Displacement", DataType.SIZE),
        ("Stop when Deformation", DataType.SIZE),
        ("Stop when Force", DataType.FORCE),
        ("Force dropping at fracture", DataType.PERCENTAGE),
        ("Material Quality",DataType.OPTION)
        ]:
    new_input(Page("Bend Test Parameters"), ipt[0], ipt[1])
new_button(Page("Bend Test Parameters"), "Return")
new_button(Page("Bend Test Parameters"),"Calibration")
new_button(Page("Bend Test Parameters"), "Admin")

# Pell Test Parameters Page

new_page("Peel Test Parameters", 18)
for ipt in [
        ("Force Unit", DataType.OPTION),
        ("Take the Negative", DataType.OPTION),
        ("Size Unit", DataType.OPTION),
        ("Direction", DataType.OPTION),
        ("Speed", DataType.SPEED),
        ("Preload", DataType.FORCE),
        ("Reset", DataType.OPTION),
        ("Field1", DataType.SIZE),
        ("Field2", DataType.SIZE),
        ("Stop when Displacement", DataType.SIZE),
        ("Stop when Force", DataType.FORCE),
        ("From", DataType.SIZE),
        ("To", DataType.SIZE)
        ]:
    new_input(Page("Peel Test Parameters"), ipt[0], ipt[1])
new_button(Page("Peel Test Parameters"), "Return")
new_button(Page("Peel Test Parameters"),"Calibration")
new_button(Page("Peel Test Parameters"), "Admin")

# Creep Test Parameters Page

new_page("Creep Test Parameters", 19)
for ipt in [
        ("Force Unit", DataType.OPTION),
        ("Take the Negative", DataType.OPTION),
        ("Size Unit", DataType.OPTION),
        ("Direction", DataType.OPTION),
        ("Reset", DataType.OPTION),
        ("Load", DataType.FORCE),
        ("Test Time", DataType.FIXED),
        ("Force dropping at fracture", DataType.PERCENTAGE),
        ("Material Quality",DataType.OPTION),
        ("Mode", DataType.OPTION)
        ]:
    new_input(Page("Creep Test Parameters"), ipt[0], ipt[1])
new_button(Page("Creep Test Parameters"), "Return")
new_button(Page("Creep Test Parameters"),"Calibration")
new_button(Page("Creep Test Parameters"), "Admin")

# Calibration Password Input Page

new_page("Calibration Password Input", 20)
new_button(Page("Calibration Password Input"), "return")
new_button(Page("Calibration Password Input"), "Confirm")
new_input(Page("Calibration Password Input"), "password", DataType.FIXED)

#Calibration Page

new_page("Calibration", 21)
new_button(Page("Calibration"), "return")
new_button(Page("Calibration"), "Confirm")
new_button(Page("Calibration"), "Intercept Zero")
new_button(Page("Calibration"), "Intercept Half-range")
for btn in ["0","1","2","3","4","5"]:
    new_button(Page("Calibration"),"Intercept" + btn)
for ipt in ["0","1","2","3","4","5"]:
    new_input(Page("Calibration"), "Force" + ipt,DataType.FORCE)
for ipt in ["0","1","2","3","4","5"]:
    new_input(Page("Calibration"),"Multiple-Point"+ipt, DataType.FIXED)
new_label(Page("Calibration"), "Speed", 6)
new_label(Page("Calibration"), "ADC", 7)
new_label(Page("Calibration"), "Force", 6)
# new_label(Page("Calibration"), "Range", 6)
new_button(Page("Calibration"), "Up")
new_button(Page("Calibration"), "Down")
new_button(Page("Calibration"), "Stop")
new_input(Page("Calibration"), "Zero Point", DataType.FIXED)
new_input(Page("Calibration"), "Half-range Point", DataType.FIXED)
new_input(Page("Calibration"), "max force", DataType.FIXED)
new_input(Page("Calibration"), "Force Zero", DataType.FORCE)
new_input(Page("Calibration"), "Force Half Range", DataType.FORCE)

# ComPress Test Parameters

new_page("ComPress Test Parameters", 16)
for ipt in [
        ("Force Unit", DataType.OPTION),
        ("Take the Negative", DataType.OPTION),
        ("Size Unit", DataType.OPTION),
        ("Direction", DataType.OPTION),
        ("Mode", DataType.OPTION),
        ("Reset", DataType.OPTION),
        ("Speed", DataType.SPEED),
        ("Preload", DataType.FORCE),
        ("Type", DataType.OPTION),
        ("Gauge", DataType.SIZE),
        ("Field1", DataType.SIZE),
        ("Field2", DataType.SIZE),
        ("Stop when Displacement", DataType.SIZE),
        ("Stop when Deformation", DataType.SIZE),
        ("Stop when Force", DataType.FORCE),
        ("Force dropping at fracture", DataType.PERCENTAGE),
        ("Material Quality",DataType.OPTION)
        ]:
    new_input(Page("ComPress Test Parameters"), ipt[0], ipt[1])
new_button(Page("ComPress Test Parameters"), "Return")
new_button(Page("ComPress Test Parameters"),"Calibration")
new_button(Page("ComPress Test Parameters"), "Admin")

# Admin Password Input Page
new_page("Admin Password Input", 22)
new_button(Page("Admin Password Input"), "return")
new_button(Page("Admin Password Input"), "Confirm")
new_input(Page("Admin Password Input"), "password", DataType.FIXED)
new_label(Page("Admin Password Input"), "USB Test", 15)
new_label(Page("Admin Password Input"), "Overload Times", 10)
for ipt in["year", "month", "date", "hour", "minute"] :
    new_input(Page("Admin Password Input"), ipt, DataType.FIXED)

pages = [
    "Calibration Password Input",
    "Calibration",
    "Admin Password Input",
]


# Address Allocation

WIDGET_BASE_ADDRESS = 0xA000
PER_PAGE_SIZE = 0x0100
BUTTON_BASE_OFFSET = 0x0000
LABEL_BASE_OFFSET = 0x0020
INPUT_BASE_OFFSET = 0x0060
TABLE_BASE_OFFSET = 0x00A0

DATATYPE_SP_ZH_BASE_ADDRESS = 0xE000
DATATYPE_SP_EN_BASE_ADDRESS = 0xD000
PER_SP_SIZE = 0x0010

widget_addr = {}
input_sp_zh = defaultdict(lambda : 0xFFFF)
input_sp_en = defaultdict(lambda : 0xFFFF)

def page_base_addr(page):
    return WIDGET_BASE_ADDRESS + page_addr[page] * PER_PAGE_SIZE

current_sp_zh_addr = DATATYPE_SP_ZH_BASE_ADDRESS
current_sp_en_addr = DATATYPE_SP_EN_BASE_ADDRESS
current_addr = {}
for p in page_addr:
    current_addr[p] = [0, 0, 0, 0]
for w in widgets:
    match w:
        case Button(p, name):
            widget_addr[w] = page_base_addr(p) + BUTTON_BASE_OFFSET + current_addr[p][0]
            current_addr[p][0] += 1
        case Label(p, name):
            widget_addr[w] = page_base_addr(p) + LABEL_BASE_OFFSET + current_addr[p][1]
            current_addr[p][1] += label_size[w]
        case Input(p, name):
            widget_addr[w] = page_base_addr(p) + INPUT_BASE_OFFSET + current_addr[p][2]
            current_addr[p][2] += input_size(w)
            if input_datatype[w] == DataType.FORCE or input_datatype[w] == DataType.SIZE or input_datatype[w] == DataType.SPEED:
                input_sp_zh[w] = current_sp_zh_addr
                input_sp_en[w] = current_sp_en_addr
                current_sp_zh_addr += PER_SP_SIZE
                current_sp_en_addr += PER_SP_SIZE
        case Table(p, name):
            widget_addr[w] = page_base_addr(p) + TABLE_BASE_OFFSET + current_addr[p][3]
            current_addr[p][3] += table_row[w] * sum(table_column[w])

# C Code Generating

def datatype_c_enum(dt):
    return "DATATYPE_" + dt.name.upper()
def datatype_c_value(dt):
    if dt == DataType.OPTION:
        return "uint16_t"
    elif dt == DataType.FIXED:
        return "int32_t"
    else:
        return "float"

def page_c_enum(page):
    return "PAGE_" + page.name.upper().replace(" ", "_").replace("-", "_")
def page_c_updater(page):
    return page.name.lower().replace(" ", "_").replace("-", "_") + "_page_updater"
def page_c_struct(page):
    return f"[{page_c_enum(page)}] = {{{page_addr[page]}, {page_c_updater(page)}}},"
def button_c_enum(bt):
    return "BUTTON_" + f"{bt.page.name} {bt.name}".upper().replace(" ", "_").replace("-", "_")
def button_c_handler(bt):
    return button_c_enum(bt).lower() + "_handler"
def label_c_enum(lbl):
    return "LABEL_" + f"{lbl.page.name} {lbl.name}".upper().replace(" ", "_").replace("-", "_")
def label_c_updater(lbl):
    return label_c_enum(lbl).lower() + "_updater"
def label_c_struct(lbl):
    return f"[{label_c_enum(lbl)}] = {{{widget_addr[lbl]:#x}, {label_c_updater(lbl)}, {2*label_size[lbl]}}},"
def input_c_enum(ipt):
    return "INPUT_" + f"{ipt.page.name} {ipt.name}".upper().replace(" ", "_").replace("-", "_")
def input_c_handler(ipt):
    return input_c_enum(ipt).lower() + "_handler"
def input_c_updater(ipt):
    return input_c_enum(ipt).lower() + "_updater"
def input_c_unit_updater(ipt):
    return input_c_enum(ipt).lower() + "_unit_updater"
def input_c_decimal_place_updater(ipt):
    return input_c_enum(ipt).lower() + "_decimal_place_updater"
def input_c_struct_updater(ipt):
    updater = ""
    match input_datatype[ipt]:
        case DataType.OPTION:
            updater = input_c_updater(ipt) + ", NULL, NULL, NULL, NULL"
        case DataType.FIXED:
            updater = "NULL, " + input_c_updater(ipt) + ", NULL, NULL, NULL"
        case DataType.PERCENTAGE:
            updater = "NULL, NULL, " + input_c_updater(ipt) + ", NULL, NULL"
        case _:
            updater = "NULL, NULL, " + input_c_updater(ipt) + f", {input_c_unit_updater(ipt)}, {input_c_decimal_place_updater(ipt)}"
    return updater
def input_c_struct(ipt):
    return f"[{input_c_enum(ipt)}] = {{{input_sp_zh[ipt]:#x}, {input_sp_en[ipt]:#x}, {widget_addr[ipt]:#x}, {input_c_struct_updater(ipt)}, {datatype_c_enum(input_datatype[ipt])}}},"
def table_c_enum(tbl):
    return "TABLE_" + f"{tbl.page.name} {tbl.name}".upper().replace(" ", "_").replace("-", "_")
def table_c_updater(tbl):
    return table_c_enum(tbl).lower() + "_updater"
def table_column_c_struct(tbl):
    return "{" + ', '.join(map(lambda n: str(2*n), table_column[tbl])) + "}"
def table_c_struct(tbl):
    return f"[{table_c_enum(tbl)}] = {{{widget_addr[tbl]:#x}, {table_c_updater(tbl)}, {table_row[tbl]}, {table_column_c_struct(tbl)}}},"


# Show address

def show_widget(w):
    match w:
        case Button(_, n):
            print(f"Button: {n}, Address: {widget_addr[w]:#x}")
        case Label(_, n):
            print(f"Label: {n}, Address: {widget_addr[w]:#x}, Size: {2 * label_size[w]}")
        case Input(_, n):
            print(f"Input: {n}, Address: {widget_addr[w]:#x}, Datatype: {input_datatype[w].name}, SP(ZH): {input_sp_zh[w]:#x}, SP(EN): {input_sp_en[w]:#x}")
        case Table(_, n):
            for i in range(table_row[w]):
                for j in range(len(table_column[w])):
                    print(f"Table: {n}, Row: {i+1}, Col: {j+1}, Address: {widget_addr[w]+i*sum(table_column[w])+sum(table_column[w][:j]):#x}, Size: {2 * table_column[w][j]}")

if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "-p":
        for pg in page_addr:
            print(f"{page_addr[pg]} {pg.name}")
            for w in widgets:
                if w.page == pg:
                    show_widget(w)
            print("")
        exit(0);

    with open("app/widget.h", "w") as f:
        f.write(f"/* This file is auto-generated by genwidget.py. ({time.asctime()}) */\n")
        f.write("#ifndef WIDGET_H\n#define WIDGET_H\n")
        f.write('#include "gettext.h"\n')

        f.write("typedef enum {\n")
        for dt in DataType:
            f.write(f"    {datatype_c_enum(dt)},\n")
        f.write("} DataType;\n")

        f.write("typedef enum {\n")
        for p in page_addr:
            f.write(f"    {page_c_enum(p)},\n")
        f.write("    PAGE_TOTAL_NUMBER\n")
        f.write("} PageID;\n")

        f.write("typedef enum {\n")
        for w in widgets:
            if isinstance(w, Button):
                f.write(f"    {button_c_enum(w)},\n")
        f.write("    BUTTON_TOTAL_NUMBER\n")
        f.write("} ButtonID;\n")

        f.write("typedef enum {\n")
        for w in widgets:
            if isinstance(w, Label):
                f.write(f"    {label_c_enum(w)},\n")
        f.write("    LABEL_TOTAL_NUMBER\n")
        f.write("} LabelID;\n")

        f.write("typedef enum {\n")
        for w in widgets:
            if isinstance(w, Input):
                f.write(f"    {input_c_enum(w)},\n")
        f.write("    INPUT_TOTAL_NUMBER\n")
        f.write("} InputID;\n")

        f.write("typedef enum {\n")
        for w in widgets:
            if isinstance(w, Table):
                f.write(f"    {table_c_enum(w)},\n")
        f.write("    TABLE_TOTAL_NUMBER\n")
        f.write("} TableID;\n")

        f.write("""
void switch_page(PageID p, Language l);
void update_page(PageID p);
void handle_input(uint8_t *f_r);
void update_input(InputID ipt);
void update_label(LabelID lbl);
void hide_input(InputID ipt);
void show_input(InputID ipt);
void update_table(TableID tbl);
uint16_t label_addr(LabelID lbl);
""")

        f.write("#endif\n")

    with open("app/widget.c", "w") as f:
        f.write(f"/* This file is auto-generated by genwidget.py. ({time.asctime()}) */\n")

        f.write('#include <string.h>\n')
        f.write('#include "screen.h"\n')
        f.write('#include "widget.h"\n')

        for p in page_addr:
            f.write(f"static void {page_c_updater(p)}(void);\n")

        for w in widgets:
            match w:
                case Button(p, n):
                    f.write(f"extern void {button_c_handler(w)}(void);\n")
                case Label(p, n):
                    f.write(f"extern const char *{label_c_updater(w)}(void);\n")
                case Input(p, n):
                    f.write(f"extern void {input_c_handler(w)}({datatype_c_value(input_datatype[w])} ipt);\n")
                    f.write(f"extern {datatype_c_value(input_datatype[w])} {input_c_updater(w)}(void);\n")
                    if input_datatype[w] != DataType.OPTION and input_datatype[w] != DataType.FIXED and input_datatype[w] != DataType.PERCENTAGE:
                        f.write(f"extern const char * {input_c_unit_updater(w)}(void);\n")
                        f.write(f"extern int {input_c_decimal_place_updater(w)}(void);\n")
                case Table(p, n):
                    f.write(f"extern const char *{table_c_updater(w)}(int row, int col);\n")


        f.write("""
static struct {
    uint16_t addr;
    void (*updater)(void);
} pages[PAGE_TOTAL_NUMBER] = {
""")
        for p in page_addr:
            f.write(f"    {page_c_struct(p)}\n")
        f.write("};\n")

        f.write("""
static struct {
    uint16_t addr;
    const char *(*updater)(void);
    int size;
} labels[LABEL_TOTAL_NUMBER] = {
""")
        for w in widgets:
            if isinstance(w, Label):
                f.write(f"    {label_c_struct(w)}\n")
        f.write("};\n")

        f.write("""
static struct {
    uint16_t sp_zh_addr;
    uint16_t sp_en_addr;
    uint16_t addr;
    uint16_t (*updater_u16)(void);
    int32_t (*updater_i32)(void);
    float (*updater_f)(void);
    const char *(*unit_updater)(void);
    int (*decimal_place_updater)(void);
    DataType type;
} inputs[INPUT_TOTAL_NUMBER] = {
""")
        for w in widgets:
            if isinstance(w, Input):
                f.write(f"    {input_c_struct(w)}\n")
        f.write("};\n")

        f.write("""
static struct {
    uint16_t addr;
    const char *(*updater)(int row, int col);
    int row;
    int column_size[6];
} tables[TABLE_TOTAL_NUMBER] = {
""")
        for w in widgets:
            if isinstance(w, Table):
                f.write(f"    {table_c_struct(w)}\n")
        f.write("};\n")

        f.write("""
void
switch_page(PageID p, Language l)
{
    send_pagesw(pages[p].addr + (l == LANGUAGE_ENGLISH ? 60 : 0));
}

void
update_page(PageID p)
{
    pages[p].updater();
}
""")

        f.write("""
void
handle_input(uint8_t *f_r)
{
    uint16_t addr, v_16u;
    float v_f;
    uint32_t v_32u;
    addr = get_reg_addr(f_r);
    switch (addr) {
""")
        for w in widgets:
            match w:
                case Button(p, n):
                    f.write(f"    case {widget_addr[w]:#x}:\n")
                    f.write(f"        {button_c_handler(w)}();\n")
                    f.write(f"        break;\n")
                case Input(p, n):
                    if input_datatype[w] == DataType.OPTION:
                        f.write(f"    case {widget_addr[w]:#x}:\n")
                        f.write(f"        v_16u = get_word(f_r);\n")
                        f.write(f"        {input_c_handler(w)}(v_16u);\n")
                        f.write(f"        break;\n")
                    elif input_datatype[w] == DataType.FIXED:
                        f.write(f"    case {widget_addr[w]:#x}:\n")
                        f.write(f"        v_32u = get_dword(f_r);\n")
                        f.write(f"        v_32u = (int32_t)v_32u;\n")
                        f.write(f"        {input_c_handler(w)}(v_32u);\n")
                        f.write(f"        break;\n")
                    else :
                        f.write(f"    case {widget_addr[w]:#x}:\n")
                        f.write(f"        v_f = get_float(f_r);\n")
                        f.write(f"        {input_c_handler(w)}(v_f);\n")
                        f.write(f"        break;\n")
        f.write("""
    }
}
""")

        f.write("""
void
update_label(LabelID lbl)
{
    const char *str = labels[lbl].updater();
    size_t len = strlen(str) > labels[lbl].size ? labels[lbl].size : strlen(str);
    init_buffer(CMD_WRITE_REG, labels[lbl].addr);
    push_data((const uint8_t *)str, len);
    push_zeros(labels[lbl].size - len);
    send_buffer();
}

void
hide_input(InputID ipt)
{
    SEND_VALUE(inputs[ipt].sp_zh_addr, (uint16_t)0xFF00);
    SEND_VALUE(inputs[ipt].sp_en_addr, (uint16_t)0xFF00);
}

void
show_input(InputID ipt)
{
    SEND_REGISTER(inputs[ipt].sp_zh_addr, inputs[ipt].addr);
    SEND_REGISTER(inputs[ipt].sp_en_addr, inputs[ipt].addr);
}

void
update_input(InputID ipt)
{
    if (inputs[ipt].type == DATATYPE_OPTION) {
        uint16_t v;
        v = inputs[ipt].updater_u16();
        SEND_REGISTER(inputs[ipt].addr, v);
    }else if (inputs[ipt].type == DATATYPE_FIXED){
        int32_t v;
        v = inputs[ipt].updater_i32();
        SEND_REGISTER(inputs[ipt].addr, v);
    }else {
        float v;
        v = inputs[ipt].updater_f();
        SEND_REGISTER(inputs[ipt].addr, v);

        uint16_t word;
        if (inputs[ipt].decimal_place_updater != NULL) {
            word = (inputs[ipt].decimal_place_updater() << 8) + 0x07;
            SEND_REGISTER(inputs[ipt].sp_zh_addr+0x06, word);
            SEND_REGISTER(inputs[ipt].sp_en_addr+0x06, word);
        }

        if (inputs[ipt].unit_updater != NULL) {
            const char *unit = inputs[ipt].unit_updater();
            word = (strlen(unit) << 8) + unit[0];
            SEND_REGISTER(inputs[ipt].sp_zh_addr+0x07, word);
            SEND_REGISTER(inputs[ipt].sp_en_addr+0x07, word);
            send_text(inputs[ipt].sp_zh_addr+0x08, unit+1);
            send_text(inputs[ipt].sp_en_addr+0x08, unit+1);
        }
    }
}

void
update_table(TableID tbl)
{
    int i, j, sent, lb;

    sent = 0;
    lb = -1;
    for (i = 0; i < tables[tbl].row; ++i) {
        for (j = 0; tables[tbl].column_size[j] != 0; ++j) {
            if (lb == -1) {
                init_buffer(CMD_WRITE_REG, tables[tbl].addr + sent/2);
                lb = 0;
            }
            const char *str;
            int len;
            str = tables[tbl].updater(i, j);
            len = strlen(str) > tables[tbl].column_size[j] ? tables[tbl].column_size[j] : strlen(str);
            push_data((const uint8_t *)str, len);
            push_zeros(tables[tbl].column_size[j] - len);
            lb += tables[tbl].column_size[j];
            if (lb >= 200) {
                send_buffer();
                sent += lb;
                lb = -1;
            }
        }
    }
    if (lb > 0) {
        send_buffer();
    }
}

uint16_t
label_addr(LabelID lbl)
{
    return labels[lbl].addr;
}
""")

        for p in page_addr:
            f.write(f"static void\n{page_c_updater(p)}()\n{{\n")
            for w in widgets:
                if w.page != p:
                    continue
                match w:
                    case Label(page, name):
                        f.write(f"    update_label({label_c_enum(w)});\n")
                    case Input(page, name):
                        f.write(f"    update_input({input_c_enum(w)});\n")
                    case Table(page, name):
                        f.write(f"    update_table({table_c_enum(w)});\n")
            f.write("}\n")
