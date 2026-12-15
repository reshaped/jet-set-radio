#include "draw/chunk_light.h"
#include "game.h"
#include "camera/camera.h"
#include "camera/view_call.h"
#include "system/member_offset.h"

#ifdef NONMATCHING
static void draw_view_command_cb(Command *cmd)
{
    draw_view_command((ViewCommand *)cmd);
}
static void init_view_command_cb(Task *task, Command *cmd)
{
    init_view_command((PlayerView *)task, (ViewCommand *)cmd);
}
static void free_view_command_cb(Command *cmd)
{
    free_view_command((ViewCommand *)cmd);
}
#endif

void update_player_view(PlayerView *view)
{
    Player *player = (Player *)view->task.parent;
    if (player && player->reset_view) {
        reset_player_view(view);
        player->reset_view = 0;
    }

    view->use_alternate = 0;
    if (view->mode == VIEW_MODE_STAGE) {
        play_player_view(view, player, VIEW_MODE_STAGE);
    } else if (player->view_region) {
        region_player_view(view, player);
    } else {
        switch (player->view_action) {
        case PLAYER_VIEW_GRAFFITI:
            effect_player_view(view, player);
            break;
        case PLAYER_VIEW_FINISH:
            play_player_view(view, player, VIEW_MODE_FINISH);
            break;
        case PLAYER_VIEW_DEFEAT:
            play_player_view(view, player, VIEW_MODE_DEFEAT);
            break;
        case PLAYER_VIEW_RESPAWN:
            view->mode = VIEW_MODE_RESPAWN;
            /* fall through */
        default:
            track_player_view(view, player);
            break;
        }
    }

    if (view->keys) {
        ViewCamera camera;
        Angles rotation;

        /* a view with replay keys turns the display on at its second update */
        if (view->elapsed == 1.0F) {
            display_enabled = 1;
        }
        if (view->elapsed >= view->keys->end_tick) {
            view->frame = 0;
            view->keys++;
        }
        camera.type = view->keys->camera.type;
        camera.flags = view->keys->camera.flags;
        camera.data = view->keys->camera.data;
        rotation.x = player->angle_x;
        rotation.y = player->angle;
        rotation.z = player->angle_z;
#ifdef __MWERKS__
        /* CodeWarrior keeps view in R13 and player in R14, which the asm
         * reads. the locals rotation and camera lie in that order above R15.
         * each push moves them a word further, so the third push takes
         * &rotation two words up */
        push_int_argument((int)&view->frame);
        push_int_argument((int)&player->upper_position);
        push_int_argument((int)view_local(2 * sizeof(int)));
        {
            enum {
                output = MEMBER_OFFSET(PlayerView, current),
                position = MEMBER_OFFSET(Player, position),
                input = MEMBER_OFFSET(PlayerView, main)
            };
            register unsigned current_offset, position_offset, main_offset;
            register char *camera_base, *position_base, *sp;

            /* clang-format off */
            asm {
                .set noreorder
                MOV.L output, R0
                MOV R0, current_offset
                MOV R13, R4
                MOV R4, camera_base
                MOV.L position, position_offset
                .set reorder
            }
            /* clang-format on */
            camera_base += current_offset;
            /* clang-format off */
            asm {
                .set noreorder
                MOV R14, R7
                MOV R7, position_base
                MOV R15, R6
                MOV R6, sp
                .set reorder
            }
            asm {
                MOV.L input, R2
                MOV R2, main_offset
            } /* clang-format on */
            apply_call()(
                (Camera *)camera_base, (Camera *)((char *)view + main_offset),
                (ViewCamera *)(sp + APPLY_STACK_ARGUMENTS * sizeof(int) +
                               sizeof(Angles)),
                (Vec3 *)(position_base + position_offset));
        }
        pop_camera_arguments();
#else
        apply_view_camera(&view->current, &view->main, &camera,
                          &player->position, &rotation, &player->upper_position,
                          &view->frame);
#endif
    } else if (view->use_alternate) {
        view->current = view->alternate;
    } else {
        view->current = view->main;
    }

    view->lighting.light = light_source;
    view->lighting.intensity = light_intensity;
    view->lighting.ambient = light_ambient;
    view->lighting.color = light_color;
    view->lighting.dark_color = light_dark_color;
    view->lighting.easy_intensity = player_easy_light_intensity;
    view->lighting.easy_ambient = player_easy_light_ambient;
    view->lighting.easy_color = player_easy_light_color;
    view->lighting.simple_intensity = player_simple_light_intensity;
    view->lighting.simple_ambient = player_simple_light_ambient;
    view->lighting.simple_color = player_simple_light_color;
    view->lighting.position = player->position;
    view->lighting.rotation.x = player->angle_x;
    view->lighting.rotation.y = player->angle;
    view->lighting.rotation.z = player->angle_z;
    view->lighting.target = player->upper_position;
    if (view->active) {
#ifdef NONMATCHING
        create_command(&view->task, draw_view_command_cb, init_view_command_cb,
                       free_view_command_cb, sizeof(ViewCommand));
#else
        create_command(&view->task, (CommandCallback)draw_view_command,
                       (CommandInit)init_view_command,
                       (CommandCallback)free_view_command, sizeof(ViewCommand));
#endif
        set_camera_position(&view->current.position);
    }
    view->elapsed++;
}
