/* the skater's stage probes and body hits, and the PlayerContact that each
 * tick's hits resolve to */
#ifndef JGR_PLAYER_CONTACT_MOTION_H
#define JGR_PLAYER_CONTACT_MOTION_H

#include "player/contact_tags.h"
#include "player/player.h"
#include "player/player_hits.h"
#include "draw/matrix.h"

/* the part numbers a PairHit carries. a skater's body has parts 0 to 19. each
 * higher number is another kind of body */
enum PlayerBodyPart {
    BODY_LEFT_HAND = 0,
    BODY_LEFT_ELBOW = 1,
    BODY_LEFT_SHOULDER = 2,
    BODY_LEFT_CLAVICLE = 3,
    BODY_RIGHT_HAND = 4,
    BODY_RIGHT_ELBOW = 5,
    BODY_RIGHT_SHOULDER = 6,
    BODY_RIGHT_CLAVICLE = 7,
    BODY_HEAD = 8,
    BODY_NECK = 9,
    BODY_CHEST = 10,
    BODY_WAIST = 11,
    BODY_LEFT_SKATE = 12,
    BODY_LEFT_KNEE = 13,
    BODY_LEFT_HIP = 14,
    BODY_RIGHT_SKATE = 15,
    BODY_RIGHT_KNEE = 16,
    BODY_RIGHT_HIP = 17,
    BODY_PELVIS = 18,
    BODY_ROOT = 19,

    BODY_SPRAY_ONE = 20,
    BODY_SPRAY_FIVE = 21,
    BODY_GUARD_ALT = 22,
    BODY_ENEMY = 23,
    BODY_HEAVY = 24,
    BODY_HIT_SEQUENCE = 26,
    BODY_KNOCKDOWN = 27,
    BODY_BLAST = 28,
    BODY_TRAIL = 29,
    BODY_VEHICLE = 30,
    BODY_VEHICLE_ALT = 31,
    BODY_OBSTACLE = 32,
    BODY_HEALTH_SMALL = 33,
    BODY_HEALTH_LARGE = 34,
    BODY_GRAFFITI_A = 35,
    BODY_GRAFFITI_B = 36,
    BODY_GRAFFITI_C = 37,
    BODY_TRIO = 38
};

enum PlayerImpactGroup {
    IMPACT_UNSET = 0,
    IMPACT_CENTER = 1,
    IMPACT_LEFT = 2,
    IMPACT_RIGHT = 3
};

enum { PLAYER_HIT_PRIORITIES = 31, PLAYER_BODY_PARTS = 20 };
/* check_player_hit tries the other body's parts in player_hit_order, and takes
 * the first in contact. player_hit_groups maps each of the skater's own parts
 * to its PlayerImpactGroup */
extern int player_hit_order[PLAYER_HIT_PRIORITIES];
extern int player_hit_groups[PLAYER_BODY_PARTS];

/* the offsets of register_player_ground's three offset probes, in the
 * skater's frame. row 1 applies while speed is negative, and row 0 otherwise */
extern Vec3 player_probe_offsets[2][3];
/* the three Player.points that update_player_points copies to Player.probes */
extern int player_probe_indices[3];

/* transform (x, y, z) by the current matrix. a point takes the matrix's
 * translation and an offset does not */
void transform_player_point(Vec3 *out, float x, float y, float z);
void transform_player_offset(Vec3 *out, float x, float y, float z);
/* set Player.velocity to the current matrix's image of (x, y, z), less
 * Player.position */
void set_player_velocity(Player *player, float x, float y, float z);

/* the first hit in the list at hit whose tag is in tags, or null.
 * find_surface_hit also passes over an angle_checked_tags hit whose plane
 * slopes 60 degrees or more */
Hit *find_surface_hit(Hit *hit, int *tags);
Hit *find_contact_hit(Hit *hit, int *tags);
/* the first hit of Player.secondary_hits[0] in secondary_contact_tags. without
 * one, the first of secondary_hits[1] in secondary_contact_tags_narrow, or
 * null */
Hit *player_secondary_contact(Player *player);

