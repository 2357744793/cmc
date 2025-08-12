#ifndef UART_SCREEN_H_
#define UART_SCREEN_H_

#include "uart.h"

#define  MENU_CHANGE	0x0520	//菜单切换按键
#define  KEY_RUN		0x0510	//运行停止按键
#define  HEAT_STATE		0x0511	//温度控制按键
#define  CUT_WORK		0x0512	//切料功能按键
#define  KEY_PRINT		0x0513	//打印功能按键
#define  COUNT_TIME		0x0514	//计时功能按键
#define  SET_MVR_MFR    0x0308	//MVR或MFR转换按键
#define  FAMA_WEIHT     0x0100	//砝码称重
#define  MATERIAL_WEIHT	0x0102	//物料称重按键
#define  Melt_Density 	0x0104	//熔融密度
#define  SET_TEMP		0x0106	//设定温度按键
#define  ELEC_REVERSE	0x0300	//电机切割正转反转取反
#define  TEMP_PROTECT   0x0304	//温度保护按键
#define  SET_STOP_MOVE  0x0312	//停止位移参数按键
#define  SET_START_MOVE 0X0316  //开始计时位移参数

#define  SET_WORKNUM    0x010A	//设定切割次数按键
#define  SET_WORKTIME	0x0108	//设定切割时间
#define  SET_COUNTDOWN	0x0310	//设定倒计时时间
#define  Select_Material 0x0080	//材料选择

#define  SET_NUM_TEMPCAL 0x015C	//温度校准编号
#define  GET_NUM_TEMPCAL 0x015D	//温度校准取点
#define  TEMPCAL_CLEAR	 0X015E	//清空
#define  SET_TEMP_MIN	 0x0140	//设置最小值
#define  SET_TEMP_MAX	 0x0142 //设置最大值
#define  SET_TEMP_COMPENSATION	 0x0144  //设置温度补偿

#define  SET_REAL_MOVE	0x019C	//设定实际位移
#define  SET_Encoder_direction  0x019E	//设置编码器方向

#define  SET_MAX_FREQUENCE  0x0190	//设定最大工作频率
#define  SET_MAX_SPEED      0x0192	//设定最大速度
#define  SET_MIN_SPEED      0x0194	//设定最小速度
#define  SET_MOROT_SUB		0x0196	//设定电机细分

#define	 SIT_ZERO			0x0521	//位移归零按键

#define SET_decimal_point	0x0060	//设置小数点位数
#define WRITE_PASSWORD_CAL	0x0084	//写入校准界面密码
#define Amend_PASSWORD_CAL  0x0088	//修改校准密码
#define WRITE_PASSWORD_ADVSET 0x0086//写入高级设置密码
#define Amend_PASSWORD_ADVSET 0x008A//修改高级设置密码
#define Factory_reset		0x008C	//恢复出厂设置
#define SET_LIMIT_TIME		0x0322	//设置限制时间
#define	SET_Vendor_number	0x0324	//设置厂商编码
#define SET_Serial_Number	0x0328	//写入序列号

#define  MENU_MAIN				0x00
#define  MENU_SYSTEM			0x01
#define  MENU_PID				0x02
#define  MENU_TEMP_CORRECTION	0x03
#define  MENU_SPEED				0x04
#define  MENU_SENSOR			0x05
#define  MENU_TEMP_ADJ			0x06
#define  MENU_SETTIME			0x07
#define  MENU_RECORD			0x08
#define  MENU_version			0x09
#define  MENU_ADVSET			0x1E


#define  SET_LANGUAGE           0x0012	//设置语言地址
uint8_t ReceiveBuff[64];
uint8_t TransBUFF[64];
void Delay_EEP(uint16_t temp);

void UARTScreen_INIT(void);
void UARTScreen_DATA_INIT(void);
void UARTScreenTask(void * pdata);
void Screen_TX(void);
void Receive_data(void);
void HEAT_OPERATE(uint8_t data);
void FUNC_MATERIAL_WEIHT(void);
void FUNC_Melt_Density(void);
void Set_temperatue(uint8_t data0,uint8_t data1);

