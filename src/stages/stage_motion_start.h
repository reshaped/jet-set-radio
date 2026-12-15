#ifndef JGR_STAGE_MOTION_START_H
#define JGR_STAGE_MOTION_START_H

enum StageMotionState {
    STAGE_MOTION_START,
    STAGE_MOTION_PLAY,
    STAGE_MOTION_REMOVE
};

enum BentenTrainTrack {
    BENTEN_UPPER_NEG_X,
    BENTEN_UPPER_POS_X,
    BENTEN_LOWER_POS_X,
    BENTEN_LOWER_NEG_X,
    BENTEN_TRACK_COUNT
};

enum BantamTrainTrack { BANTAM_NEG_Z, BANTAM_POS_Z };

typedef struct {
    int track;
    float frame;
} StageMotionStart;

#endif
