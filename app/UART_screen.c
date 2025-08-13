#include "UART_screen.h"
#include "math.h"
#include "gpio.h"
#include "stdlib.h"
#include "string.h"
#include "stdio.h"
#include "PCF8563.h"
#include "AT24C512.h"
#include "os.h"
#include "cpu.h"
#include "stdint.h"
#include "uart_.h"
#include "uart.h"
#include "light.h"
#include "deque.h"

extern float64_t temperature;
uint8_t ReceiveBuff[64] = {0};
uint8_t TransBUFF[64];
Screen_Operate SCR_OP;
PRINT_DATA PRINT_data;
static Deque screen_uart_queue;

/*串口屏数据初始化函数
 * 输入参数：
 * 输出参数：
 * 说明：某些参数有默认值
 */
void UARTScreen_DATA_INIT(void)
{
	SCR_OP.COUNTDOWN = 240;	//默认倒计时时间为240；
	SCR_OP.FLAG_TEMPPROTECT = 0;//默认温度保护不开启

	SCR_OP.TEMP_COR_MIN = 0;		//默认最小范围0
	SCR_OP.TEMP_COR_MAX = 400;		//默认最大范围400
	SCR_OP.TEMP_COR_COMPENSATION = 0;	//默认补偿值0

	SCR_OP.Material = 0;	//默认第0个材料

	SCR_OP.FRQ_MAX = 0xf4240;	//1000000
	SCR_OP.SpeedInit = 0x64;	//100
	SCR_OP.SpeedMax = 5000;	//100000
	SCR_OP.MOROT_SUB = 16;

	SCR_OP.DISTANCE_ZERO = 14.2*sin(2*M_PI*80/360)*10;			//单位mm
	SCR_OP.CAL_FLAG = 0;	//默认进行MFR计算

	SCR_OP.COE_MOVE = 0;	//体积系数默认为0

	SCR_OP.NUM_TEMPCAL = 1;		//默认温度校准取点为第一个

	SCR_OP.DECIMAL_POINT = 3;	//默认小数点保留三位

	SCR_OP.PASSWORD_CAL = 888888;		//默认密码6个8
	SCR_OP.PASSWORD_ADVSET = 666666;	//默认高级设置密码6个6

    SCR_OP.Init_Year = 2021;		//初始时间，默认2021年 11月1日
    SCR_OP.Init_Month = 11;
    SCR_OP.Init_Date = 1;

	SCR_OP.LIMIT_TIME = 180;		//限制时间  默认180天
    SCR_OP.Vendor_number = 888888;	//厂商编号  默认六个8

    SCR_OP.TEMP_COR_NUM = 1;		//默认温度校准编号为1

    SCR_OP.TEMP_COR_FLAG = 1;		//默认不进行温度校验

    memset(SCR_OP.TEMP_COR_ADDATA, 0, sizeof(SCR_OP.TEMP_COR_ADDATA));
    memset(SCR_OP.TEMP_COR_TEMPDATA, 0, sizeof(SCR_OP.TEMP_COR_TEMPDATA));

    SCR_OP.RECORD_LINENUM = 1;		//默认记录界面选择第一行
    FUNC_RECORD_INIT();
    SCR_OP.RECORD_DELETELINE = 11;	//默认删除行为11；

    {
    	int i;
    	for (i = 0; i < 12; ++i) {
    		SCR_OP.TEMP_ADJ[i] = 0;
    	}
    }
}

/*串口屏数据帧发送函数
 * 输入参数：
 * 输出参数：
 * 说明：将数据帧发送给串口屏，主要针对不同页面进行数据的发送。
 * 包括主页面、系统设置页面、PID设置页面、温度校准页面、速度设置页面以及传感器页面
 */
