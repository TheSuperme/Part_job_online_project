#include "uart_app.h"
extern Buzzer_HandleTypeDef myBuzzer;   //----------extern 的是main.c中定义的myBuzzer句柄变量

uint8_t rfid_index = 0;
uint8_t saving_data[4];								//刷卡模块读取的ID
//uint8_t rfid_datas[4] = {0xC6,0x56,0xD3,0xD5};		//白卡ID号
uint8_t rfid_datas[4] = {0xf6,0x8a,0x32,0xc0};		//白卡ID号
// 字符串比较函数
// 参数:
//   str1: 第一个字符串指针
//   str2: 第二个字符串指针
//   len: 比较的最大长度
// 返回值:
//   如果前 len 个字符相同，返回 1；如果不同，返回 0。
uint8_t strings_compare(uint8_t *str1, uint8_t *str2, uint8_t len)
{
    for (int i = 0; i < len; i++)  // 遍历比较前 len 个字符
    {
        if (str1[i] != str2[i])  // 如果发现某个字符不同
        {
            return 0;  // 返回 0 表示字符串不同
        }
    }
    return 1;  // 如果循环结束，表示字符串完全相同，返回 1
}

uint8_t check_rfid()
{

	if(strings_compare(rfid_datas,saving_data,4) == 1)
	   return 1;

    return 0;
}


/*********************************************README**********************************************/  
#define IS_USE_DMA	(0)			//是否使用串口的DMA模式，0----不起用(超时解析)   1---启用（DMA+空闲中断+环形缓存区）


/***********定义环形缓冲区和接收缓冲区********/
#define BUUFER_SIZE 64
uint8_t usart_read_buffer[BUUFER_SIZE];
ringbuffer_t usart_rb;
uint8_t uart_rx_dma_buffer[128] = {0};
/*********************************************/
/*****************超时解析解析**************/
uint8_t uart_rx_buffer[128] = {0};//超时解析缓冲区
uint16_t uart_rx_index;//超时解析缓冲区索引
uint32_t uart_rx_ticks;//串口计时变量，用于超时解析
#define UART_TIMEOUT_MS 100  //定义最大超时解析时间
/*********************************************/

uint8_t temp = 0;
static void USART_Start_IT_Mode(void)
{
    HAL_UART_Receive_IT(&huart1, uart_rx_buffer, 1);
	HAL_UART_Receive_IT(&huart2, &temp, 1);
}

static void USART_Start_DMA_Mode(void)
{
    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_dma_buffer, sizeof(uart_rx_dma_buffer));
    __HAL_DMA_DISABLE_IT(&hdma_usart1_rx ,DMA_IT_HT);
}
//使用串口前请在main.c中初始化该函数，不然无法接收
void v_usart_startWorkInit(void)
{
#if IS_USE_DMA == 0
	USART_Start_IT_Mode();
#elif IS_USE_DMA == 1	
  USART_Start_DMA_Mode();
#endif
}
//串口函数万金油   
int my_printf(UART_HandleTypeDef *huart, const char *format, ...)
{
	char buffer[512];
	va_list arg;
	int len;
	// 初始化可变参数列表
	va_start(arg, format);
	len = vsnprintf(buffer, sizeof(buffer), format, arg);
	va_end(arg);
	HAL_UART_Transmit(huart, (uint8_t *)buffer, (uint16_t)len, 0xFF);
	return len;
}


#if IS_USE_DMA == 1
/**
 * @brief UART DMA接收完成回调函数
 *        将接收到的数据写入环形缓冲区，并清空DMA缓冲区
 * @param huart UART句柄
 * @param Size 接收到的数据大小
 * @retval None
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    //    printf("dma data:%s\r\n", uart_rx_dma_buffer);
    // 如果环形缓冲区未满
    if (!ringbuffer_is_full(&usart_rb))
    {
        // 将DMA缓冲区中的数据写入环形缓冲区
        ringbuffer_write(&usart_rb, uart_rx_dma_buffer, Size);
    }
    // 清空DMA缓冲区
    memset(uart_rx_dma_buffer, 0, sizeof(uart_rx_dma_buffer));
}

/**
 * @brief  处理UART接收缓冲区中的数据。
 *         如果在100ms内没有接收到新的数据，将清空缓冲区。
 * @param  None
 * @retval None
 */