void SCREEN_PIDREAD(void);
void SCREEN_PIDWRITE(uint32_t addr);
void Menu_main_operation(void);
void Transform_temp(void);
void FUNC_ELEC_REVERSE(void);
void FUNC_SET_WORKTIME(void);
void FUNC_Select_Material(void);
void FUNC_SET_WORKNUM(void);
void FUNC_KEY_RUN(void);
void FUNC_DIS_CUTTIME(void);
void FUNC_DIS_CUTNUM(void);
void FUNC_SET_COUNTDOWN(void);
void FUNC_COUNTDOWN(void);
void FUNC_DIS_COUNTDOWN(void);
void FUNC_TEMP_PROTECT(void);

void FUNC_SET_MAX_FREQUENCE(void);
void FUNC_SET_MAX_SPEED(void);
void FUNC_SET_MIN_SPEED(void);
void FUNC_SET_MOROT_SUB(void);


void SEND_SENSOR_DATA(void);
void SEND_HEIGHT(void);
void GET_SIT_ZERO(void);


void SCR_SET_RTC(void);
uint32_t SCR_GET_RTC(void);

float32_t GET_HEIGHT(int32_t temp);

void  CAL_MFR(void);
void  CAL_MVR(void);
void FUNC_V_COUNT(void);


void FUNC_SET_MVR_MFR(void);
void FUNC_SET_STOP_MOVE(void);
void FUNC_SET_START_MOVE(void);
void FUNC_REAL_MOVE(void);
void FUNC_SET_Encoder_direction(void);

void SEND_COE_MOVE(void);
void SEND_CORRECTION_DATA(void);
void SEND_AD_DATA(void);
void FUNC_KEY_PRINT(void);
void FUNC_FAMA_WEIHT(void);

void SEND_DENSITY(void);
void SET_SCR_RTC(void);
void SEDN_RTC(void);

void SEND_ERROR(void);
void SEND_GET_ADDATA(void);
void FUNC_NUM_TEMPCAL(void);
void FUNC_SET_ACTTEMP(void);
void FUNC_ADJ_TEMP(void);

void FUNC_SET_decimal_point(void);
void SEND_SET(void);
void Send_decimal_point(void);


void FUNC_WRITE_PASSWORD_CAL(void);
void SEND_PASSCOMMAND(uint8_t ADDR,uint32_t len,uint8_t DATA);
void FUNC_Amend_PASSWORD_CAL(void);
void FUNC_WRITE_PASSWORD_ADVSET(void);
void FUNC_Factory_reset(void);
void FUNC_Amend_PASSWORD_ADVSET(void);

void SEND_ADVSET_DATA(void);
void Send_SERVIVE_TIME(void);
uint16_t CAL_DATE(uint8_t Month);
void SEND_LIMIT_TIME(void);
void SEND_Vendor_number(void);
void FUNC_SET_LIMIT_TIME(void);
void FUNC_SET_Vendor_number(void);

void FUNC_TEMP_CORRECTION(uint32_t ARRD);
void FUNC_TEMP_COR_GET_ADDATA(void);
void FUNC_TEMP_COR_NUM(void);
void FUNC_TEMP_COR_change_WORDCOLOR(uint8_t LINE,uint8_t COLOR);
void FUNC_TEMP_COR_GETPOINT(void);
void FUNC_TEMPCAL_CLEAR(void);
void SEND_TEMP_COR_ADDATA(uint16_t ADDR,uint32_t DATA);
void FUNC_TEMP_COR_GETTEMP(void);
void  SEND_TEMP_COR_DATA(void);