void Screen_TX(void)
{
	static uint8_t *s;
	// unsigned int len;

	memset(&TransBUFF, 0, sizeof(TransBUFF));

	TransBUFF[0] = 0xA5;
	TransBUFF[1] = 0X5A;
    switch (SCR_OP.MENU_NUM)
    {
    case	MENU_MAIN:
    	Menu_main_operation();
    	break;
    case	MENU_PID:
    	SCREEN_PIDREAD();
    	break;
    case	MENU_TEMP_CORRECTION:
    	SEND_CORRECTION_DATA();
    	break;
    case	MENU_SENSOR:
    	SEND_SENSOR_DATA();
    	break;
    case 	MENU_SETTIME:
    	SEND_SET();
    	break;
    case 	MENU_ADVSET:
    	SEND_ADVSET_DATA();
    	break;
	default:
		SEND_ERROR();
		break;
    }
	s = TransBUFF;
	
	UART_SendData(SCREEN_UART_PORT, TransBUFF, strlen(TransBUFF), _MODE_BLOCK);

    if(SCR_OP.MENU_NUM == MENU_MAIN)
    {
    	SEND_main_EEPDATA();
    }
    else if(SCR_OP.MENU_NUM == MENU_TEMP_CORRECTION)
    {
    	SEND_TEMPCORRECTION_EEPDATA();
    }
    else if(SCR_OP.MENU_NUM == MENU_SPEED)
    {
    	SEND_MENU_SPEED_EEPDATA();
    }
    else if(SCR_OP.MENU_NUM == MENU_TEMP_ADJ)
    {
    	SEND_ADJ_TEMP_EEPDATA();
    }
    else if(SCR_OP.MENU_NUM == 1)
    {
    	SEND_System_settings_EEPDATA();
    }
}

/*串口屏任务
 * 输入参数：
 * 输出参数：
 * 说明：进行串口屏的数据帧接收发送
 */
void UARTScreenTask(void * pdata)
{
	DateTime RTC_TIME;
	// uint32_t TEMP;
	OS_ERR err;
	//PIPO_TimerCountStart(PIPO1);
	memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
	while (1)
	{
		OSTimeDly(2, OS_OPT_TIME_DLY, &err);
		Judge_EEPROM_DATA();
		Judge_date_of_service();
		Receive_data();
		Screen_TX();
	}
}

/*接收数据函数
 * 输入参数：
 * 输出参数：
 * 说明：接收并处理触控屏发送的数据帧
 */
