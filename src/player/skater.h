#ifndef JGR_PLAYER_SKATER_H
#define JGR_PLAYER_SKATER_H

/* a skater's ID indexes skater_settings and selects its models, textures
 * and camera keys */
enum SkaterId {
    SKATER_BEAT = 0,
    SKATER_GUM,
    SKATER_TAB,
    SKATER_COMBO,
    SKATER_SLATE,
    SKATER_PIRANHA,
    SKATER_CUBE,
    SKATER_MEW,
    SKATER_YOYO,
    SKATER_GARAM,
    SKATER_POISON_JAM,
    SKATER_LOVE_SHOCKERS,
    SKATER_NOISE_TANKS,
    SKATER_GOJI,
    SKATER_POTS,
    /* a second Poison Jam, with settings of its own. in the Japanese
     * release, the character select picks it when Poison Jam is chosen with
     * X held */
    SKATER_POISON_JAM_ALT,

    /* a spawn names the stand-in in place of a skater. it has Beat's
     * settings. its models are the scene's selected skater's during attract
     * playback, and Beat's otherwise */
    SKATER_STAND_IN = 16,
    SKATER_COUNT
};

#endif
