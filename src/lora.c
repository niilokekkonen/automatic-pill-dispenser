// Created by Jasper

#include "lora.h"
#include <ctype.h>
#include <string.h>
#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/uart.h"
#include "hardware/regs/uart.h"
#include "pico/util/queue.h"
#include "secrets.h"

#define QUEUE_SIZE 256
#define UART 1
#define TX_PIN 4
#define RX_PIN 5
#define BAUDRATE 9600
#define LOCAL_TIMEOUT_MS 500
#define COMMS_TIMEOUT_MS 25000
#define TRIES 5
#define LINE_SIZE 128
#define SEND_DELAY_MS 1000

typedef struct {
    queue_t tx;
    queue_t rx;
    uart_inst_t *uart;
    int irqn;
    irq_handler_t handler;
} uart_t;

static void uart0_handler(void);
static void uart1_handler(void);
static void uart_irq_rx(uart_t *u);
static void uart_irq_tx(uart_t *u);

static bool lora_joined = false;

static uart_t u0 = {.uart = uart0, .irqn = UART0_IRQ, .handler = uart0_handler};
static uart_t u1 = {.uart = uart1, .irqn = UART1_IRQ, .handler = uart1_handler};

static void uart0_handler(void)
{
    uart_irq_rx(&u0);
    uart_irq_tx(&u0);
}

static void uart1_handler(void)
{
    uart_irq_rx(&u1);
    uart_irq_tx(&u1);
}

static void uart_irq_rx(uart_t* u)
{
    while (uart_is_readable(u->uart))
    {
        uint8_t c = (uint8_t)uart_getc(u->uart);
        queue_try_add(&u->rx, &c);
    }
}

static void uart_irq_tx(uart_t* u)
{
    uint8_t c;
    while (uart_is_writable(u->uart) && queue_try_remove(&u->tx, &c))
    {
        uart_get_hw(u->uart)->dr = c;
    }
    if (queue_is_empty(&u->tx))
    {
        uart_set_irq_enables(u->uart, true, false);
    }
}

static uart_t* uart_get_handle(int uart_nr)
{
    if (uart_nr == 0)
    {
        return &u0;
    }
    return &u1;
}

static void iuart_init(int uart_nr, int tx_pin, int rx_pin, int speed)
{
    uart_t* u = uart_get_handle(uart_nr);

    uart_init(u->uart, speed);
    gpio_set_function(tx_pin, GPIO_FUNC_UART);
    gpio_set_function(rx_pin, GPIO_FUNC_UART);

    queue_init(&u->tx, sizeof(uint8_t), QUEUE_SIZE);
    queue_init(&u->rx, sizeof(uint8_t), QUEUE_SIZE);

    irq_set_exclusive_handler(u->irqn, u->handler);
    irq_set_enabled(u->irqn, true);
    uart_set_irq_enables(u->uart, true, false);
}

static int iuart_read(int uart_nr, uint8_t* buffer, int size)
{
    int count = 0;
    uart_t* u = uart_get_handle(uart_nr);
    while (count < size && queue_try_remove(&u->rx, buffer))
    {
        buffer++;
        count++;
    }
    return count;
}

static int iuart_write(int uart_nr, const uint8_t* buffer, int size)
{
    int count = 0;
    uart_t* u = uart_get_handle(uart_nr);

    while (count < size && queue_try_add(&u->tx, buffer))
    {
        buffer++;
        count++;
    }

    irq_set_enabled(u->irqn, false);

    if (!(uart_get_hw(u->uart)->imsc & (1 << UART_UARTIMSC_TXIM_LSB)))
    {
        uart_set_irq_enables(u->uart, true, true);
        uart_irq_tx(u);
    }

    irq_set_enabled(u->irqn, true);
    return count;
}

static int iuart_send(int uart_nr, const char* str)
{
    return iuart_write(uart_nr, (const uint8_t*)str, (int)strlen(str));
}