void Receive_data(void)
{
	uint32_t addr;
	uint8_t i = 0;

	// Uart_ClrIsr(M0P_UART1, UartRC);
	// Uart_EnableIrq(M0P_UART1, UartRxIrq);

	while(Uart_GetStatus(SCREEN_UART_PORT, UartRC) != FALSE)	//是否有数据接收
	{
		ReceiveBuff[i] = Uart_ReceiveData(M0P_UART1);
		if((ReceiveBuff[0] == 0xA5) && (ReceiveBuff[1] == 0x5A))//帧头固定两位
		{
			if(ReceiveBuff[3] == 0x83)		//读屏幕变量存储器指令
			{
				addr = (ReceiveBuff[4] << 8)|ReceiveBuff[5];	//操作地址

				if(i == (ReceiveBuff[2]+2))			//帧长度+2
				{
					switch (addr)
					{
					case MENU_CHANGE:		//菜单切换
						SCR_OP.MENU_NUM = ReceiveBuff[8];
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case KEY_RUN:			//运行按键
						FUNC_KEY_RUN();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case HEAT_STATE:	//温度控制
						HEAT_OPERATE(ReceiveBuff[8]);
						// SCR_PIDINIT();		//PID参数初始化
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case CUT_WORK:		//切料
						// Electric_cricle(ReceiveBuff[8]);
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case KEY_PRINT:		//打印按键
						FUNC_KEY_PRINT();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case COUNT_TIME:	//倒计时功能
						FUNC_COUNTDOWN();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_MVR_MFR:	//MVR或MFR转换按键
						FUNC_SET_MVR_MFR();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case FAMA_WEIHT:	//砝码称重
						FUNC_FAMA_WEIHT();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case MATERIAL_WEIHT://物料称重
						FUNC_MATERIAL_WEIHT();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case Melt_Density:	//熔融密度
						FUNC_Melt_Density();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_TEMP:		//主页设定温度功能
						Set_temperatue(ReceiveBuff[9],ReceiveBuff[10]);
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_WORKNUM:	//设定切割次数
						FUNC_SET_WORKNUM();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_WORKTIME:	//设定切割时间
						FUNC_SET_WORKTIME();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case Select_Material:	//材料选择
						FUNC_Select_Material();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_LANGUAGE:		//语言设定
						FUNC_SET_LANGUAGE();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case ELEC_REVERSE:	//电机转向
						FUNC_ELEC_REVERSE();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case TEMP_PROTECT:	//温度保护
						FUNC_TEMP_PROTECT();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_COUNTDOWN:	//设定倒计时时间
						FUNC_SET_COUNTDOWN();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_STOP_MOVE:		//设置停止位移参数
						FUNC_SET_STOP_MOVE();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_START_MOVE:		//设置开始位移参数
						FUNC_SET_START_MOVE();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_MAX_FREQUENCE:		//设置最大输出频率
						FUNC_SET_MAX_FREQUENCE();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_MAX_SPEED:			//设置最大速度
						FUNC_SET_MAX_SPEED();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_MIN_SPEED:			//设置最小速度
						FUNC_SET_MIN_SPEED();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_MOROT_SUB:			//设置电机细分
						FUNC_SET_MOROT_SUB();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_REAL_MOVE:				//实际位移输入
						FUNC_REAL_MOVE();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_Encoder_direction:		//编码器方向
						FUNC_SET_Encoder_direction();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SIT_ZERO:				//位移归零
						GET_SIT_ZERO();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_decimal_point:			//设置小数点位数
						FUNC_SET_decimal_point();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case WRITE_PASSWORD_CAL:			//校准界面密码
						FUNC_WRITE_PASSWORD_CAL();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case Amend_PASSWORD_CAL:			//修改校准界面密码
						FUNC_Amend_PASSWORD_CAL();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case WRITE_PASSWORD_ADVSET:			//高级设置密码
						FUNC_WRITE_PASSWORD_ADVSET();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case Amend_PASSWORD_ADVSET:			//修改高级设置界面密码
						FUNC_Amend_PASSWORD_ADVSET();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case Factory_reset:			//修改高级设置界面密码
						FUNC_Factory_reset();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_Serial_Number:		//输入序列号
						FUNC_Serial_Number();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_LIMIT_TIME:		//使用时间限制
						FUNC_SET_LIMIT_TIME();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					case SET_Vendor_number:		//写入厂商编号
						FUNC_SET_Vendor_number();
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					default:
						//memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						break;
					}

					if (SCR_OP.MENU_NUM == MENU_PID)
					{
						if(ReceiveBuff[4] == 0x01)		//更改PID地址
						{
							SCREEN_PIDWRITE(addr);
							memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						}
					}

					if (SCR_OP.MENU_NUM == MENU_TEMP_ADJ)
					{
						if(ReceiveBuff[4] == 0x02)
						{

							FUNC_ADJ_TEMP();


							memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						}
					}

					if (SCR_OP.MENU_NUM == MENU_TEMP_CORRECTION)
					{
						SCR_OP.TEMP_COR_FLAG = 1;
						if(ReceiveBuff[4] == 0x01)
						{
							FUNC_TEMP_CORRECTION(addr);
							memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
						}
					}

					if (SCR_OP.MENU_NUM == MENU_RECORD)
					{
						FUNC_RECORD(addr);
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
					}

					if (SCR_OP.MENU_NUM == MENU_version)
					{
						FUNC_version(addr);
						memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
					}

					//i = 0;
				}
			}
			else if(ReceiveBuff[3] == 0x81)		//读屏幕变量存储器指令		时间控件
			{
				if(i == (ReceiveBuff[2]+2))			//帧长度+2
				{
					SET_SCR_RTC();
					memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
				}
			}
			else
			{
				//memset(ReceiveBuff, 0, sizeof(ReceiveBuff));
			}
		}
		i++;
	}
	//i++;
}

/*运行按键功能函数
 * 输入参数：
 * 输出参数：
 * 说明：运行按键触发定时切割功能
 */
void FUNC_KEY_RUN(void)
{

}

/*加热功能开启函数
 * 输入参数：
 * 输出参数：
 * 说明：接收触控屏的加热操作指令
 */
void HEAT_OPERATE(uint8_t data)
{

}

/*接收打印按键函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_KEY_PRINT(void)
{

}

/*设置显示屏RTC时间
 * 输入参数：
 * 输出参数：
 */
void SET_SCR_RTC(void)
{

}

/*计时功能函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_COUNTDOWN(void)
{

}

/*设置MVR计算或MFR计算函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_SET_MVR_MFR(void)
{

}

/*砝码称重输入函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_FAMA_WEIHT(void)
{

}

/*物料称重输入函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_MATERIAL_WEIHT(void)
{

}

/*熔融密度输入函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_Melt_Density(void)
{

}

/*设置温度函数
 * 输入参数：
 * 输出参数：
 * 说明：接收触控屏设定的目标温度
 */
void Set_temperatue(uint8_t data0,uint8_t data1)	//data0 高八位;data1第八位
{

}

/*配置电机切割次数
 * 输入参数：
 * 输出参数：
 * 说明：将串口屏输入的电机切割次数参数写入
 */

void  FUNC_SET_WORKNUM(void)
{

}

/*配置电机切割时间间隔
 * 输入参数：
 * 输出参数：
 * 说明：将串口屏输入的电机切割时间间隔参数写入
 */
void FUNC_SET_WORKTIME(void)
{

}

