#include "input/peripheral.h"

/* each port's two expansion sockets, by device number: the two after its
 * controller's, as in input/input.c's device_map. nothing names the table */
unsigned expansion_ports[] = {
    CONTROLLER_A + 1, CONTROLLER_A + 2, CONTROLLER_B + 1, CONTROLLER_B + 2,
    CONTROLLER_C + 1, CONTROLLER_C + 2, CONTROLLER_D + 1, CONTROLLER_D + 2};
