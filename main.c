#include <stdbool.h>
#include <stdint.h>
#include "uart.h"

#define LINE_CAPACITY 64U
#define OPERAND_SCALE 1000U
#define RESULT_SCALE 1000000U

static void write_text(const char *text)
{
    while (*text != '\0') {
        UART_Write((uint8_t)*text++);
    }
}

static void write_unsigned(uint64_t value)
{
    char digits[20];
    unsigned count = 0;
    do {
        digits[count++] = (char)('0' + value % 10U);
        value /= 10U;
    } while (value != 0U);

    while (count != 0U) {
        UART_Write((uint8_t)digits[--count]);
    }
}

static void write_result(int64_t result)
{
    if (result < 0) {
        UART_Write('-');
        result = -result;
    }

    uint64_t magnitude = (uint64_t)result;
    write_unsigned(magnitude / RESULT_SCALE);
    uint32_t fraction = (uint32_t)(magnitude % RESULT_SCALE);
    if (fraction != 0U) {
        UART_Write('.');
        for (uint32_t place = RESULT_SCALE / 10U; fraction != 0U; place /= 10U) {
            UART_Write((uint8_t)('0' + fraction / place));
            fraction %= place;
        }
    }
}

static const char *skip_spaces(const char *text)
{
    while (*text == ' ' || *text == '\t') {
        ++text;
    }
    return text;
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static bool read_number(const char **cursor, int32_t *value)
{
    const char *p = skip_spaces(*cursor);
    bool negative = *p == '-';
    if (*p == '+' || *p == '-') {
        ++p;
    }

    bool has_digit = is_digit(*p);
    uint32_t integer = 0U;
    while (is_digit(*p)) {
        integer = integer * 10U + (uint32_t)(*p++ - '0');
        if (integer > 999999U) {
            return false;
        }
    }

    uint32_t fraction = 0U;
    if (*p == '.') {
        ++p;
        has_digit = has_digit || is_digit(*p);
        uint32_t place = OPERAND_SCALE / 10U;
        while (is_digit(*p)) {
            if (place == 0U) {
                return false;
            }
            fraction += (uint32_t)(*p++ - '0') * place;
            place /= 10U;
        }
    }

    if (!has_digit) {
        return false;
    }
    int32_t scaled = (int32_t)(integer * OPERAND_SCALE + fraction);
    *value = negative ? -scaled : scaled;
    *cursor = skip_spaces(p);
    return true;
}

static void calculate(const char *expression)
{
    int32_t left, right;
    if (!read_number(&expression, &left) || *expression == '\0') {
        write_text("Error: expected A + B, A - B, A * B or A / B\r\n");
        return;
    }

    char operation = *expression++;
    if (!read_number(&expression, &right) || *expression != '\0') {
        write_text("Error: expected A + B, A - B, A * B or A / B\r\n");
        return;
    }

    int64_t result;
    switch (operation) {
    case '+':
        result = ((int64_t)left + right) * OPERAND_SCALE;
        break;
    case '-':
        result = ((int64_t)left - right) * OPERAND_SCALE;
        break;
    case '*':
        result = (int64_t)left * right;
        break;
    case '/':
        if (right == 0) {
            write_text("Error: division by zero\r\n");
            return;
        }
        result = (int64_t)left * RESULT_SCALE / right;
        break;
    default:
        write_text("Error: use +, -, * or /\r\n");
        return;
    }

    write_text("= ");
    write_result(result);
    write_text("\r\n");
}

int main(void)
{
    char line[LINE_CAPACITY];
    unsigned length = 0;
    bool too_long = false;
    bool previous_cr = false;

    UART_Init();
    write_text("UART calculator (9600 8N1)\r\n> ");

    for (;;) {
        uint8_t data = UART_Read();
        if (data == '\n' && previous_cr) {
            previous_cr = false;
            continue;
        }
        previous_cr = data == '\r';

        if (data == '\r' || data == '\n') {
            line[length] = '\0';
            if (too_long) {
                write_text("\r\nError: line is too long\r\n");
            } else if (*skip_spaces(line) != '\0') {
                write_text(line);
                write_text("\r\n");
                calculate(line);
            } else {
                write_text("\r\n");
            }
            length = 0;
            too_long = false;
            write_text("> ");
        } else if (!too_long && (data == 8U || data == 127U)) {
            if (length != 0U) {
                --length;
            }
        } else if (!too_long && ((data >= ' ' && data <= '~') || data == '\t')) {
            if (length == sizeof(line) - 1U) {
                too_long = true;
            } else {
                line[length++] = data == '\t' ? ' ' : (char)data;
            }
        }
    }
}