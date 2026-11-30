/* Host shim for ESP-IDF driver/uart.h: the types ovms_cellular.h names. */
#pragma once
#include <stddef.h>
typedef int uart_port_t;
typedef enum { UART_DATA, UART_BREAK, UART_BUFFER_FULL, UART_FIFO_OVF, UART_FRAME_ERR, UART_PARITY_ERR,
               UART_DATA_BREAK, UART_PATTERN_DET, UART_EVENT_MAX } uart_event_type_t;
typedef struct { uart_event_type_t type; size_t size; } uart_event_t;