void FUNC_RECORD(uint32_t ADDR);
void FUNC_RECORD_SELECT(void);
void FUNC_RECORD_change_WORDCOLOR(uint8_t LINE,uint8_t COLOR);
void FUNC_SEND_Describe_COLOR(uint32_t ADDR,uint32_t DATA);
void FUNC_RECORD_MOVE(void);
void FUNC_RECORD_INIT(void);
void FUNC_SEND_RECORDDATA(uint32_t ADDR,uint32_t DATA,uint8_t LEN);
void RECORD_SEND_LINEDATA(uint8_t LINE);
void RECORD_TRANSDATA(uint8_t LINE);
void RECORD_CLEARDATA(uint8_t LINE);
void RECORD_CLEARALL(void);
void FUNC_RECORD_DELETE(void);

void FUNC_version(uint32_t addr);
void FUNC_Registration_Code1(void);
void FUNC_Registration_Code2(void);
void FUNC_Activation_Code(void);
void FUNC_Serial_Number(void);
void Judge_date_of_service(void);
void SEND_Serial_Number(void);
void  KEY_RUN_OP(void);

boolean_t READ_main_EEPDATA(void);
boolean_t READ_System_settings_EEPDATA(void);
void SEND_main_EEPDATA(void);
void SEND_System_settings_EEPDATA(void);
void SEND_ADJ_TEMP_EEPDATA(void);
boolean_t READ_TEMPCORRECTION_EEPDATA(void);
void SEND_TEMPCORRECTION_EEPDATA(void);
boolean_t READ_MENU_SPEED_EEPDATA(void);
void SEND_MENU_SPEED_EEPDATA(void);
boolean_t READ_Temperature_calibration_EEPDATA(void);

void FUNC_SET_TEMP_MIN(void);
void FUNC_SET_TEMP_MAX(void);
void FUNC_SET_TEMP_COMPENSATION(void);
void FUNC_SET_LANGUAGE(void);

void Judge_EEPROM_DATA(void);
void JUDGE_NEW_EEPROM(void);
boolean_t WRITE_Default_EEPparameters(void);
void Default_AD_Calibration_parameters(void);

void Kick_ExternalWatchDog(void);