static void flush_uart(int uart_nr)
{
    uint8_t c;
    while (iuart_read(uart_nr, &c, 1) == 1)
    {
    }
}

static void send_cmd(const char* cmd)
{
    flush_uart(UART);
    iuart_send(UART, cmd);
    iuart_send(UART, "\r\n");
}

static int read_line_until(int uart_nr, char* answer, int size, absolute_time_t deadline)
{
    int i = 0;
    uint8_t raw;

    while (absolute_time_diff_us(get_absolute_time(), deadline) > 0)
    {
        if (iuart_read(uart_nr, &raw, 1) == 1)
        {
            if (raw == '\n')
            {
                if (i == 0)
                {
                    continue;
                }
                answer[i] = '\0';
                return 1;
            }
            if (raw != '\r' && i < size - 1)
            {
                answer[i++] = (char)raw;
            }
        }
    }

    answer[i] = '\0';
    return 0;
}

static bool send_cmd_expect(const char* cmd, const char* expected, char* answer, int size, int timeout_ms)
{
    send_cmd(cmd);
    absolute_time_t deadline = delayed_by_ms(get_absolute_time(), timeout_ms);

    while (absolute_time_diff_us(get_absolute_time(), deadline) > 0)
    {
        if (read_line_until(UART, answer, size, deadline) == 1)
        {
            if (strstr(answer, "ERROR") != NULL)
            {
                return false;
            }
            if (strstr(answer, expected) != NULL)
            {
                return true;
            }
        }
    }
    return false;
}


static bool wait_for_join(int timeout_ms)
{
    char line[LINE_SIZE] = {0};
    absolute_time_t deadline = delayed_by_ms(get_absolute_time(), timeout_ms);
    bool joined = false;
    bool failed = false;

    printf("ATTEMPTING JOIN...\n");

    while (absolute_time_diff_us(get_absolute_time(), deadline) > 0)
    {
        if (read_line_until(UART, line, sizeof(line), deadline) == 1)
        {
            printf("JOIN: %s\n", line);

            if (strstr(line, "+JOIN: Joined already") != NULL)
            {
                return true;
            }
            if (strstr(line, "+JOIN: Network joined") != NULL)
            {
                joined = true;
            }
            else if (strstr(line, "Failed") != NULL || strstr(line, "failed") != NULL)
            {
                failed = true;
            }
            else if (strstr(line, "+JOIN: Done") != NULL)
            {
                return joined && !failed;
            }
            else if (strstr(line, "busy") != NULL || strstr(line, "ERROR") != NULL)
            {
                return false;
            }
        }
    }
    printf("JOIN timeout: %s\n", line);
    return false;
}


static void strip_deveui(char* line)
{
    char* start;

    char* comma = strchr(line, ',');
    if (comma != NULL)
    {
        start = comma + 1;
    }
    else
    {
        start = line;
    }

    while (*start == ' ')
    {
        start++;
    }

    int i = 0;
    while (*start != '\0')
    {
        if (isxdigit((unsigned char) *start))
        {
            line[i] = (char)tolower((unsigned char) *start);
            i++;
        }
        start++;
    }
    line[i] = '\0';
}

static char* read_deveui(void)
{
    static char answer[LINE_SIZE];

    if (!send_cmd_expect("AT+ID=DevEui", "+ID: DevEui", answer, LINE_SIZE, LOCAL_TIMEOUT_MS))
    {
        printf("Module stopped responding\n");
        answer[0] = '\0';
        return NULL;
    }

    strip_deveui(answer);
    if (strlen(answer) != 16)
    {
        printf("Invalid DevEUI: %s\n", answer);
        answer[0] = '\0';
        return NULL;
    }

    printf("%s\n", answer);
    return answer;
}

static int read_version(void)
{
    char answer[LINE_SIZE];

    if (!send_cmd_expect("AT+VER?", "+VER:", answer, LINE_SIZE, LOCAL_TIMEOUT_MS))
    {
        printf("Module stopped responding\n");
        return 0;
    }

    printf("Firmware version: %s\n", answer);
    return 1;
}

