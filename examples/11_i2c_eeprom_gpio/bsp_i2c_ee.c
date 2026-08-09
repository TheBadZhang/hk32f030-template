/**
  ******************************************************************************
  * @file    bsp_i2c_ee.c
  * @author  HK32F030M_SDK
  * @brief   GPIO 模拟 I2C 读写 EEPROM(AT24C02) 应用函数 BSP
  * @note    根据官方例程 "11 GPIO模拟I2C读写EEPROM-AT24C02" 移植
  ******************************************************************************
  */

#include "bsp_i2c_ee.h"
#include "bsp_i2c_gpio.h"

uint16_t sEEDataNum;

/**
  * @brief  向 EEPROM 写入一个字节
  */
int8_t EEPROM_WriteByte(uint16_t Addr, uint8_t dataValue)
{
  Sf_I2C_Start();

  Sf_I2C_SendOneByte(EEPROM_DEV_ADDR | EEPROM_WR);  /* send device address */
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;                                 /* receive ack failed */
  }

#if (0x08 == EEPROM_WORD_ADDR_SIZE)                  /* send eeprom memory address */
  Sf_I2C_SendOneByte((uint8_t)(Addr & 0x00FF));
#else
  Sf_I2C_SendOneByte((uint8_t)(Addr >> 8));
  Sf_I2C_SendOneByte((uint8_t)(Addr & 0x00FF));
#endif
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }

  Sf_I2C_SendOneByte(dataValue);
  Sf_I2C_Stop();
  return sEE_OK;
}

/**
  * @brief  从 EEPROM 读取一个字节
  */
int8_t EEPROM_ReadByte(uint8_t Addr, uint8_t* byteData)
{
  Sf_I2C_Start();

  Sf_I2C_SendOneByte(EEPROM_DEV_ADDR | EEPROM_WR);   /* send device address */
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }

#if (0x08 == EEPROM_WORD_ADDR_SIZE)                  /* send memory address */
  Sf_I2C_SendOneByte((uint8_t)(Addr & 0x00FF));
#else
  Sf_I2C_SendOneByte((uint8_t)(Addr >> 8));
  Sf_I2C_SendOneByte((uint8_t)(Addr & 0x00FF));
#endif
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }

  Sf_I2C_Start();

  Sf_I2C_SendOneByte(EEPROM_DEV_ADDR | EEPROM_RD);   /* send device address again */

  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }

  *byteData = Sf_I2C_ReceiveOneByte(0);
  Sf_I2C_Stop();
  return sEE_OK;
}

/**
  * @brief  Reads a block of data from the EEPROM.
  * @param  pBuffer: pointer to the buffer that receives the data read from the EEPROM.
  * @param  ReadAddr: EEPROM's internal address to start reading from.
  * @param  NumByteToRead: pointer to the variable holding number of bytes to be read.
  * @retval sEE_OK if operation is correctly performed, else sEE_FAIL
  */
uint32_t sEE_ReadBuffer(uint8_t* pBuffer, uint16_t ReadAddr, uint16_t* NumByteToRead)
{
  uint32_t NumbOfSingle = 0, Count = 0, DataNum = 0;

  /* Get number of reload cycles */
  Count = (*NumByteToRead) / 255;
  NumbOfSingle = (*NumByteToRead) % 255;

  /* Configure slave address, nbytes, reload and generate start */
  Sf_I2C_Start();
  Sf_I2C_SendOneByte((EEPROM_DEV_ADDR | EEPROM_WR) + ((ReadAddr / 256) << 1));
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }
  Sf_I2C_SendOneByte(ReadAddr % 256);
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }
  Sf_I2C_Start();
  Sf_I2C_SendOneByte(EEPROM_DEV_ADDR | EEPROM_RD);
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }

  /* If number of Reload cycles is not equal to 0 */
  while (Count != 0)
  {
    /* Update local variable */
    DataNum = 0;

    /* Wait until all data are received */
    while (DataNum != 255)
    {
      /* Read data from SDA */
      pBuffer[DataNum] = Sf_I2C_ReceiveOneByte(1);

      /* Update number of received data */
      DataNum++;
      (*NumByteToRead)--;
    }
    /* Update Pointer of received buffer */
    pBuffer += DataNum;

    /* update number of reload cycle */
    Count--;
  }

  /* If number of single data is not equal to 0 */
  if (NumbOfSingle != 0)
  {
    /* Reset local variable */
    DataNum = 0;

    /* Wait until all data are received */
    while (DataNum != NumbOfSingle)
    {
      /* Read data from SDA */
      pBuffer[DataNum] = Sf_I2C_ReceiveOneByte(1);

      /* Update number of received data */
      DataNum++;
      (*NumByteToRead)--;
    }
  }
  else
  {
    /* Reset local variable */
    DataNum = 0;

    /* Wait until all data are received */
    while (DataNum != NumbOfSingle)
    {
      /* Read data from SDA */
      pBuffer[DataNum] = Sf_I2C_ReceiveOneByte(1);

      /* Update number of received data */
      DataNum++;
      (*NumByteToRead)--;
    }
  }
  Sf_I2C_Nack();
  Sf_I2C_Stop();  /* 产生一个停止条件 */

  return sEE_OK;
}

