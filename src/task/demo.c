#include "ninja_memory.h"
#include "task/demo.h"

int queued_demo_id = -1;
int ended_demo_id = -1;
Demo demos[DEMO_COUNT] = {
    {0, 1, 0x0001, 1, "DEMO_01", 27, DEMO_CAN_SKIP},
    {1, 1, 0x0002, 1, "DEMO_02", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {2, 1, 0x0880, 1, "DEMO_03", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {3, 1, 0x0880, 2, "DEMO_04", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {4, 3, 0x0020, 1, "DEMO_05", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {5, 3, 0x0040, 1, "DEMO_06", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {6, 4, 0x0020, 1, "DEMO_07", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {7, 4, 0x0040, 1, "DEMO_08", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {8, 3, 0x0804, 2, "DEMO_09", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {9, 3, 0x0804, 1, "DEMO_10", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {10, 4, 0x0804, 2, "DEMO_11", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {11, 4, 0x0804, 1, "DEMO_12", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {12, 2, 0x0200, 1, "DEMO_13", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {13, 5, 0x0200, 1, "DEMO_14", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {14, 2, 0x0400, 1, "DEMO_15", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {15, 5, 0x0400, 1, "DEMO_16", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {16, 2, 0x0084, 2, "DEMO_17", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {17, 2, 0x0084, 1, "DEMO_18", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {18, 5, 0x0084, 2, "DEMO_19", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {19, 5, 0x0084, 1, "DEMO_20", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {20, 1, 0x0008, 1, "DEMO_21", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {21, 1, 0x0010, 1, "DEMO_22", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {22, 3, 0x0100, 1, "DEMO_23", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {23, 5, 0x1000, 1, "DEMO_24", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {24, 5, 0x1000, 1, "DEMO_25", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {25, 1, 0x4000, 1, "DEMO_26", -1, 0},
    {26, 1, 0x4000, 1, "DEMO_27", -1, DEMO_SAVE},
    {27, 1, 0x4000, 1, "DEMO_28", 28, DEMO_CAN_SKIP},
    {28, 1, 0x4000, 1, "DEMO_29", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {29, 1, 0x4000, 1, "DEMO_30", -1, DEMO_CAN_SKIP},
    {30, 5, 0x1000, 1, "DEMO_31", -1, 0},
    {31, 5, 0x1000, 1, "DEMO_32", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {32, 5, 0x1000, 1, "DEMO_33", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {33, 5, 0x1000, 1, "DEMO_34", -1, DEMO_CAN_SKIP | DEMO_SAVE},
    {34, 5, 0x1000, 1, "DEMO_35", -1, DEMO_CAN_SKIP | DEMO_SAVE}};

int lookup_demo(int id, Demo *dest)
{
    int i;
    if (id < 0 || id > DEMO_COUNT - 1) {
        return 0;
    }
    for (i = 0; i < DEMO_COUNT; ++i) {
        if (demos[i].id == id) {
            njMemCopy(dest, &demos[i], sizeof(Demo));
            return 1;
        }
    }
    return 0;
}

int queued_demo(void)
{
    return queued_demo_id;
}

int ended_demo(void)
{
    return ended_demo_id;
}

void set_queued_demo(int id)
{
    queued_demo_id = id;
}

void set_ended_demo(int id)
{
    ended_demo_id = id;
}