/* the last argument of player_update_air, and of player_update_grind */
enum AirSweep { SWEEP_FLIGHT, SWEEP_VERTICAL_STEP };
enum GrindSweep { SWEEP_ALONG_RAIL, SWEEP_ENTER_RAIL };
/* probe masks. a probe meets the faces whose mask shares a bit with its own */
enum { PROBE_RAIL = 4, PROBE_WATER = 8, PROBE_RECOVERY_FLOOR = 0x81 };

/* register the probes of one ground step for the next scan to fill. the step
 * is Player.speed along the heading, taken after the pending impulse moves the
 * skater. bounds holds the probes' ends in the skater's frame after the step.
 * sweep_probe runs to bounds->first from where that point stood before the
 * step. extension_probe runs on from there to bounds->second. on a
 * hit_tag_12 surface, each of offset_probes runs from bounds->first to
 * bounds->second, moved by its probe offset. each capsule runs from its last
 * contact point to bounds->upper, lower or extent. Player.air_position
 * becomes the skater's place after the step. each call takes
 * Player.impulse_decay off impulse_speed, down to zero */
void register_player_ground(Player *player, PlayerBounds *bounds);
/* the sweep, the extension and the capsules for an air step of speed and
 * vertical_speed. sweep_probe runs from Player.previous_probe_position to
 * bounds->first after the step, and extension_probe from there to
 * air_position. both add PROBE_RAIL to the mask until Player.grind_ended is
 * set. under JGR_PAL50, a set vertical_step ends the sweep at the skater's
 * place after the vertical part alone. outside JGR_PAL50, vertical_step goes
 * unread */
void register_player_air(Player *player, PlayerBounds *bounds,
                         int vertical_step);
/* register_player_air for a surface jump, whose step runs along
 * Player.wall_heading. edge_probe also drops a vertical line through
 * air_position, to fill edge_hits. the other four clear edge_hits */
void register_player_surface_jump(Player *player, PlayerBounds *bounds);
/* the sweep and the capsules for a wall step: speed along the heading, raised
 * by vertical_speed. sweep_probe joins bounds->first and second after the
 * step, and no extension is registered. the first two capsules take
 * stats->wall_radius in place of contact_radius */
void register_player_wall(Player *player, PlayerBounds *bounds);
/* the sweep, the extension and the capsules for a grind step of speed along
 * the heading. bounds->first and second are offsets in world axes, not the
 * skater's. a set reset_contact_points first moves the capsules' last contact
 * points to the current pose */
void register_player_grind(Player *player, PlayerBounds *bounds,
                           int reset_contact_points);

/* register water_probe, to fill water_hits. it runs from 5.1 above
 * Player.position to 2 below, with mask PROBE_WATER */
void register_player_water_probe(Player *player);
/* player_update_ground, then the three ground_probes, to fill
 * ground_probe_hits for test_player_hit. each runs from 3 above to 2 below a
 * point beside the skater after the step. their mask is PROBE_RECOVERY_FLOOR */
void player_update_recovery_ground(Player *player);
/* set Player.in_water when find_surface_hit accepts a water_tags hit from
 * water_hits, and take ground_point from the list's first hit. a just-spawned
 * skater is left as it is */
void sample_player_water(Player *player);

/* the PlayerContact of this tick's hits, from test_player_ground, air or wall.
 * each then runs player_apply_position_delta */
int player_ground_state(Player *player);
int player_air_state(Player *player);
int player_grind_state(Player *player);
int player_wall_state(Player *player);

/* run test_player_hit, then player_apply_position_delta. player_hit_state
 * returns test_player_hit's result */
void player_apply_hit_state(Player *player);
int player_hit_state(Player *player);

/* register the next scan's probes with the move's row of stats->bounds, then
 * update the spray target. player_update_ground takes BOUNDS_GROUND_ALT on a
 * ground_alt_bounds_tags surface. player_update_air registers through
 * register_player_surface_jump during a surface jump. it also queries the
 * respawn volumes at Player.position for Player.respawn */
