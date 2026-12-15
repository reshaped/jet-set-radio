#include "event/demo_transitions.h"

enum DemoLoadStep {
    LOADER_START = 0,
    LOADER_WAIT_TRANSITION = 1,
    LOADER_LOAD_STAGE = 2,
    LOADER_WAIT_STAGE = 3,
    LOADER_WAIT_GARAGE = 4,
    LOADER_LOAD_TEXTURES = 5,
    LOADER_WAIT_TEXTURES = 6,
    LOADER_FINISH = 7
};

typedef struct {
    Task task;
    int step;
    Scene *scene;
} DemoStageLoader;

void init_demo_stage(DemoStageLoader *loader)
{
    loader->step = LOADER_START;
    loader->scene = (Scene *)find_task(TASK_SCENE);
}

void destroy_demo_stage(DemoStageLoader *loader)
{
}

void update_demo_stage(DemoStageLoader *loader)
{
    DemoLoad first = demo_stage1_load;
    DemoLoad second = demo_stage2_load;
    DemoLoad third = demo_stage3_load;
    DemoTriple last = demo_stagelast_load;
    DemoLoad fifth = demo_stage5_load;
    DemoLoad sixth = demo_stage6_load;
    DemoPair first_textures = demo_stage1_texture;
    DemoPair second_textures = demo_stage2_texture;
    DemoPair third_textures = demo_stage3_texture;
    DemoPair last_textures = demo_stagelast_texture;
    DemoPair fifth_textures = demo_stage5_texture;
    DemoPair sixth_textures = demo_stage6_texture;
    TransitionStep *steps;

    switch (loader->step) {
    case LOADER_START:
        loader->step = LOADER_WAIT_TRANSITION;
        break;
    case LOADER_WAIT_TRANSITION:
        if (!find_task(TASK_TRANSITION)) {
            loader->step = LOADER_LOAD_STAGE;
        }
        break;
    case LOADER_LOAD_STAGE:
        switch (loader->scene->selection.stage_group) {
        case STAGE_KOGANE:
            steps = second.steps;
            break;
        case STAGE_BENTEN:
            steps = third.steps;
            break;
        case STAGE_FINAL:
            steps = last.steps;
            break;
        case STAGE_BANTAM:
            steps = fifth.steps;
            break;
        case STAGE_GRIND_SQUARE:
            steps = sixth.steps;
            break;
        default:
            loader->scene->selection.stage_group = STAGE_SHIBUYA;
            steps = first.steps;
            break;
        }
        CREATE_TRANSITION(&loader->task, steps);
        loader->step = LOADER_WAIT_STAGE;
        break;
    case LOADER_WAIT_STAGE:
        if (!find_task(TASK_TRANSITION)) {
            loader->step = LOADER_WAIT_GARAGE;
        }
        break;
    case LOADER_WAIT_GARAGE:
        if (!find_task(TASK_GARAGE)) {
            loader->step = LOADER_LOAD_TEXTURES;
        }
        break;
    case LOADER_LOAD_TEXTURES:
        switch (loader->scene->selection.stage_group) {
        case STAGE_KOGANE:
            steps = second_textures.steps;
            break;
        case STAGE_BENTEN:
            steps = third_textures.steps;
            break;
        case STAGE_FINAL:
            steps = last_textures.steps;
            break;
        case STAGE_BANTAM:
            steps = fifth_textures.steps;
            break;
        case STAGE_GRIND_SQUARE:
            steps = sixth_textures.steps;
            break;
        default:
            loader->scene->selection.stage_group = STAGE_SHIBUYA;
            steps = first_textures.steps;
            break;
        }
        CREATE_TRANSITION(&loader->task, steps);
        loader->step = LOADER_WAIT_TEXTURES;
        break;
    case LOADER_WAIT_TEXTURES:
        if (!find_task(TASK_TRANSITION)) {
            loader->step = LOADER_FINISH;
        }
        break;
    case LOADER_FINISH:
        delete_task(&loader->task);
        break;
    }
}

void draw_demo_stage(DemoStageLoader *loader)
{
}

void ensure_demo_stage_loader(void)
{
    Task *parent = find_task(TASK_SCENE);
    if (!find_task(TASK_DEMO_STAGE_LOADER)) {
        create_task(parent, (TaskCallback)update_demo_stage,
                    (TaskCallback)draw_demo_stage,
                    (TaskCallback)init_demo_stage,
                    (TaskCallback)destroy_demo_stage, sizeof(DemoStageLoader),
                    TASK_DEMO_STAGE_LOADER, 0);
    }
}
