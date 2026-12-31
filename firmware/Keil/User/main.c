#include "stm32f10x.h"
#include "servo.h"

/*
 * 声控灯：STM32F103C8T6 + SU-03T(USART1) + SG90(TIM2_CH1 / PA0)
 *
 * 接线：
 *   PA9  (USART1_TX) -> 板 H1 的 RX -> SU-03T 的 B6 (UART1_RXD)
 *   PA10 (USART1_RX) <- 板 H1 的 TX <- SU-03T 的 B7 (UART1_TXD)
 *   PA0  (TIM2_CH1)  -> 板 U2 的 SIG -> 舵机信号线
 *
 * 动作：
 *   上电：停在初始位置（90 度），不动
 *   开灯(0x01)：向前打到 90+30 度 -> 回 90 度
 *   关灯(0x02)：向后打到 90-30 度 -> 回 90 度
 *   其它(0x03)：向前打到 90+60 度 -> 回 90 度（备用）
 */

#define SERVO_HOME   90     /* 初始位置（舵机中位） */
#define SERVO_SWING  45     /* 开关一次摆动的角度 */
#define SERVO_HOLD_MS 180   /* 打过去之后停多久再回 */

static void delay_ms(uint32_t ms)
{
	volatile uint32_t i;
	while (ms--)
	{
		for (i = 0; i < 7200; i++)
		{
		}
	}
}

static void USART1_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

	/* PA9 = USART1_TX */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* PA10 = USART1_RX */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	USART_StructInit(&USART_InitStructure);
	USART_InitStructure.USART_BaudRate = 9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
	USART_Init(USART1, &USART_InitStructure);

	/* 接收中断 */
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART1, ENABLE);
}

static void USART1_SendByte(uint8_t ch)
{
	USART_SendData(USART1, ch);
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

/* 串口中断只记命令号，动作放到主循环里做 */
static volatile uint8_t g_cmd = 0;

void USART1_IRQHandler(void)
{
	uint8_t ch;

	if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
	{
		ch = (uint8_t)USART_ReceiveData(USART1);

		if (ch == 0x01 || ch == '1')
		{
			g_cmd = 1;
			USART1_SendByte('A');
		}
		else if (ch == 0x02 || ch == '2')
		{
			g_cmd = 2;
			USART1_SendByte('B');
		}
		else if (ch == 0x03 || ch == '3')
		{
			g_cmd = 3;
			USART1_SendByte('C');
		}
	}
}

int main(void)
{
	Servo_Init();          /* 初始化时直接输出中位 90 度 */
	USART1_Config();

	while (1)
	{
		if (g_cmd == 1)
		{
			g_cmd = 0;
			Servo_SetAngle(SERVO_HOME - SERVO_SWING);   /* 开灯：向后打 */
			delay_ms(SERVO_HOLD_MS);
			Servo_SetAngle(SERVO_HOME);
		}
		else if (g_cmd == 2)
		{
			g_cmd = 0;
			Servo_SetAngle(SERVO_HOME + SERVO_SWING);   /* 关灯：向前打 */
			delay_ms(SERVO_HOLD_MS);
			Servo_SetAngle(SERVO_HOME);
		}
		else if (g_cmd == 3)
		{
			g_cmd = 0;
			Servo_SetAngle(SERVO_HOME + SERVO_SWING * 2);
			delay_ms(SERVO_HOLD_MS);
			Servo_SetAngle(SERVO_HOME);
		}
	}
}
