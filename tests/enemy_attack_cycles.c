#include <assert.h>
#include "enemy/enemy_sound.h"
#include "enemy/squad/enemy_squads.h"
#include "enemy/squad/relay.h"
#include "enemy/squad/squad_action.h"
#include "object/route_guide.h"

int route_guide_active, player_region;
EnemyLink *enemy_lists[ENEMY_TYPE_COUNT];

SoundEffect *play_enemy_cue_sound(Task *parent, Vec3 *position, int type,
                                  int cue, int variant)
{
    return 0;
}

void delete_task(Task *task)
{
    assert(0);
}

/* a stop clears the owner's request and its pending attack. a restart then
 * waits out the interval before a member attacks. only the port's
 * squad_cycle_repeat clears the pending attack */
static void restart_cycle(void)
{
    ChainPoint member = {0};
    EnemyTask owner = {.type = ENEMY_RIOT_WIDE,
                       .count = 1,
                       .chain = &member,
                       .flags = ENEMY_ATTACK_REQUEST | ENEMY_ATTACK_PENDING |
                                ENEMY_STOP_REQUEST};
    RelayTiming timing = {.interval = 2, .wait_ticks = 1};
    SquadCycle cycle = {
        .owner = &owner, .state = CYCLE_REPEAT, .timing = &timing};

    squad_cycle_repeat(&cycle.task);
    assert(cycle.state == CYCLE_START && owner.flags == ENEMY_STOP_REQUEST);
    owner.flags &= ~ENEMY_STOP_REQUEST;
    owner.flags |= ENEMY_ATTACK_REQUEST;
    squad_cycle_start(&cycle.task);
    squad_cycle_wait(&cycle.task);
    assert(cycle.state == CYCLE_TRIGGER);
    squad_cycle_trigger(&cycle.task);
    for (unsigned i = 0; i < timing.interval; ++i) {
        squad_cycle_repeat(&cycle.task);
        assert(!member.flags);
    }
    squad_cycle_repeat(&cycle.task);
    assert(member.flags == (ENEMY_ATTACK_REQUEST | ENEMY_ATTACK_PENDING));
}

/* the leader keeps its request while its follower's attack is pending.
 * the follower has no request, so its own repeat drops the pending attack.
 * the leader's target signal then ends the request. only the port's
 * squad_action_repeat drops a pending attack */
static void cancel_follower(void)
{
    EnemyActionTiming timing = {.interval = 10};
    EnemyTask leader = {.flags = ENEMY_ATTACK_REQUEST | ENEMY_TARGET_SIGNAL};
    EnemyTask follower = {.leader = &leader,
                          .flags = ENEMY_ATTACK_PENDING | ENEMY_MATCH_LEADER};
    SquadActionTask leader_action = {
        .owner = &leader, .state = SQUAD_ACTION_REPEAT, .action = &timing};
    SquadActionTask follower_action = {
        .owner = &follower, .state = SQUAD_ACTION_REPEAT, .action = &timing};
    leader.follower = &follower;

    squad_action_repeat(&leader_action.task);
    assert(leader.flags & ENEMY_ATTACK_REQUEST);
    squad_action_repeat(&follower_action.task);
    assert(follower_action.state == SQUAD_ACTION_START);
    assert(follower.flags == ENEMY_MATCH_LEADER);
    squad_action_repeat(&leader_action.task);
    assert(leader.flags == ENEMY_TARGET_SIGNAL);
}

/* a relay stops once it dispatches its owner's last remaining action.
 * spare, the member after it, stays unflagged. only the port's
 * squad_relay_trigger stops there */
static void relay_last_action(void)
{
    const unsigned dispatched = ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST;
    ChainPoint leader_member = {.flags = MEMBER_CAN_ATTACK};
    ChainPoint spare = {.flags = MEMBER_CAN_ATTACK};
    ChainPoint follower_member = {.next = &spare};
    EnemyTask leader = {
        .chain = &leader_member, .remaining_actions = 2, .flags = dispatched};
    EnemyTask follower = {.leader = &leader, .chain = &follower_member};
    RelayTiming timing = {.wait_ticks = 1};
    SquadRelay leader_relay = {.owner = &leader,
                               .timing = &timing,
                               .state = RELAY_TRIGGER,
                               .member = &leader_member};
    SquadRelay follower_relay = {.owner = &follower,
                                 .timing = &timing,
                                 .state = RELAY_TRIGGER,
                                 .member = &follower_member};
    leader.follower = &follower;

    squad_relay_trigger(&leader_relay.task);
    assert(!leader.remaining_actions &&
           (leader_member.flags & dispatched) == dispatched);
    assert(follower.remaining_actions == 1 && follower.flags == dispatched);
    squad_relay_trigger(&follower_relay.task);
    assert(follower_relay.member == &follower_member &&
           follower.remaining_actions == 1);
    follower_member.flags |= MEMBER_CAN_ATTACK;
    squad_relay_trigger(&follower_relay.task);
    assert(!follower.remaining_actions &&
           (follower_member.flags & dispatched) == dispatched);
    assert(follower_relay.state == RELAY_FINISH && !follower_relay.member);
    assert(spare.flags == MEMBER_CAN_ATTACK);
}

int main(void)
{
    restart_cycle();
    cancel_follower();
    relay_last_action();
    return 0;
}
