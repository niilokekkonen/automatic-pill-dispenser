// Created by Jasper on 2.12.2026

#ifndef LORA_H
#define LORA_H

#include <ctype.h>
#include <string.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/uart.h"
#include "hardware/regs/uart.h"
#include "pico/util/queue.h"

#define QUEUE_SIZE 256
#define UART 1
#define TX_PIN 4


#define RX_PIN 5
#define SW0 9
#define BAUDRATE 9600
#define DEBOUNCE_MS 50
#define TIMEOUT_MS 500
#define TRIES 5
#define LINE_SIZE 128


typedef struct {
    queue_t tx;
    queue_t rx;
    uart_inst_t *uart;
    int irqn;
    irq_handler_t handler;
} uart_t;

void uart_irq_rx(uart_t *u);
void uart_irq_tx(uart_t *u);
void uart0_handler(void);
void uart1_handler(void);
static uart_t *uart_get_handle(int uart_nr);

void iuart_init(int uart_nr, int tx_pin, int rx_pin, int speed);
int iuart_read(int uart_nr, uint8_t *buffer, int size);
int iuart_write(int uart_nr, const uint8_t *buffer, int size);
int iuart_send(int uart_nr, const char *str);
void callback(uint gpio, uint32_t event);
void flush_uart(int uart_nr);
void send_cmd(const char *cmd);
int read_line(int uart_nr, char *answer, int size);
void strip_deveui(char *line);
int try_connect(void);
int read_version(void);
char *read_deveui(void);

int start_lora(void);

#endif