uint16_t CRC16(uint8_t * pMsg, uint16_t Len);
typedef struct
{
	uint8_t RUNNING_STATUS;	//运行状态
	uint8_t Heating_STATE;	//加热状态
	uint16_t TARGET_TEMP;		//目标温度
	uint16_t LAST_TARGET_TEMP;//上一次目标温度
	uint16_t ACTUAL_TEMP;		//显示的实际温度
	uint32_t AD_DATA;			//显示AD值
	uint8_t MENU_NUM;			//当前菜单号
	uint8_t TX_NUM[6];
	uint32_t ELEC_DIRECTION;	//电机切切割方向
	uint8_t SET_ELEC;
	uint8_t SET_CUTNUM;		//设定切割次数
	uint8_t SET_CUTTIME;		//设定切割时间
	uint8_t Language;			//语言
	uint8_t Material;			//材料

	uint8_t CUTNUM;			//切割次数
	uint16_t CUTTIME;			//切割时间		单位S

	uint16_t COUNTDOWN;		//倒计时时间
	uint16_t TEMP_COUNTDOWN;	//临时倒计时变量
	uint8_t  FLAG_COUNTDOWN;	//计时功能启动标志

	uint8_t FLAG_TEMPPROTECT;	//温度保护标志位
	uint16_t PROTECT_TEMP;	//温度保护值（最大温度）
	uint8_t NUM_TEMPCAL;		//温度校准编号
	uint8_t FLAG_GET_TEMPCAL;	//温度校准取点标志位
	uint32_t 	TEMPCAL_AD[12];		//温度校准的AD值
	float32_t TEMPCAL_TEMP[12];	//温度校准的实际温度值

	float32_t TEMP_ADJ[12];		//温度调整
    
	float32_t TEMP_COR_MIN;			//温度校准界面最小值
	float32_t TEMP_COR_MAX;			//温度校准界面最大值
	float32_t TEMP_COR_COMPENSATION;	//温度校准界面补偿值
    
	uint32_t FRQ_MAX;				//电机最大输出频率
	uint32_t SpeedInit;			//电机初始速度
	uint32_t SpeedMax;			//电机最大速度
	uint32_t MOROT_SUB;			//电机细分

	float32_t INIT_HEIGHT;			//初始垂直位移
	float32_t DISTANCE_HEIGHT;		//垂直位移	单位mm
	float32_t DISTANCE_ZERO;		//零点位置

	int32_t   FAma_WEIHT;		//砝码重量
	float32_t  Material_WEIHT;		//物料重量

	uint32_t  COUNT_V;	//体积计时参数
	uint32_t  MFR;		//熔融质量流动速率
	uint32_t  MVR;		//熔融体积流动速率
	uint16_t  MVR_CUNTIME;//MVR切割时间
	uint8_t	CAL_FLAG;	//计算方法标志位	0代表MFR		1代表MVR

	uint8_t  STOP_MOVE;		//停止位移参数
	uint8_t  START_MOVE;		//开始位移参数
	float32_t REAL_MOVE;		//实际位移
	float32_t COE_MOVE;		//位移系数
	int32_t  INIT_MOVE;		//初始位移数据记录
	uint8_t  FLAG_MVRSTOP;	//MVR停止位移标志
	uint8_t  FLAG_MVRCAL;		//计算标志
	uint8_t  FLAG_Encoder_direction;		//编码器方向标志

	uint8_t  PRINT_FLAG;		//打印标志

	uint32_t DENSITY;			//密度

	uint8_t TX_LEN;			//数据发送长度

	uint8_t DECIMAL_POINT;		//小数点位数

	uint32_t PASSWORD_CAL;		//校准界面密码
	uint32_t PASSWORD_ADVSET;		//高级设置界面密码

	uint16_t Init_Year;		//初始时间
	uint8_t  Init_Month;
	uint8_t  Init_Date;
	uint16_t Service_time;	//服务时间
	uint32_t LIMIT_TIME;		//限制时间
	uint32_t Vendor_number;	//厂商编号
	uint32_t Registration_Code[2];	//注册码
	uint32_t Activation_Code;		//激活码
	uint32_t Serial_Number;		//序列号


	uint16_t TEMP_COR_NUM;		//温度校准编号
	uint16_t TEMP_COR_NUM_LAST;	//上一次温度校准编号
	uint32_t TEMP_COR_ADDATA[13];		//温度校准AD数据
	float32_t TEMP_COR_TEMPDATA[13];  //温度校准温度数据
	uint8_t  TEMP_COR_FLAG;		//温度校准模式标志位

	uint8_t   RECORD_LINENUMLASTL;//记录上一次选择的行数
	uint8_t	RECORD_LINENUM;		//记录界面的当前选择行数
	uint8_t	RECORD_DATALINENUM;	//记录界面   数据行数
	uint8_t   RECORD_DELETELINE;	//记录界面删除行

	uint8_t   FLAG_Registration;	//注册标志位
	uint8_t   FLAG_Activation;	//激活标志
	uint8_t   FLAG_past_due;		//过期标志

	uint8_t   EEPROMFLAG_MAIN;

}Screen_Operate,*pScreen_Operate;

Screen_Operate SCR_OP;



typedef struct
{
	uint32_t weight;
	uint32_t FAma_WEIHT;

	uint32_t TARGET_TEMP;

	uint32_t MFRTEST_TIME;

	uint32_t MVR_CUNTIME;

	uint32_t SUM_MOVE;

	uint8_t  RECORD_NUM;		    //记录编号
	uint32_t RECORD_WEIGHT[11];		//记录重量
	uint32_t RECORD_MFR[11];			//记录MFR
	uint32_t RECORD_TIME[11];			//记录时间
	uint32_t RECORD_MVR[11];			//记录MVR
	uint32_t RECORD_Density[11];		//记录密度

}PRINT_DATA,*pPRINT_DATA;

PRINT_DATA PRINT_data;

#define ELEC_reverse	(uint32_t)0x04040404

#endif /* UART_SCREEN_H_ */