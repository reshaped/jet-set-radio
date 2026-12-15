/* a row per demo ID, holding the stream track each of its groups starts
 * with */
static int demo_00_tracks[] = {-1, 4, 5, 6, 7, 8, 11};
static int demo_01_tracks[] = {-1, 9, 11, 27, 28, 29};
static int demo_02_tracks[] = {-1, 30, 31, 32};
static int demo_03_tracks[] = {-1, 30, 31, 35};
static int demo_04_tracks[] = {-1, 36, 37, 38, 40};
static int demo_05_tracks[] = {-1, 43, 45, 46, 46};
static int demo_06_tracks[] = {-1, 36, 48, 40};
static int demo_07_tracks[] = {-1, 43, 45, 56, 57, -1};
static int demo_08_tracks[] = {-1, 58, 59, 60, 61, 62, 63};
static int demo_09_tracks[] = {-1, 64, 65, 66, 67, 68};
static int demo_10_tracks[] = {-1, 58, 59, 60, 61, 62, 63};
static int demo_11_tracks[] = {-1, 58, 59, 60, 61, 68};
static int demo_12_tracks[] = {-1, 11, 78, 79, 80};
static int demo_13_tracks[] = {-1, 11, 85, 79, 80};
static int demo_14_tracks[] = {-1, 90, 91, 92, 93};
static int demo_15_tracks[] = {-1, 90, 91, 92, 97};
static int demo_16_tracks[] = {-1, 98, 99, 100, 101};
static int demo_17_tracks[] = {-1, 98, 99, 101, 105};
static int demo_18_tracks[] = {-1, 98, 99, 100};
static int demo_19_tracks[] = {-1, 98, 99, 105};
static int demo_20_tracks[] = {-1, 112, 113, 116, 117, 118, 119, -1};
static int demo_21_tracks[] = {-1, 158, 121, 123, 124, 125};
static int demo_22_tracks[] = {-1, 158, 127, 129, 131, 132};
static int demo_23_tracks[] = {-1, 158, 133};
static int demo_24_tracks[] = {-1, 11, 135, 136, 137, 138, 139};
static int demo_25_tracks[] = {3, -1};
static int demo_26_tracks[] = {144, 145, 146};
static int demo_27_tracks[] = {12, 13, 14, 15};
static int demo_28_tracks[] = {17, 18, 19, 21, 23};
static int demo_29_tracks[] = {159, 160, 161};
static int demo_30_tracks[] = {159, 160, 161};
static int demo_31_tracks[] = {-1, 160, 161};
static int demo_32_tracks[] = {1, 160, 161};
static int demo_33_tracks[] = {2, 160, 161};
static int demo_34_tracks[] = {159, 160, 161};

static int *demo_tracks[] = {
    demo_00_tracks, demo_01_tracks, demo_02_tracks, demo_03_tracks,
    demo_04_tracks, demo_05_tracks, demo_06_tracks, demo_07_tracks,
    demo_08_tracks, demo_09_tracks, demo_10_tracks, demo_11_tracks,
    demo_12_tracks, demo_13_tracks, demo_14_tracks, demo_15_tracks,
    demo_16_tracks, demo_17_tracks, demo_18_tracks, demo_19_tracks,
    demo_20_tracks, demo_21_tracks, demo_22_tracks, demo_23_tracks,
    demo_24_tracks, demo_25_tracks, demo_26_tracks, demo_27_tracks,
    demo_28_tracks, demo_29_tracks, demo_30_tracks, demo_31_tracks,
    demo_32_tracks, demo_33_tracks, demo_34_tracks,
};

int demo_track(int id, int group)
{
    return demo_tracks[id][group];
}