void player_update_ground(Player *player);
void player_update_air(Player *player, int vertical_step);
void player_update_grind(Player *player, int reset_contact_points);
void player_update_wall(Player *player);
/* the scaled hull's greatest height */
#define MAX_HULL_HEIGHT 5.0F

/* player_update_recovery_ground, then the hull that player_collision_model
 * describes, then the spray target. player_update_ground's update of the spray
 * target has cleared Player.target, so this one leaves Player.can_spray clear.
 * the tilted hull stands at effect_position and leans by Player.fade of a half
 * turn. the scaled hull stands at Player.position. its height is the distance
 * from there to effect_position, up to MAX_HULL_HEIGHT */
void update_player_tilted_collision(Player *player);
void update_player_scaled_collision(Player *player);

/* set Player.can_spray, and with it target_group, from the target the last
 * query found. then query the target at Player.position, which clears
 * Player.target until the next check_target_queries */
void update_player_spray_target(Player *player);

/* the reaction slot, 0 to 11, for a hit on the skater. each of four approaches
 * has three slots, one for each group. group must be IMPACT_CENTER, IMPACT_LEFT
 * or IMPACT_RIGHT: with any other it never returns. Player.hit_angle becomes
 * the heading toward a body in front, or away from a body behind */
int player_impact_direction(Player *player, PairHit *hit, int group);
/* the PlayerImpactGroup of a skater's part, or IMPACT_UNSET for a part past
 * BODY_ROOT */
int player_hit_group(unsigned part);

/* Player.contact_speed_limit while no contact limits the speed. a limit
 * applies only while it is above zero */
enum { NO_CONTACT_SPEED_LIMIT = -1 };

/* the PlayerContact of this tick's hits, for a skater on the ground and in
 * the air. tags is a list that a negative tag ends. the first hit
 * find_surface_hit accepts, from sweep_hits and then extension_hits, places
 * the skater on its surface. without one, the skater takes
 * Player.air_position. the capsule hits then decide the contact.
 *
 * a grind_tags surface gives CONTACT_GRIND. test_player_air returns it
 * without reading the capsule hits. test_player_ground returns it where the
 * capsule hits give CONTACT_GROUND.
 *
 * a just-spawned skater reads no hit. test_player_ground returns
 * CONTACT_GROUND for it, and test_player_air CONTACT_AIR */
int test_player_ground(Player *player, int *tags);
int test_player_air(Player *player, int *tags);
/* the PlayerContact of this tick's hits, for a skater riding a wall. it reads
 * sweep_hits alone, with all_contact_tags. the capsule hits decide the
 * contact on a surface, and maintain_wall_ride without one. a just-spawned
 * skater gets CONTACT_AIR */
int test_player_wall(Player *player);
/* lay the skater on the plane through the first hit of each of the three
 * ground_probe_hits. short of three, it takes the surface of the first sweep
 * hit, or Player.air_position. it returns whether sweep_hits holds a hit */
/* @bug find_surface_hit's results are dropped, so the first hit of each list
 * counts whatever its tag */
int test_player_hit(Player *player);

/* of the two headings along a line across hit's triangle, the one nearer to
 * angle. the line joins the midpoints of the shortest and longest edges. for a
 * tag in hit_tags_15_20_22_58_60, the edges are the two at a corner within 5
 * degrees of square. the original never returns on such a triangle without one.
 * *position receives hit's point projected onto the line */
int align_to_hit_edge(short tag, int angle, SegmentHit *hit, Vec3 *position);

/* register Player.follow_probe, settings->follow_offset from
 * Player.follow_position, for the next check_follow_volumes to answer in
 * Player.follow */
void player_register_follow(Player *player);
/* match the volume in Player.follow, and return 1. the match takes the
 * volume's speed, turns toward its heading and closes on it. the skater must
 * be coasting, skating, sprinting or turning to follow, with
 * Player.follow_disabled clear. the volume must travel within
 * settings->follow_angle_limit of Player.follow_angle. it must also lie within
 * reach: *too_far is 1 when only that fails. every other path returns 0 and
 * sets follow_angle to the skater's heading. in one of those motions, a null
 * Player.follow also clears follow_disabled */
int follow_moving_target(Player *player, int *too_far);