/**
  * @brief  Writes more than one byte to the EEPROM with a single WRITE cycle.
  * @param  pBuffer: pointer to the buffer containing the data to be written to the EEPROM.
  * @param  WriteAddr: EEPROM's internal address to write to.
  * @param  NumByteToWrite: pointer to the variable holding number of bytes to be written.
  * @retval sEE_OK if operation is correctly performed, else sEE_FAIL
  */
uint32_t sEE_WritePage(uint8_t* pBuffer, uint16_t WriteAddr, uint8_t* NumByteToWrite)
{
  uint32_t DataNum = 0;

  /* Configure slave address, nbytes, reload and generate start */
  Sf_I2C_Start();

  /* Send memory address */
  Sf_I2C_SendOneByte(0xA0 + ((WriteAddr / 256) << 1));  /* 发送器件地址 0xA0，写数据 */
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }
  Sf_I2C_SendOneByte(WriteAddr % 256);                   /* 发送低地址 */
  if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
  {
    Sf_I2C_Stop();
    return sEE_FAIL;
  }

  while (DataNum != (*NumByteToWrite))
  {
    Sf_I2C_SendOneByte((uint8_t)(pBuffer[DataNum]));     /* 发送字节 */
    if (Sf_I2C_GetAck() != Sf_I2C_ACK_OK)
    {
      Sf_I2C_Stop();
      return 0;
    }
    /* Update number of transmitted data */
    DataNum++;
  }

  Sf_I2C_Stop();
  /* delay about 1ms after one page written */
  Sf_I2C_Delay(255); Sf_I2C_Delay(255); Sf_I2C_Delay(255); Sf_I2C_Delay(255);
  Sf_I2C_Delay(255); Sf_I2C_Delay(255); Sf_I2C_Delay(255); Sf_I2C_Delay(255);

  return sEE_OK;
}

/**
  * @brief  Writes buffer of data to the I2C EEPROM.
  * @param  pBuffer: pointer to the buffer containing the data to be written to the EEPROM.
  * @param  WriteAddr: EEPROM's internal address to write to.
  * @param  NumByteToWrite: number of bytes to write to the EEPROM.
  * @retval None
  */
void sEE_WriteBuffer(uint8_t* pBuffer, uint16_t WriteAddr, uint16_t NumByteToWrite)
{
  uint16_t NumOfPage = 0, NumOfSingle = 0, count = 0;
  uint16_t Addr = 0;

  Addr = WriteAddr % EEPROM_PAGE_SIZE;
  count = EEPROM_PAGE_SIZE - Addr;
  NumOfPage = NumByteToWrite / EEPROM_PAGE_SIZE;
  NumOfSingle = NumByteToWrite % EEPROM_PAGE_SIZE;

  /* If WriteAddr is EEPROM_PAGE_SIZE aligned */
  if (Addr == 0)
  {
    /* If NumByteToWrite < EEPROM_PAGE_SIZE */
    if (NumOfPage == 0)
    {
      sEEDataNum = NumOfSingle;
      sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
    }
    /* If NumByteToWrite > EEPROM_PAGE_SIZE */
    else
    {
      while (NumOfPage--)
      {
        sEEDataNum = EEPROM_PAGE_SIZE;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
        WriteAddr += EEPROM_PAGE_SIZE;
        pBuffer += EEPROM_PAGE_SIZE;
      }

      if (NumOfSingle != 0)
      {
        sEEDataNum = NumOfSingle;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
      }
    }
  }
  /* If WriteAddr is not EEPROM_PAGE_SIZE aligned */
  else
  {
    /* If NumByteToWrite < EEPROM_PAGE_SIZE */
    if (NumOfPage == 0)
    {
      /* If the number of data to be written is more than the remaining space in the current page: */
      if (NumByteToWrite > count)
      {
        sEEDataNum = count;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));

        sEEDataNum = (NumByteToWrite - count);
        sEE_WritePage((uint8_t*)(pBuffer + count), (WriteAddr + count), (uint8_t*)(&sEEDataNum));
      }
      else
      {
        sEEDataNum = NumOfSingle;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
      }
    }
    /* If NumByteToWrite > EEPROM_PAGE_SIZE */
    else
    {
      NumByteToWrite -= count;
      NumOfPage = NumByteToWrite / EEPROM_PAGE_SIZE;
      NumOfSingle = NumByteToWrite % EEPROM_PAGE_SIZE;

      if (count != 0)
      {
        sEEDataNum = count;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
        WriteAddr += count;
        pBuffer += count;
      }

      while (NumOfPage--)
      {
        sEEDataNum = EEPROM_PAGE_SIZE;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
        WriteAddr += EEPROM_PAGE_SIZE;
        pBuffer += EEPROM_PAGE_SIZE;
      }
      if (NumOfSingle != 0)
      {
        sEEDataNum = NumOfSingle;
        sEE_WritePage(pBuffer, WriteAddr, (uint8_t*)(&sEEDataNum));
      }
    }
  }
}