/*材料选择函数  用于打印机
 * 输入参数：
 * 输出参数：
 * 说明：将串口屏输入的电机切割时间间隔参数写入
 */
void FUNC_Select_Material(void)
{

}

/*设置语言函数
 * 输入参数：
 * 输出参数：	0 -> 中文
 * 			1 -> 英文
 */
void FUNC_SET_LANGUAGE(void)
{

}

/*更改电机方向函数
 * 输入参数：
 * 输出参数：
 * 说明：将串口屏需要的电机方向参数写入
 */

void FUNC_ELEC_REVERSE(void)
{

}

/*温度保护功能函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_TEMP_PROTECT(void)
{

}

/*设定倒计时函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_SET_COUNTDOWN(void)
{

}

/*设置停止位移函数
 * 输入参数：
 * 输出参数：	单位mm
 */
void FUNC_SET_STOP_MOVE(void)
{

}

/*设置开始计时位移位移函数
 * 输入参数：
 * 输出参数： 单位 mm
 */
void FUNC_SET_START_MOVE(void)
{

}

/*设置最大输出频率函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_SET_MAX_FREQUENCE(void)
{

}

/*设置电机最大速度函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_SET_MAX_SPEED(void)
{

}

/*设置电机初始速度函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_SET_MIN_SPEED(void)
{

}

/*设置电机细分函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_SET_MOROT_SUB(void)
{

}

/*输入实际位移函数
 * 输入参数：
 * 输出参数： 单位 mm
 */
void FUNC_REAL_MOVE(void)
{

}

/*设置编码器方向函数
 * 输入参数：
 * 输出参数：   0 表示正向   1表示反向
 */
void FUNC_SET_Encoder_direction(void)
{

}

/*设置位移零点函数
 * 输入参数：
 * 输出参数：
 * 说明：	  将当前位置设置为零点
 */
void GET_SIT_ZERO(void)
{

}

/*设置小数点位数函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_SET_decimal_point(void)
{

}

/*写入校准界面密码函数
 * 输入参数：
 * 输出参数：
 */
void  FUNC_WRITE_PASSWORD_CAL(void)
{

}

/*修改校验密码函数
 * 输入参数：  地址，数据长度，数据内容
 * 输出参数：
 */
void FUNC_Amend_PASSWORD_CAL(void)
{

}

/*写入高级设置密码函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_WRITE_PASSWORD_ADVSET(void)
{

}

/*修改高级设置密码函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_Amend_PASSWORD_ADVSET(void)
{

}

/*恢复出厂设置函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_Factory_reset(void)
{

}

/*输入序列号函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_Serial_Number(void)
{

}

/*设置限制函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_SET_LIMIT_TIME(void)
{

}

/*设置厂商编号函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_SET_Vendor_number(void)
{

}

/*写入PID函数
 * 输入参数：
 * 输出参数：
 * 说明：将串口屏设置的PID参数发送给CMC
 */
void SCREEN_PIDWRITE(uint32_t addr)
{

}

/*输入温度调整函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_ADJ_TEMP(void)
{

}

/*温度校准函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_TEMP_CORRECTION(uint32_t ARRD)
{

}

/*记录菜单功能函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_RECORD(uint32_t ADDR)
{

}

/*版本信息界面操作函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_version(uint32_t addr)
{

}

/*主页面操作函数
 * 输入参数：
 * 输出参数：
 * 说明：触控屏主页面有八组数据需要进行上传，详见触控屏操作界面；
 */
void Menu_main_operation(void)
{
	static uint8_t i = 0;

	TransBUFF[2] = 0x05;	//字节长度；
	TransBUFF[3] = 0x82;	//写变量存储器指令；

	switch (i)
	{
	case 0:
		Transform_temp();
		break;
	case 1:
		FUNC_DIS_CUTTIME();
		break;
	case 2:
		FUNC_DIS_CUTNUM();
		break;
	case 3:
		FUNC_DIS_COUNTDOWN();
		break;
	case 4:
		FUNC_V_COUNT();
		break;
	case 5:
		SEND_HEIGHT();
		break;
	case 6:
		CAL_MFR();
		break;
	case 7:
		CAL_MVR();
		break;
	case 8:
		SEDN_RTC();
		break;
	case 9:
		SEND_DENSITY();
		break;
	case 10:
		SEND_Serial_Number();
		break;
	default:
		break;
	}
	i++;
	if(i == 11)
	{
		i = 0;
	}

	//OSTimeDly(2);
}