static int try_connect(void)
{
    char answer[LINE_SIZE];
    int tries = 0;
    int connected = 0;

    while (tries < TRIES && connected == 0)
    {
        tries++;
        if (send_cmd_expect("AT", "+AT: OK", answer, LINE_SIZE, LOCAL_TIMEOUT_MS))
        {
            connected = 1;
            printf("Connected to LoRa module\n");
        }
    }

    if (connected == 0)
    {
        printf("module not responding\n");
    }
    return connected;
}

bool send_message(const char* message)
{
    if (!lora_joined || message == NULL)
    {
        return false;
    }

    char answer[LINE_SIZE] = {0};
    char msg[LINE_SIZE];
    snprintf(msg, sizeof(msg), "AT+MSG=\"%s\"", message);

    for (int attempt = 0; attempt < 3; attempt++)
    {
        send_cmd(msg);

        bool retry_busy = false;
        absolute_time_t deadline = delayed_by_ms(get_absolute_time(), COMMS_TIMEOUT_MS);
        while (absolute_time_diff_us(get_absolute_time(), deadline) > 0)
        {
            if (read_line_until(UART, answer, sizeof(answer), deadline) == 1)
            {
                printf("MSG: %s\n", answer);

                if (strstr(answer, "+MSG: Done") != NULL)
                {
                    return true;
                }
                if (strstr(answer, "+MSG: LoRaWAN modem is busy") != NULL ||
                    strstr(answer, "+MSG: No free channel") != NULL)
                {
                    retry_busy = true;
                    break;
                }
                if (strstr(answer, "+MSG: Please join") != NULL)
                {
                    lora_joined = false;
                    return false;
                }
                if (strstr(answer, "ERROR") != NULL)
                {
                    return false;
                }
            }
        }

        if (!retry_busy)
        {
            printf("MSG: timeout\n");
            return false;
        }
        absolute_time_t retry_at = make_timeout_time_ms(SEND_DELAY_MS);
        while (!time_reached(retry_at))
        {
            tight_loop_contents();
        }
    }

    return false;
}


bool send_cur_state(state_t state)
{
    return send_message(state_to_str(state));
}

bool start_lora(void)
{
    iuart_init(UART, TX_PIN, RX_PIN, BAUDRATE);
    lora_joined = false;

    if (!try_connect())
    {
        return false;
    }

    char* deveui = NULL;
    char answer[LINE_SIZE];

    if (read_version())
    {
        deveui = read_deveui();
    }

    if (deveui != NULL && deveui[0] != '\0')
    {
        printf("Deveui %s\n", deveui);

        if (send_cmd_expect("AT+MODE=LWOTAA", "+MODE:", answer, LINE_SIZE, 1000))
        {
            printf("LWOTAA: %s\n", answer);
        }

        char command[LINE_SIZE];
        snprintf(command, sizeof(command), "AT+KEY=APPKEY,\"%s\"", APPKEY);
        if (send_cmd_expect(command, "+KEY:", answer, LINE_SIZE, 1000))
        {
            printf("KEY: %s\n", answer);
        }

        if (send_cmd_expect("AT+CLASS=A", "+CLASS:", answer, LINE_SIZE, LOCAL_TIMEOUT_MS))
        {
            printf("CLASS: %s\n", answer);
        }

        if (send_cmd_expect("AT+PORT=8", "+PORT:", answer, LINE_SIZE, LOCAL_TIMEOUT_MS))
        {
            printf("PORT: %s\n", answer);
        }

        int tries = 0;
        while (!lora_joined && tries < TRIES)
        {
            send_cmd("AT+JOIN");
            lora_joined = wait_for_join(COMMS_TIMEOUT_MS);
            tries++;
            if (!lora_joined && tries < TRIES)
            {
                sleep_ms(2000);
            }
        }
    }

    return lora_joined;
}
