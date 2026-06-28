#include "mcp_myspi.h"
#include "delay.h"
#include "main.h"
#include "spi.h"

void ADS131A0X_WaitDRDY(void);
void ADS131A0X_DelaySCLK(void);

void ADS131A0X_soft_spi(void)
{
	ADS131A04_CS_H;
	ADS131A04_SCLK_L;/* SPI总线空闲时，钟线是低电平 */
	//ADS131A04_REST_H;
}

void ADS131A0X_DelaySCLK(void)
{
	uint16_t i;
	for (i = 0; i < 3; i++)
		;
}

uint8_t ADS131A0X_SendRecive_8Bit(uint8_t _data)
{
	uint32_t tx_word = ((uint32_t)_data) << 24;
	uint32_t rx_word = 0;

	/* 步骤1：保留原函数名不变，但底层已经切换为硬件 SPI2 单次 32bit 传输。 */
	/* 步骤2：把 8bit 数据放到最高字节，这样线上时序仍然等价于“先发当前字节，再补 0”。 */
	/* 步骤3：只取返回数据的最高字节，维持旧接口“发 1 字节、收 1 字节”的调用习惯。 */
	if (HAL_SPI_TransmitReceive(&hspi2, (uint8_t *)&tx_word, (uint8_t *)&rx_word, 1, 30) != HAL_OK)
	{
		return 0;
	}

	return (uint8_t)((rx_word >> 24) & 0xFFU);
}
