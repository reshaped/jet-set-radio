/* the address checker's serial I/O, on the SH-4's SCIF or its SCI */
#include <syIntChk.h>

/* the standby control register. its MSTP0 stops SCI's clock while set */
#define STBCR (*(volatile Uint8 *)0xffc00004)
#define MSTP0 0x01
#define SCI_BASE 0xffe00000
#define SCIF_BASE 0xffe80000
/* a serial control register's TE and RE, which enable transmit and receive */
#define SERIAL_ENABLE 0x30
/* the FIFO control register's TFRST and RFRST, which empty both FIFOs */
#define FIFO_RESET 6
/* the FIFO control register's value for the report. it sets MCE, which
 * enables the modem control signals, and 3 in RSTRG, bits 8 to 10 */
#define FIFO_CONFIG 0x308
/* the bit rate register's value for the report, and its value at reset */
#define SERIAL_RATE 40
#define RATE_RESET 0xff
/* the iterations of the waits after SCI's clock starts and after the bit rate
 * is set */
#define CLOCK_DELAY 0x50000
#define RATE_DELAY 0x80000

/* each interface's register base, which syIntAdrChk_init sets when it picks
 * the interface, and 0 before. serial_port is the interface it picked */
static Uint32 sci;
static Uint32 scif;
static Sint32 serial_port;

/* SCI's registers and SCIF's, at the bases sci and scif hold */
#define SCI_MODE (*(volatile Uint8 *)(sci + 0))
#define SCI_RATE (*(volatile Uint8 *)(sci + 4))
#define SCI_CONTROL (*(volatile Uint8 *)(sci + 8))
#define SCI_TRANSMIT (*(volatile Uint8 *)(sci + 12))
#define SCI_STATUS (*(volatile Uint8 *)(sci + 16))
#define SCI_PORT (*(volatile Uint8 *)(sci + 28))
#define SCIF_MODE (*(volatile Uint16 *)(scif + 0))
#define SCIF_RATE (*(volatile Uint8 *)(scif + 4))
#define SCIF_CONTROL (*(volatile Uint16 *)(scif + 8))
#define SCIF_TRANSMIT (*(volatile Uint8 *)(scif + 12))
#define SCIF_STATUS (*(volatile Uint16 *)(scif + 16))
#define SCIF_RECEIVE (*(volatile Uint8 *)(scif + 20))
#define SCIF_FIFO_CONTROL (*(volatile Uint16 *)(scif + 24))
#define SCIF_FIFO_COUNT (*(volatile Uint16 *)(scif + 28))
#define SCIF_PORT (*(volatile Uint16 *)(scif + 32))
#define SCIF_LINE_STATUS (*(volatile Uint16 *)(scif + 36))
/* SCIF_STATUS's TDFE, set when the transmit FIFO wants data, and TEND, set
 * when transmission has ended */
#define SCIF_TDFE 0x20
#define SCIF_TEND 0x40
/* SCI_STATUS's TDRE, set when the transmit register wants a byte, and TEND */
#define SCI_TDRE 0x80
#define SCI_TEND 4
/* the low byte of SCIF_FIFO_COUNT, the bytes in the receive FIFO */
#define RECEIVE_COUNT 0xff
/* SCI_PORT's SPB1DT, the level of SCI's SCK pin */
#define SPB1DT 4