void uart_proc(void)
{
    // 如果环形缓冲区为空，直接返回
    if (ringbuffer_is_empty(&usart_rb))
        return;

    // 从环形缓冲区读取数据到读取缓冲区
    ringbuffer_read(&usart_rb, usart_read_buffer, usart_rb.itemCount);

    // 打印读取缓冲区中的数据
    printf("ringbuffer data: %s\n", usart_read_buffer);

    // 清空读取缓冲区
    memset(usart_read_buffer, 0, sizeof(uint8_t) * BUUFER_SIZE);

}


#elif IS_USE_DMA == 0

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USART1)
	{
		uart_rx_ticks = uwTick;
		uart_rx_index++;
		HAL_UART_Receive_IT(&huart1, &uart_rx_buffer[uart_rx_index], 1);
	}else if(huart->Instance == USART2)
	{
		HAL_UART_Receive_IT(&huart2, &temp, 1);

		switch(rfid_index)
        {
            case 0:
                if(temp==0x04)rfid_index++;
            break;
            case 1:
                if(temp==0x0c)rfid_index++;
                else rfid_index=0;
            break;
            case 2:
                if(temp==0x02)rfid_index++;
                else rfid_index=0;
            break;
            case 3:	
                if(temp==0x30)rfid_index++;
                else rfid_index=0;
            break;
            case 4:
                if(temp==0x00)rfid_index++;
                else rfid_index=0;
            break;
            case 5:
                if(temp==0x04)rfid_index++;
                else rfid_index=0;
            break;
            case 6:
				
                if(temp==0x00)rfid_index++;
                else rfid_index=0;
            break;
            case 7:
                rfid_index++;
                saving_data[0] = temp;
            break;
            case 8:
                rfid_index++;
                saving_data[1] = temp;
            break;
            case 9:
                rfid_index++;
                saving_data[2] = temp;
            break;
            case 10:
                saving_data[3] = temp;
                rfid_index = 0;//方便下一次进入
		// --------- 核心逻辑：通知红外状态机 ---------
			if(check_rfid() == 1) // 1. 读到了合法的白卡
			{
				// 门正在等刷卡？把门的刷卡成功标志位置 1
				if (door_state == 1) {
					rfid_door_valid = 1; 
				}
				// 窗户正在等刷卡？把窗的刷卡成功标志位置 1
				if (window_state == 1) {
					rfid_window_valid = 1;
				}
				
				// 滴滴两声，提示刷卡成功
				Buzzer_BeepPattern(&myBuzzer, 100, 100, 2); 
			}
			else // 2. 读到了非法的黑卡
			{
				// 长鸣3秒报警
				Buzzer_Beep(&myBuzzer, 3000); 
			}
            break;
        }
	}
}




void uart_proc(void)
{
	// 如果接收索引为0，说明没有数据需要处理，直接返回
	if (uart_rx_index == 0)
		return;
	 // 2. 检查手表：当前时间 - 最后收货时间 > 规定的超时时间？
	if (uwTick - uart_rx_ticks > UART_TIMEOUT_MS) // 核心判断
	{
		my_printf(&huart1,"Receive data:%s\r\n",uart_rx_buffer);

		
		if(strcmp((const char*)uart_rx_buffer,"I Miss You\r\n") == 0)		//测试
		{
			
		}
		//校验帧头和帧尾   帧头 0x55[1位]   数据位[1位]  帧尾0xFF 0xFF 0xFF [3位]
		if((uart_rx_buffer[0] == 0x55) &&(uart_rx_buffer[2] == 0xFF) &&(uart_rx_buffer[3] == 0xFF) &&(uart_rx_buffer[4] == 0xFF))  
		{
			if(uart_rx_buffer[1] == 0x01)		//订单提交成功
			{
				Buzzer_BeepPattern(&myBuzzer, 100, 100, 2);
				
				if (!StepMotor_IsBusy())
				{
					StepMotor_RotateCircle(1, SPEED_NORMAL, STEP_MOTOR_DIR_FORWARD);
				}
				
				v_open_window();		//开窗
				
			}else if(uart_rx_buffer[1] == 0x02)
			{
				Buzzer_BeepPattern(&myBuzzer, 50, 50, 5);
				StepMotor_Stop();
				v_close_window();		//关窗
			}
		}
		// 清空接收缓冲区，将接收索引置零
		memset(uart_rx_buffer, 0, sizeof(uart_rx_buffer));
		uart_rx_index = 0;
		
		//将UART接收缓冲区指针重置为接收缓冲区的起始位置
		huart1.pRxBuffPtr = uart_rx_buffer;
	}
}

#endif