/*温度转换函数
 * 输入参数：
 * 输出参数：
 * 说明：将温度变量转换成转口屏幕需要的格式；
 * 		串口屏只接收整数格式，若要做成小数，需要在屏幕上设置小数点数量。
 * 		例如 显示12.8，触控屏变量设置一位小数，协议数据发送128 = 0x80;
 */
void Transform_temp(void)
{
	// uint32_t temp_32;
	
	// CPU_SR_ALLOC();

	// CPU_CRITICAL_ENTER();
	// temp_32 = (uint32_t)(temperature*10);
	// CPU_CRITICAL_EXIT();
	// TransBUFF[2] = 0x05;	//字节长度；
	// TransBUFF[3] = 0x82;	//写变量存储器指令；
	// TransBUFF[4] = 0x02;	//当前温度寄存器变量为0x0200;
	// TransBUFF[5] = 0x00;
	// TransBUFF[6] = 0xff & (temp_32 >> 8);
	// TransBUFF[7] = 0xff &  temp_32;

	// SCR_OP.TX_LEN = 8;

}

/*读取PID函数
 * 输入参数：
 * 输出参数：
 * 说明：将PID参数发送给串口屏
 */
void SCREEN_PIDREAD(void)
{

}

/*显示切割时间函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_DIS_CUTTIME(void)
{
	uint16_t temp_16;

	temp_16 = SCR_OP.CUTTIME;

	TransBUFF[4] = 0x02;	//当前切割时间寄存器变量为0x0200;
	TransBUFF[5] = 0x01;
	TransBUFF[6] = 0xff & (temp_16 >> 8);
	TransBUFF[7] = 0xff &  temp_16;

	SCR_OP.TX_LEN = 8;
}

/*显示切割次数函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_DIS_CUTNUM(void)
{
	uint8_t temp_8;

	temp_8 = SCR_OP.CUTNUM;

	TransBUFF[4] = 0x02;	//当前切割时间寄存器变量为0x0202;
	TransBUFF[5] = 0x02;
	TransBUFF[6] = 0xff & (temp_8 >> 8);
	TransBUFF[7] = 0xff &  temp_8;


	SCR_OP.TX_LEN = 8;
}

/*显示倒计时功能函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void FUNC_DIS_COUNTDOWN(void)
{
	uint16_t temp_16;

	if(SCR_OP.FLAG_COUNTDOWN == 1)
	{
		temp_16 = SCR_OP.TEMP_COUNTDOWN;

		TransBUFF[0] = 0xA5;
		TransBUFF[1] = 0X5A;

		TransBUFF[2] = 0x05;	//字节长度；
		TransBUFF[3] = 0x82;	//写变量存储器指令；

		TransBUFF[4] = 0x02;	//当前倒计时寄存器变量为0x0203;
		TransBUFF[5] = 0x03;
		TransBUFF[6] = 0xff & (temp_16 >> 8);
		TransBUFF[7] = 0xff &  temp_16;
	}
	else
	{
		TransBUFF[0] = 0xA5;
		TransBUFF[1] = 0X5A;

		TransBUFF[2] = 0x05;	//字节长度；
		TransBUFF[3] = 0x82;	//写变量存储器指令；

		TransBUFF[4] = 0x02;	//当前倒计时寄存器变量为0x0203;
		TransBUFF[5] = 0x03;
		TransBUFF[6] = 0;
		TransBUFF[7] = 0;
	}

	SCR_OP.TX_LEN = 8;
}

/*发送传感器参数函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void SEND_SENSOR_DATA(void)
{

}

/*发送体积计时函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_V_COUNT(void)
{
	float32_t temp_t;
	uint16_t TEMP_point;

	temp_t = SCR_OP.MVR_CUNTIME * 1.0/ 1000;  //   毫秒  转化成  秒

	switch (SCR_OP.DECIMAL_POINT)
	{
	case 3:
		TEMP_point = 1;
		break;
	case 2:
		TEMP_point = 10;
		break;
	case 1:
		TEMP_point = 100;
		break;
	case 0:
		TEMP_point = 1000;
		break;
	default:
		TEMP_point = 1;
		break;
	}
}

/*发送垂直位移函数
 * 输入参数：
 * 输出参数：
 * 说明：
 */
void SEND_HEIGHT(void)
{

}

/*MFR计算函数
 * 输入参数：		设定的切割时间 		物料称重		活塞移动距离
 * 输出参数：
 */
void CAL_MFR(void)
{

}

/*MVR计算函数
 * 输入参数：		设定的切割时间 		物料称重		活塞移动距离
 * 输出参数：
 */
void CAL_MVR(void)
{

}

