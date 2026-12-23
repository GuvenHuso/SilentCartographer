"""The motion tracker's range ignores height, in campaign as in multiplayer (motion_sensor.c's motion_sensor_update):
the original gives each unit the camera's height before its range test, and the port counted it in campaign, so units
well above or below a player were missing from the tracker."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, enum_with, function, mutated, read, run, structure

CASES = ['campaign_height', 'multiplayer_height', 'campaign_out_of_range', 'multiplayer_out_of_range']
IGNORED = 'displacement.k = 0.0f;'
COUNTED = 'displacement.k = center.z - camera_positions[scan_player_index].z;'


def generated(fault=None):
    source = read('source/interface/motion_sensor.c')
    enums = '\n'.join([enum_with(source, '\t_blip_type_self,'),
                       enum_with(source, '\tMAXIMUM_MOTION_SENSOR_BLIPS = 16')]) + '\n'
    structures = '\n'.join(structure(source, name) for name in (
        'tiny_point2d', 'motion_sensor_blip', 'motion_sensor_datum', 'motion_sensor_player',
        'motion_sensor_globals_definition')) + '\n'
    code = function(source, 'motion_sensor_update')
    if fault:
        code = mutated(code, *fault)
    return (('enums.inc', enums), ('structures.inc', structures), ('under_test.inc', code))


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('motion_sensor_range', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('case, fault', [
    # (height counted in campaign only, as it was)
    ('campaign_height', (IGNORED, f'if (game_engine_running()) {IGNORED} else {COUNTED}')),
    # (height counted everywhere)
    ('multiplayer_height', (IGNORED, COUNTED)),
    # (no range test: units out of range fill the slots)
    ('campaign_out_of_range', ('if (magnitude_squared3d(&displacement) <=', 'if (0.0f * magnitude_squared3d(&displacement) <=')),
])
def test_negative_control(case, fault):
    status, output = run(build('motion_sensor_range', generated(fault)), case)
    assert status == CHECK_FAILED, output