Sint32 syIntAdrChk_init(void)
{
    volatile Sint32 delay;
    volatile Sint32 scif_delay;
    volatile Sint32 sci_delay;

    STBCR &= ~MSTP0;
    delay = STBCR;
    for (delay = 0; delay < CLOCK_DELAY; delay++) {
    }
    /* @bug SCI_PORT is read through sci before sci is set. until a call
     * picks SCI, sci is 0, so the test reads the byte at address 28 */
    if (SCI_PORT & SPB1DT) {
        serial_port = CHECK_SCIF;
    } else {
        serial_port = CHECK_SCI;
    }

    switch (serial_port) {
    case CHECK_SCIF:
        scif = SCIF_BASE;
        /* SCIF's control register, which SCIF_CONTROL clears again below */
        *(volatile Uint16 *)(SCIF_BASE + 8) = 0;
        SCIF_FIFO_CONTROL = FIFO_RESET;
        SCIF_CONTROL = 0;
        SCIF_MODE = 0;
        SCIF_RATE = SERIAL_RATE;
        for (scif_delay = 0; scif_delay < RATE_DELAY; scif_delay++) {
        }
        SCIF_FIFO_CONTROL = FIFO_CONFIG;
        SCIF_CONTROL = SERIAL_ENABLE;
        break;
    case CHECK_SCI:
    default:
        sci = SCI_BASE;
        /* SCI's control register, which SCI_CONTROL clears again below */
        *(volatile Uint8 *)(SCI_BASE + 8) = 0;
        SCI_CONTROL = 0;
        SCI_MODE = 0;
        SCI_RATE = SERIAL_RATE;
        for (sci_delay = 0; sci_delay < RATE_DELAY; sci_delay++) {
        }
        SCI_CONTROL = SERIAL_ENABLE;
        break;
    }
    return serial_port;
}

void syIntAdrChk_putchar(char byte)
{
    Uint8 data = byte;

    switch (serial_port) {
    case CHECK_SCIF:
        while ((SCIF_STATUS & SCIF_TDFE) != SCIF_TDFE) {
        }
        SCIF_TRANSMIT = data;
        SCIF_STATUS &= ~SCIF_TDFE;
        SCIF_STATUS &= ~SCIF_TEND;
        while ((SCIF_STATUS & SCIF_TEND) != SCIF_TEND) {
        }
        break;
    case CHECK_SCI:
        while ((SCI_STATUS & SCI_TDRE) != SCI_TDRE) {
        }
        SCI_TRANSMIT = data;
        SCI_STATUS &= ~SCI_TDRE;
        while ((SCI_STATUS & SCI_TEND) != SCI_TEND) {
        }
        break;
    }
}

Sint8 syIntAdrChk_getchar(void)
{
    Sint8 byte;
#ifdef NONMATCHING
    byte = 0;
#endif

    switch (serial_port) {
    case CHECK_SCIF:
        while ((SCIF_FIFO_COUNT & RECEIVE_COUNT) == 0) {
        }
        byte = SCIF_RECEIVE;
        break;
    case CHECK_SCI:
        /* @bug byte is left unset when SPB1DT is clear */
        /* NOLINTNEXTLINE(clang-diagnostic-sometimes-uninitialized) */
        if ((SCI_PORT & SPB1DT) == SPB1DT) {
            byte = '\r';
        }
        break;
    }
    return byte;
}

void syIntAdrChk_finish(void)
{
    switch (serial_port) {
    case CHECK_SCIF:
        SCIF_CONTROL = 0;
        SCIF_FIFO_CONTROL = FIFO_RESET;
        SCIF_MODE = 0;
        SCIF_RATE = RATE_RESET;
        SCIF_CONTROL = 0;
        SCIF_STATUS = 0;
        SCIF_FIFO_CONTROL = 0;
        SCIF_PORT = 0;
        SCIF_LINE_STATUS = 0;
        break;
    case CHECK_SCI:
    default:
        break;
    }
    STBCR |= MSTP0;
}

void syIntAdrChk_prints(const char *text)
{
    while (*text) {
        syIntAdrChk_putchar(*text++);
    }
}

void syIntAdrChk_printh(Uint32 value)
{
    Sint32 shift;
    Uint8 digit;

    for (shift = 28; shift >= 0; shift -= 4) {
        digit = (value >> shift) & 15;
        if (digit >= 10) {
            digit += 'A' - 10;
        } else {
            digit += '0';
        }
        syIntAdrChk_putchar(digit);
    }
}