/*发送温度校准函数
 * 输入参数：
 * 输出参数：
 */
void SEND_CORRECTION_DATA(void)
{
	
}

/*发送显示屏RTC时间
 * 输入参数：
 * 输出参数：
 */
void SEDN_RTC(void)
{

}

/*发送密度函数
 * 输入参数：
 * 输出参数：
 */
void SEND_DENSITY(void)
{
	TransBUFF[2] = 0x07;	//字节长度；
	TransBUFF[3] = 0x82;	//写变量存储器指令；

	TransBUFF[4] = 0x01;
	TransBUFF[5] = 0x04;		//对应的寄存器地址

	TransBUFF[6] = 0xff & (SCR_OP.DENSITY >> 24);
	TransBUFF[7] = 0xff & (SCR_OP.DENSITY >> 16);
	TransBUFF[8] = 0xff & (SCR_OP.DENSITY >> 8);
	TransBUFF[9] = 0xff & (SCR_OP.DENSITY);

	SCR_OP.TX_LEN = 10;
}

/*发送错误指令
 * 输入参数：
 * 输出参数：
 */
void SEND_ERROR(void)
{
	TransBUFF[2] = 0x05;	//字节长度；
	TransBUFF[3] = 0x82;	//写变量存储器指令；

	TransBUFF[4] = 0x05;
	TransBUFF[5] = 0x00;		//对应的寄存器地址

	TransBUFF[6] = 0;
	TransBUFF[7] = 0;
	SCR_OP.TX_LEN = 8;
}

/*设置界面发送函数函数
 * 输入参数：
 * 输出参数：
 */
void SEND_SET(void)
{

}

/*发送高级设置参数函数
 * 输入参数：
 * 输出参数：
 */
void SEND_ADVSET_DATA(void)
{

}

/*发送序列号函数
 * 输入参数：
 * 输出参数：
 */
void SEND_Serial_Number()
{
	AT24C512_sequenceRead(0x580,sizeof(SCR_OP.Serial_Number),&SCR_OP.Serial_Number);

	TransBUFF[2] = 0x07;	//字节长度；
	TransBUFF[3] = 0x82;	//写变量存储器指令；

	TransBUFF[4] = 0x03;
	TransBUFF[5] = 0x28;		//对应的寄存器地址

	TransBUFF[6] = 0xff & (SCR_OP.Serial_Number >> 24);
	TransBUFF[7] = 0xff & (SCR_OP.Serial_Number >> 16);
	TransBUFF[8] = 0xff & (SCR_OP.Serial_Number >> 8);
	TransBUFF[9] = 0xff & (SCR_OP.Serial_Number);

	SCR_OP.TX_LEN = 10;
}

/*发送记录数据函数
 * 输入参数：  addr  地址
 * 		    DATA  数据
 *			LEN 分为  8个字节长度  和  10个字节长度
 * 输出参数：
 */
void FUNC_SEND_RECORDDATA(uint32_t ADDR,uint32_t DATA,uint8_t LEN)
{
	uint32_t TEMP_ADDR0;
	uint32_t TEMP_ADDR1;
	static char *s;
	//UINT32 len = 8;
	memset(&TransBUFF, 0, sizeof(TransBUFF));

	TEMP_ADDR0 = (ADDR >> 8) & 0xFF;
	TEMP_ADDR1 = ADDR & 0xFF;

	TransBUFF[0] = 0xA5;	//字节长度；
	TransBUFF[1] = 0x5A;	//写变量存储器指令；

//	TransBUFF[2] = 0x07;	//字节长度；
	TransBUFF[2] = LEN - 3;	//字节长度；
	TransBUFF[3] = 0x82;	//写变量存储器指令；

	TransBUFF[4] = TEMP_ADDR0;
	TransBUFF[5] = TEMP_ADDR1;		//对应的寄存器地址

	if(LEN == 10)
	{
		TransBUFF[6] = 0xff & (DATA >> 24);
		TransBUFF[7] = 0xff & (DATA >> 16);
		TransBUFF[8] = 0xff & (DATA >> 8);
		TransBUFF[9] = 0xff & (DATA);
	}
	if(LEN == 8)
	{
		TransBUFF[6] = 0xff & (DATA >> 8);
		TransBUFF[7] = 0xff & (DATA);
	}

	s = TransBUFF;
    UART_SendData(SCREEN_UART_PORT, TransBUFF, strlen(TransBUFF), _MODE_BLOCK);
}

/*发送主页参数函数
 * 输入参数：
 * 输出参数：TRUE
 * 		FALSE
 */
