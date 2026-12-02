// Created by Jasper

#include "lora.h"

static queue_t button_queue;
static uint32_t last_press = 0;

static uart_t u0 = {.uart = uart0, .irqn = UART0_IRQ, .handler = uart0_handler};
static uart_t u1 = {.uart = uart1, .irqn = UART1_IRQ, .handler = uart1_handler};

void uart0_handler(void) {
    uart_irq_rx(&u0);
    uart_irq_tx(&u0);
}

void uart1_handler(void) {
    uart_irq_rx(&u1);
    uart_irq_tx(&u1);
}

void uart_irq_rx(uart_t *u) {
    while (uart_is_readable(u->uart)) {
        uint8_t c = (uint8_t) uart_getc(u->uart);
        queue_try_add(&u->rx, &c);
    }
}

void uart_irq_tx(uart_t *u) {
    while (!queue_is_empty(&u->tx) && uart_is_writable(u->uart)) {
        uint8_t c;
        queue_try_remove(&u->tx, &c);
        uart_get_hw(u->uart)->dr = c;
    }
    if (queue_is_empty(&u->tx)) {
        uart_set_irq_enables(u->uart, true, false);
    }
}

static uart_t *uart_get_handle(int uart_nr) {
    if (uart_nr == 0) {
        return &u0;
    }
    return &u1;
}

void iuart_init(int uart_nr, int tx_pin, int rx_pin, int speed) {
    uart_t *u = uart_get_handle(uart_nr);

    uart_init(u->uart, speed);
    gpio_set_function(tx_pin, GPIO_FUNC_UART);
    gpio_set_function(rx_pin, GPIO_FUNC_UART);

    queue_init(&u->tx, sizeof(uint8_t), QUEUE_SIZE);
    queue_init(&u->rx, sizeof(uint8_t), QUEUE_SIZE);

    irq_set_exclusive_handler(u->irqn, u->handler);
    irq_set_enabled(u->irqn, true);
    uart_set_irq_enables(u->uart, true, false);
}

int iuart_read(int uart_nr, uint8_t *buffer, int size) {
    int count = 0;
    uart_t *u = uart_get_handle(uart_nr);
    while (count < size && !queue_is_empty(&u->rx)) {
        queue_remove_blocking(&u->rx, buffer);
        buffer++;
        count++;
    }
    return count;
}

int iuart_write(int uart_nr, const uint8_t *buffer, int size) {
    int count = 0;
    uart_t *u = uart_get_handle(uart_nr);

    while (count < size && !queue_is_full(&u->tx)) {
        queue_add_blocking(&u->tx, buffer);
        buffer++;
        count++;
    }

    irq_set_enabled(u->irqn, false);

    if (!(uart_get_hw(u->uart)->imsc & (1 << UART_UARTIMSC_TXIM_LSB))) {
        uart_set_irq_enables(u->uart, true, true);
        uart_irq_tx(u);
    }

    irq_set_enabled(u->irqn, true);
    return count;
}

int iuart_send(int uart_nr, const char *str) {
    return iuart_write(uart_nr, (const uint8_t *) str, (int) strlen(str));
}

void callback(uint gpio, uint32_t event) {
    uint32_t now = time_us_32();

    if (now - last_press < DEBOUNCE_MS * 1000) {
        return;
    }

    last_press = now;
    int press = 1;
    queue_try_add(&button_queue, &press);
}

void flush_uart(int uart_nr) {
    uint8_t c;
    while (iuart_read(uart_nr, &c, 1) == 1) {
    }
}

void send_cmd(const char *cmd) {
    flush_uart(UART);
    iuart_send(UART, cmd);
    iuart_send(UART, "\r\n");
}

int read_line(int uart_nr, char *answer, int size) {
    int i = 0;
    int got_line = 0;
    uint8_t raw;
    absolute_time_t deadline = delayed_by_ms(get_absolute_time(), TIMEOUT_MS);

    while (absolute_time_diff_us(get_absolute_time(), deadline) > 0) {
        if (iuart_read(uart_nr, &raw, 1) == 1) {
            if (raw == '\n') {
                got_line = 1;
                break;
            }
            if (raw != '\r') {
                if (i < size - 1) {
                    answer[i] = (char) raw;
                    i++;
                }
            }
        }
    }

    answer[i] = '\0';
    return got_line;
}

void strip_deveui(char *line) {
    char *start;

    char *comma = strchr(line, ',');
    if (comma != NULL) {
        start = comma + 1;
    } else {
        start = line;
    }

    while (*start == ' ') {
        start++;
    }

    int i = 0;
    while (*start != '\0') {
        if (isxdigit((unsigned char) *start)) {
            line[i] = (char) tolower((unsigned char) *start);
            i++;
        }
        start++;
    }
    line[i] = '\0';
}

char *read_deveui(void) {
    static char answer[LINE_SIZE];

    send_cmd("AT+ID=DevEui");

    if (read_line(UART, answer, LINE_SIZE) == 0) {
        printf("Module stopped responding\n");
        answer[0] = '\0';
        return NULL;
    }

    strip_deveui(answer);
    printf("%s\n", answer);
    return answer;
}

int read_version(void) {
    char answer[LINE_SIZE];

    send_cmd("AT+VER?");

    if (read_line(UART, answer, LINE_SIZE) == 0) {
        printf("Module stopped responding\n");
        return 0;
    }

    printf("Firmware version: %s\n", answer);
    return 1;
}

int try_connect(void) {
    char answer[LINE_SIZE];
    int tries = 0;
    int connected = 0;

    while (tries < TRIES && connected == 0) {
        tries++;
        send_cmd("AT");

        if (read_line(UART, answer, LINE_SIZE) == 1 && strstr(answer, "OK") != NULL) {
            connected = 1;
            printf("Connected to LoRa module\n");
        }
    }

    if (connected == 0) {
        printf("module not responding\n");
    }
    return connected;
}

int start_lora(void) {
    iuart_init(UART, TX_PIN, RX_PIN, BAUDRATE);

    char *deveui = NULL;
    char answer[LINE_SIZE];

    if (read_version()) {
        deveui = read_deveui();
        printf("Deveui %s\n", deveui);
    }

    if (deveui != NULL && deveui[0] != '\0') {
        send_cmd("AT+MODE=LWOTAA");
        if (read_line(UART, answer, LINE_SIZE) == 1) {
            printf("LWOTAA: %s\n", answer);
        }

        char command[LINE_SIZE];
        snprintf(command, sizeof(command), "AT+KEY?");
        send_cmd(command);
        if (read_line(UART, answer, LINE_SIZE) == 1) {
            printf("KEY: %s\n", answer);
        }

        send_cmd("AT+CLASS=A");
        if (read_line(UART, answer, LINE_SIZE) == 1) {
            printf("CLASS: %s\n", answer);
        }

        send_cmd("AT+PORT=8");
        if (read_line(UART, answer, LINE_SIZE) == 1) {
            printf("PORT: %s\n", answer);
        }
    }
}
