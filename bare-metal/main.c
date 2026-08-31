/*
 * ATmega328P Arduino vs Bare-Metal Experiment
 *
 * Bare-metal AVR C implementation
 *
 * MCU:     ATmega328P
 * Clock:   16 MHz
 * UART:    9600 baud, 8-N-1
 *
 * Application:
 *   - LED toggles every 1 second
 *   - Button press increments event counter
 *   - Counter transmitted over UART
 *   - Button input uses internal pull-up
 *   - Software debounce
 *
 * No Arduino framework.
 * No Arduino functions.
 * Direct peripheral/register configuration.
 */

#define F_CPU 16000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

/* ---------------------------------------------------------
 * Pin definitions
 * --------------------------------------------------------- */

/* Arduino D13 = ATmega328P PB5 */
#define LED_DDR     DDRB
#define LED_PORT    PORTB
#define LED_PIN     PB5

/* Arduino D2 = ATmega328P PD2 / INT0 */
#define BUTTON_DDR  DDRD
#define BUTTON_PORT PORTD
#define BUTTON_PINR PIND
#define BUTTON_PIN   PD2

/* ---------------------------------------------------------
 * Timing
 * --------------------------------------------------------- */

#define LED_INTERVAL_MS   1000UL
#define DEBOUNCE_TIME_MS  50UL

volatile uint32_t system_millis = 0;

/* ---------------------------------------------------------
 * Application state
 * --------------------------------------------------------- */

volatile uint32_t counter = 0;

static uint8_t led_state = 0;

static uint8_t last_button_state = 1;
static uint8_t button_state = 1;

static uint32_t last_button_change = 0;
static uint32_t previous_millis = 0;

/* ---------------------------------------------------------
 * Timer1
 *
 * Generate a 1 ms interrupt.
 *
 * F_CPU = 16 MHz
 * Prescaler = 64
 *
 * Timer frequency:
 *
 *     16,000,000 / 64 = 250,000 Hz
 *
 * One timer tick:
 *
 *     1 / 250,000 = 4 us
 *
 * For 1 ms:
 *
 *     1000 us / 4 us = 250 counts
 *
 * OCR1A = 249
 * --------------------------------------------------------- */

static void timer1_init(void)
{
    /* CTC mode */
    TCCR1A = 0;

    TCCR1B = (1 << WGM12);

    /* Prescaler = 64 */
    TCCR1B |= (1 << CS11) | (1 << CS10);

    /* 1 ms interrupt */
    OCR1A = 249;

    /* Enable Timer1 Compare Match A interrupt */
    TIMSK1 |= (1 << OCIE1A);
}

/* ---------------------------------------------------------
 * Timer1 ISR
 * --------------------------------------------------------- */

ISR(TIMER1_COMPA_vect)
{
    system_millis++;
}

/* ---------------------------------------------------------
 * UART
 *
 * 9600 baud @ 16 MHz
 *
 * Normal speed:
 *
 * UBRR = F_CPU / (16 * BAUD) - 1
 *
 *      = 16,000,000 / (16 * 9600) - 1
 *      ≈ 103
 * --------------------------------------------------------- */

static void uart_init(void)
{
    uint16_t ubrr = 103;

    /* Set baud rate */
    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)(ubrr & 0xFF);

    /* Enable transmitter */
    UCSR0B = (1 << TXEN0);

    /* 8 data bits, 1 stop bit, no parity */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

/* ---------------------------------------------------------
 * UART transmit one character
 * --------------------------------------------------------- */

static void uart_send_char(char c)
{
    /* Wait until transmit buffer is empty */
    while (!(UCSR0A & (1 << UDRE0)))
    {
    }

    /* Put character into UART data register */
    UDR0 = c;
}

/* ---------------------------------------------------------
 * UART transmit string
 * --------------------------------------------------------- */

static void uart_send_string(const char *str)
{
    while (*str)
    {
        uart_send_char(*str++);
    }
}

/* ---------------------------------------------------------
 * UART transmit unsigned 32-bit integer
 * --------------------------------------------------------- */

static void uart_send_uint32(uint32_t value)
{
    char buffer[10];
    uint8_t i = 0;

    if (value == 0)
    {
        uart_send_char('0');
        return;
    }

    while (value > 0)
    {
        buffer[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i > 0)
    {
        uart_send_char(buffer[--i]);
    }
}

/* ---------------------------------------------------------
 * GPIO initialization
 * --------------------------------------------------------- */

static void gpio_init(void)
{
    /*
     * LED:
     * PB5 = output
     */
    LED_DDR |= (1 << LED_PIN);

    /* LED initially OFF */
    LED_PORT &= ~(1 << LED_PIN);

    /*
     * Button:
     * PD2 = input
     */
    BUTTON_DDR &= ~(1 << BUTTON_PIN);

    /*
     * Enable internal pull-up
     */
    BUTTON_PORT |= (1 << BUTTON_PIN);
}

/* ---------------------------------------------------------
 * LED toggle
 * --------------------------------------------------------- */

static void led_toggle(void)
{
    /*
     * Direct register access.
     *
     * Arduino:
     *     digitalWrite(13, !led_state);
     *
     * Bare metal:
     *     PORTB ^= (1 << PB5);
     */

    LED_PORT ^= (1 << LED_PIN);

    led_state ^= 1;
}

/* ---------------------------------------------------------
 * Button processing
 * --------------------------------------------------------- */

static void button_process(uint32_t now)
{
    /*
     * Read PD2 directly.
     *
     * Button is active LOW.
     */
    uint8_t reading =
        (BUTTON_PINR & (1 << BUTTON_PIN)) ? 1 : 0;

    /*
     * Detect change in raw input.
     */
    if (reading != last_button_state)
    {
        last_button_change = now;
    }

    /*
     * Debounce.
     */
    if ((now - last_button_change) >= DEBOUNCE_TIME_MS)
    {
        if (reading != button_state)
        {
            button_state = reading;

            /*
             * Button pressed.
             */
            if (button_state == 0)
            {
                uart_send_string("Button pressed\r\n");
            }
        }
    }

    last_button_state = reading;
}

/* ---------------------------------------------------------
 * Main
 * --------------------------------------------------------- */

int main(void)
{
    /*
     * Hardware initialization
     */
    gpio_init();
    uart_init();
    timer1_init();

    /*
     * Enable global interrupts.
     */
    sei();

    uart_send_string("ATmega328P bare-metal implementation\r\n");
    uart_send_string("Experiment started\r\n");

    /*
     * Main application loop
     */
    while (1)
    {
        /*
         * Take a consistent snapshot of the millisecond
         * counter.
         *
         * uint32_t is larger than the AVR's 8-bit register
         * width, so interrupts are temporarily disabled while
         * copying it.
         */
        uint32_t now;

        cli();
        now = system_millis;
        sei();

        /*
         * 1-second task
         */
        if ((now - previous_millis) >= LED_INTERVAL_MS)
        {
            previous_millis = now;

            led_toggle();

            counter++;

            uart_send_string("Counter: ");
            uart_send_uint32(counter);
            uart_send_string("\r\n");
        }

        /*
         * Button handling
         */
        button_process(now);
    }

    return 0;
}