void SEND_main_EEPDATA()
{
	FUNC_SEND_RECORDDATA(0x0100,SCR_OP.FAma_WEIHT,10);				//发送砝码重量
	FUNC_SEND_RECORDDATA(MATERIAL_WEIHT,PRINT_data.weight,10);			//发送物料称重
	FUNC_SEND_RECORDDATA(SET_TEMP,SCR_OP.TARGET_TEMP,10);				//发送设定目标温度
	FUNC_SEND_RECORDDATA(SET_WORKTIME,SCR_OP.SET_CUTTIME,10);			//发送设定切割时间
	FUNC_SEND_RECORDDATA(SET_WORKNUM,SCR_OP.SET_CUTNUM,10);				//发送设定切割次数


	FUNC_SEND_RECORDDATA(SET_LIMIT_TIME,SCR_OP.LIMIT_TIME,10);			//发送限制时间
	FUNC_SEND_RECORDDATA(SET_Vendor_number,SCR_OP.Vendor_number,10);	//发送厂商编号

	FUNC_SEND_RECORDDATA(Select_Material,SCR_OP.Material,8);			//发送材料类型
}

/*发送温度校准界面EEP数据函数
 * 输入参数：
 * 输出参数：
 */
void SEND_TEMPCORRECTION_EEPDATA()
{
	uint32_t TEMP_MIN;
	uint32_t TEMP_MAX;
	uint32_t TEMP_COMPENSATION;

	TEMP_MIN = (uint32_t)(SCR_OP.TEMP_COR_MIN*10);
	TEMP_MAX = (uint32_t)(SCR_OP.TEMP_COR_MAX*10);
	TEMP_COMPENSATION = (int32_t)(SCR_OP.TEMP_COR_COMPENSATION*10);

	FUNC_SEND_RECORDDATA(SET_TEMP_MIN,TEMP_MIN,10);						//发送温度范围最小值
	FUNC_SEND_RECORDDATA(SET_TEMP_MAX,TEMP_MAX,10);						//发送温度范围最大值
	FUNC_SEND_RECORDDATA(SET_TEMP_COMPENSATION,TEMP_COMPENSATION,10);	//发送温度补偿值
}

/*发送速度界面EEP数据函数
 * 输入参数：
 * 输出参数：
 */
void SEND_MENU_SPEED_EEPDATA()
{
	FUNC_SEND_RECORDDATA(SET_MAX_FREQUENCE,SCR_OP.FRQ_MAX,10);		//发送设定最大工作频率
	FUNC_SEND_RECORDDATA(SET_MAX_SPEED,SCR_OP.SpeedMax,10);			//发送设定最大速度
	FUNC_SEND_RECORDDATA(SET_MIN_SPEED,SCR_OP.SpeedInit,10);		//发送设定最小速度
	FUNC_SEND_RECORDDATA(SET_MOROT_SUB,SCR_OP.MOROT_SUB,10);		//发送电机细分
}

/*发送温度调整界面EEP数据函数
 * 输入参数：
 * 输出参数：
 */
void SEND_ADJ_TEMP_EEPDATA()
{
	FUNC_SEND_RECORDDATA(0x0210,SCR_OP.TEMP_ADJ[0] * 10,10);	//发送所有温度调整的值
	FUNC_SEND_RECORDDATA(0x0212,SCR_OP.TEMP_ADJ[1] * 10,10);
	FUNC_SEND_RECORDDATA(0x0214,SCR_OP.TEMP_ADJ[2] * 10,10);
	FUNC_SEND_RECORDDATA(0x0216,SCR_OP.TEMP_ADJ[3] * 10,10);
	FUNC_SEND_RECORDDATA(0x0218,SCR_OP.TEMP_ADJ[4] * 10,10);
	FUNC_SEND_RECORDDATA(0x021A,SCR_OP.TEMP_ADJ[5] * 10,10);
	FUNC_SEND_RECORDDATA(0x0220,SCR_OP.TEMP_ADJ[6] * 10,10);
	FUNC_SEND_RECORDDATA(0x0222,SCR_OP.TEMP_ADJ[7] * 10,10);
	FUNC_SEND_RECORDDATA(0x0224,SCR_OP.TEMP_ADJ[8] * 10,10);
	FUNC_SEND_RECORDDATA(0x0226,SCR_OP.TEMP_ADJ[9] * 10,10);
	FUNC_SEND_RECORDDATA(0x0228,SCR_OP.TEMP_ADJ[10] * 10,10);
	FUNC_SEND_RECORDDATA(0x022A,SCR_OP.TEMP_ADJ[11] * 10,10);

}

