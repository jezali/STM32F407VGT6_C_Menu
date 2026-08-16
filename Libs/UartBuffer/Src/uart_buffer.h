#ifndef _UART_BUFFER_H_
#define _UART_BUFFER_H_

#include "main.h"

typedef enum
{
    UART_CircularBuffer_Result_Ok,
    UART_CircularBuffer_Result_NoSpace,
    UART_CircularBuffer_Result_NoAvailable
} UART_CircularBuffer_Result;

typedef struct
{
    UART_HandleTypeDef *HUART;
    uint8_t *Buffer;
    int16_t WPos;
    int16_t RPos;
    int16_t Size;
    int16_t PendingBytes;
    uint8_t Overflow;
    uint8_t InReceive;
    uint8_t InTransmit;
} UART_CircularBuffer;

void UART_CircularBuffer_init(UART_CircularBuffer *buf,
                              UART_HandleTypeDef *huart,
                              uint8_t *dataBuf,
                              int16_t size);

int16_t UART_CircularBuffer_available(UART_CircularBuffer *buf);
int16_t UART_CircularBuffer_findByte(UART_CircularBuffer *buf, uint8_t val);

UART_CircularBuffer_Result UART_CircularBuffer_readBytes(
    UART_CircularBuffer *buf,
    uint8_t *data,
    uint32_t len);

void UART_CircularBuffer_receive(UART_CircularBuffer *buf);
void UART_CircularBuffer_handleRx(UART_CircularBuffer *buf);

#endif