/* spend the pending impulse, Player.impulse_speed along impulse_angle, and
 * clear it. player_prepare_push sets Player.push to collision_offset plus the
 * impulse. player_apply_impulse adds the impulse to the velocity along the
 * heading. the sum's length, at most stats->speed_limit, becomes the speed. it
 * is negative where the sum points behind the skater */
void player_prepare_push(Player *player);
void player_apply_impulse(Player *player);

/* move the skater by Player.position_delta, which update_player copies from
 * the StagePlane in Player.contact. the contact points, previous_position and
 * previous_probe_position move with it. so do edge and the points of
 * wall_plane and ground_plane. wall_height, air_peak_y and floor_height move by
 * its y */
void player_apply_position_delta(Player *player);

/* add Player.push to the skater's velocity along its heading, and clear push.
 * player_apply_push takes the sum's length as the speed, as
 * player_apply_impulse does.
 *
 * player_resolve_push runs on landing. it splits the sum between the speed
 * and a new impulse. on a surface that moves faster than SPEED_KMH(10), it
 * clears the impulse instead. the skater then loses the surface's speed, or
 * stops. on any other surface, a zero push only clears the impulse.
 * player_resolve_push also sets Player.resume_action_override to 0,
 * RESUME_LAND_DROP or RESUME_LAND_BRAKE */
void player_apply_push(Player *player);
void player_resolve_push(Player *player);

/* scale a speed beyond stats->slope_limit by stats->slope_drag. forward speed
 * stops at the limit */
/* @bug reverse speed doesn't stop at the limit, and may end inside it */
void player_slope_drag(Player *player);
/* player_slope_drag, while Player.slope_drag_active is set and heading_grade
 * lies beyond settings->grind_flat_angle on the side of the speed's sign */
void player_limit_slope_speed(Player *player);
/* set Player.raise_camera_on_drop and reverse_air_tilt from the tag lists
 * that hold primary_tag, or clear both when enabled is zero */
void player_contact_flags(Player *player, int enabled);

/* the PlayerContact of the capsule hits. player_surface_contact_state and
 * player_air_contact_state move the skater out of the hits.
 * player_surface_contact_state serves a skater on a surface, and returns
 * CONTACT_GROUND without a hit. player_air_contact_state serves one off it,
 * and returns CONTACT_AIR without a hit. it returns CONTACT_WALL_RIDE for a
 * wall_ride_tags hit met above the floor. the skater's travel along that wall
 * must then lie within settings->wall_entry_angle of its heading */
int player_surface_contact_state(Player *player);
int player_air_contact_state(Player *player);
/* CONTACT_WALL_RIDE while the first capsule hit is a wall_ride_tags hit that
 * the skater still follows. its travel along the wall may turn from its heading
 * by less than settings->wall_follow_angle one way. Player.wall_side picks
 * the way, and the other allows 5 degrees. a secondary_tags_no_4_10 hit that
 * moves the skater sideways ends the ride. CONTACT_AIR otherwise */
int maintain_wall_ride(Player *player);

/* the angle at which hit's plane rises along heading angle, negative where it
 * falls. the plane is sampled one unit from the hit point. a vertical plane
 * gives ANGLE_QUARTER_TURN */
int player_slope_angle(int angle, SegmentHit *hit);

/* three angles of hit's plane normal: pitch about X, roll about Z and slope
 * from the vertical */
int player_surface_pitch(SegmentHit *hit);
int player_surface_roll(SegmentHit *hit);
int player_surface_slope(SegmentHit *hit);
/* the heading of the normal's horizontal part, or angle where it has none */
int player_surface_angle(int angle, SegmentHit *hit);

/* the heading of Player.velocity's horizontal part, projected onto hit's
 * plane */
int player_projected_angle(Player *player, CapsuleHit *hit);
/* the heading of the horizontal part of hit's plane normal. player goes
 * unread */
int player_wall_angle(Player *player, CapsuleHit *hit);
/* whether Player.position is above floor_height. while Player.has_edge is set
 * it must also lie past Player.edge along edge_direction */
int player_above_floor(Player *player);

#endif