/*发送系统设置界面EEP数据函数
 * 输入参数：
 * 输出参数：
 */
void SEND_System_settings_EEPDATA()
{
		FUNC_SEND_RECORDDATA(TEMP_PROTECT,SCR_OP.FLAG_TEMPPROTECT,8);	//发送温度保护状态
		FUNC_SEND_RECORDDATA(0x300,SCR_OP.ELEC_DIRECTION == ELEC_reverse,8);	//发送正转反转取反状态
		FUNC_SEND_RECORDDATA(SET_MVR_MFR,SCR_OP.CAL_FLAG,8);			//发送是否使用MVR
		FUNC_SEND_RECORDDATA(SET_COUNTDOWN,SCR_OP.COUNTDOWN,8);			//发送计时时间
		FUNC_SEND_RECORDDATA(SET_STOP_MOVE,SCR_OP.STOP_MOVE,8);			//发送停止位移长度
		FUNC_SEND_RECORDDATA(SET_START_MOVE,SCR_OP.START_MOVE,8);		//发送开始位移长度
}

/*判断使用日期函数
 * 输入参数：
 * 输出参数：
 */
void Judge_date_of_service(void)
{

}

/*读取主页EEPROM函数
 * 输入参数：
 * 输出参数：TRUE
 * 		FALSE
 */
boolean_t READ_main_EEPDATA(void)
{
	uint16_t JUDGE = 0;

	if (JUDGE == 0)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
	
}

boolean_t READ_System_settings_EEPDATA(void)
{
	uint16_t JUDGE = 0;

	if (JUDGE == 0)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

/*读取温度校准界面EEP数据函数
 * 输入参数：
 * 输出参数：TRUE FALSE
 */
boolean_t READ_TEMPCORRECTION_EEPDATA(void)
{
	uint16_t JUDGE = 0;

	if (JUDGE == 0)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

/*读取温度调整EEPROM函数
 * 输入参数：
 * 输出参数：TRUE
 * 		FALSE
 */
boolean_t READ_ADJ_TEMP_EEPDATA(void)
{
	uint16_t JUDGE = 0;

	if (JUDGE == 0)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

/*读取速度界面EEP数据函数
 * 输入参数：
 * 输出参数：
 */
boolean_t READ_MENU_SPEED_EEPDATA(void)
{
	uint16_t JUDGE = 0;
	if(JUDGE == 0)
	{
		return  TRUE;
	}
	else
	{
		return  FALSE;
	}
}

/*读取温度校准EEPROM函数
 * 输入参数：
 * 输出参数：TRUE
 * 		FALSE
 */
boolean_t READ_Temperature_calibration_EEPDATA(void)
{
	uint16_t JUDGE = 0;
	if(JUDGE == 0)
	{
		return  TRUE;
	}
	else
	{
		return  FALSE;
	}
}

/*EEPROM数据处理函数
 * 输入参数：
 * 输出参数：	0 -> 中文
 * 			1 -> 英文
 */
void Judge_EEPROM_DATA()
{
	static uint8_t FLAG = 0;
	if(FLAG == 0)		//上电执行一次
	{
		JUDGE_NEW_EEPROM();
		while(!READ_main_EEPDATA());					//读取主界面存储的值
		while(!READ_System_settings_EEPDATA());			//读取系统设置界面存储的值
		while(!READ_TEMPCORRECTION_EEPDATA());			//读取温度校准界面存储的值
		while(!READ_ADJ_TEMP_EEPDATA());				//读取温度调整界面的值
		while(!READ_MENU_SPEED_EEPDATA());				//读取速度界面存储的值
		while(!READ_Temperature_calibration_EEPDATA());	//读取温度校准存储的值

		FLAG = 1;
	}
}
/*判断是不是新的EEPROM函数
 * 输入参数：
 * 输出参数：
 */
void JUDGE_NEW_EEPROM(void)
{

}

/*记录界面初始化函数
 * 输入参数：
 * 输出参数：
 */
void FUNC_RECORD_INIT(void)
{

}

void Uart1_IRQHandler(void)
{
	static uint8_t u8RxData;
	CPU_SR_ALLOC();

    CPU_CRITICAL_ENTER();
    OSIntEnter();
    CPU_CRITICAL_EXIT();
	if (Uart_GetStatus(M0P_UART1, UartRC))
	{
		Uart_ClrStatus(M0P_UART1, UartRC);
		u8RxData = Uart_ReceiveData(M0P_UART1);
		push_back(screen_uart_queue, VALUE(u8RxData));
	}
	
}