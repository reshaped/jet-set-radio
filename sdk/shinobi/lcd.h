/* the LCD library's data: its build stamp, each port's LCD number and root
 * port, and its direction table */
#include <kaede.h>
#include <sg_lcd.h>
#include <sg_xpt.h>
#include <shinobi.h>

const char pdgLcdBuild[] = "\npdLcd Ver 1.04 Build:Apr 26 1999 16:55:25\n";

/* a connector faces one of CONNECTOR_DIRECTIONS directions. lcd_directions
 * holds pdvib.c's vib_directions entry for entry. its row is the
 * controller's connector direction, and its column the device's own.
 * nothing reads it */
#define CONNECTOR_DIRECTIONS 4
static const Uint8 lcd_directions[CONNECTOR_DIRECTIONS *
                                  CONNECTOR_DIRECTIONS] = {
    PDD_LCD_DIRECTION_FLIP,  PDD_LCD_DIRECTION_NORMAL, PDD_LCD_DIRECTION_LEFT,
    PDD_LCD_DIRECTION_RIGHT, PDD_LCD_DIRECTION_NORMAL, PDD_LCD_DIRECTION_FLIP,
    PDD_LCD_DIRECTION_RIGHT, PDD_LCD_DIRECTION_LEFT,   PDD_LCD_DIRECTION_RIGHT,
    PDD_LCD_DIRECTION_LEFT,  PDD_LCD_DIRECTION_FLIP,   PDD_LCD_DIRECTION_NORMAL,
    PDD_LCD_DIRECTION_LEFT,  PDD_LCD_DIRECTION_RIGHT,  PDD_LCD_DIRECTION_NORMAL,
    PDD_LCD_DIRECTION_FLIP,
};

/* pdgLcdNo's entry for a port that has no LCD number */
#define NO_LCD 255

const Uint8 pdgLcdNo[KDD_DEV_MAX] = {
    NO_LCD, 0, 1, NO_LCD, NO_LCD, NO_LCD, NO_LCD, 2, 3, NO_LCD, NO_LCD, NO_LCD,
    NO_LCD, 4, 5, NO_LCD, NO_LCD, NO_LCD, NO_LCD, 6, 7, NO_LCD, NO_LCD, NO_LCD,
};

/* each port's root port, the port of the controller on the same connector.
 * nothing reads the table */
static const Uint8 lcd_root_ports[KDD_DEV_MAX] = {
    PDD_PORT_A0, PDD_PORT_A0, PDD_PORT_A0, PDD_PORT_A0, PDD_PORT_A0,
    PDD_PORT_A0, PDD_PORT_B0, PDD_PORT_B0, PDD_PORT_B0, PDD_PORT_B0,
    PDD_PORT_B0, PDD_PORT_B0, PDD_PORT_C0, PDD_PORT_C0, PDD_PORT_C0,
    PDD_PORT_C0, PDD_PORT_C0, PDD_PORT_C0, PDD_PORT_D0, PDD_PORT_D0,
    PDD_PORT_D0, PDD_PORT_D0, PDD_PORT_D0, PDD_PORT_D0,
};
