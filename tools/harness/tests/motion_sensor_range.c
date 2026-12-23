/* motion_sensor.c's motion_sensor_update in a fake world: one local player, whose camera is at 10, 20, 30, and
units around them, each found by its index. */
#include "harness.h"

typedef struct { real x, y; } real_point2d;

enum { MAXIMUM_LOCAL_PLAYERS = 4, UNIT_COUNT = 24, PLAYER_UNIT = 1000, RANGE = 25 };
enum { _object_mask_unit = 3 };

#include "enums.inc"
#include "structures.inc"

struct object_iterator { long index; long next; };
struct player_datum { long unit_index; };

static struct { struct { real motion_sensor_range; } defaults; } hud_globals_data = { { (real)RANGE } };
#define hud_globals (&hud_globals_data)

static struct motion_sensor_globals_definition motion_sensor_data;
static struct motion_sensor_globals_definition *motion_sensor_globals = &motion_sensor_data;

static struct player_datum test_player = { PLAYER_UNIT };
static real_point3d unit_centers[UNIT_COUNT];
static long unit_count;
static boolean multiplayer;

#define get_return_eip() 0L
#define csmemset memset
#define csmemcpy memcpy
#define match_vassert(file, line, condition, message) CHECK(condition, #condition)
#define game_engine_running() ((void)0, multiplayer)
#define game_time_get() 0L
#define local_player_count() 1
#define local_player_get_next(index) ((short)((index) == NONE ? 0 : NONE))
#define local_player_get_player_index(index) ((long)(index))
#define player_get(index) (&test_player)
#define game_engine_motion_sensor_viewer(index) ((void)0)
#define object_iterator_new(iterator, mask, active) ((iterator)->next = 0)
#define should_track_object(index) TRUE
#define should_draw_object(index) TRUE
#define motion_sensor_blip_set_type_and_size(blip, index, player) ((blip)->type = _blip_type_enemy)

static void unit_get_camera_position(long unit_index, real_point3d *position)
{
	CHECK(unit_index == PLAYER_UNIT, "the camera is the player's");
	position->x = 10.0f;
	position->y = 20.0f;
	position->z = 30.0f;
}

static boolean object_iterator_next(struct object_iterator *iterator)
{
	iterator->index = iterator->next++;
	return iterator->index < unit_count;
}

static void object_get_bounding_sphere(long object_index, real_point3d *center, real *radius)
{
	*center = unit_centers[object_index];
	*radius = 0.5f;
}

static real magnitude_squared3d(real_vector3d const *vector)
{
	return vector->i * vector->i + vector->j * vector->j + vector->k * vector->k;
}

#include "under_test.inc"

/* a unit at an offset from the player's camera */
static void unit_add(real x, real y, real z)
{
	unit_centers[unit_count].x = 10.0f + x;
	unit_centers[unit_count].y = 20.0f + y;
	unit_centers[unit_count].z = 30.0f + z;
	unit_count++;
}

static long tracked(void)
{
	motion_sensor_update();
	return motion_sensor_data.players[0].sensor_data[motion_sensor_data.active_sensor_index].blip_count;
}

int main(int argc, char **argv)
{
	char const *test_case = argc > 1 ? argv[1] : "";

	multiplayer = strstr(test_case, "multiplayer") != NULL;
	if (strstr(test_case, "height"))
	{
		unit_add(5.0f, 0.0f, 2.0f * RANGE);
		unit_add(0.0f, 5.0f, -2.0f * RANGE);
		unit_add(15.0f, 15.0f, 15.0f);
		CHECK(tracked() == 3, "units far above and below but within the range are tracked");
		CHECK(motion_sensor_data.players[0].unit_indices[2] == 2, "each in its slot");
	}
	else if (strstr(test_case, "out_of_range"))
	{
		long index;

		/* (more than the slots, all out of range, before the one in it) */
		for (index = 0; index < UNIT_COUNT - 1; index++)
			unit_add(RANGE + 1.0f, 0.0f, 0.0f);
		unit_add(1.0f, 0.0f, 0.0f);
		CHECK(tracked() == 1, "units out of range take no slot");
		CHECK(motion_sensor_data.players[0].unit_indices[0] == UNIT_COUNT - 1, "the one in range is tracked");
	}
	else
	{
		CHECK(0, "a known case");
	}
	return 0;
}
