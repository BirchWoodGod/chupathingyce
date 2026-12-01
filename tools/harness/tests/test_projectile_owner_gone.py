"""Damage's owner walk stops at an owner or parent that was deleted (#2062)."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import CHECK_FAILED, build, function, mutated, read, run

CASES = ['live', 'riding', 'parent', 'owner-gone', 'parent-gone', 'reused', 'none']
CONTROLS = [
    # the parent read through object_get, as before 5cd5377ec
    ('struct object_datum *object = object_try_and_get(object_index);',
     'struct object_datum *object = object_get(object_index);', 'owner-gone'),
    ('struct object_datum *object = object_try_and_get(object_index);',
     'struct object_datum *object = object_get(object_index);', 'parent-gone'),
]


def generated(fault=None):
    code = function(read('source/objects/damage.c'), 'get_player_index_from_object_or_parents')
    if fault:
        code = mutated(code, *fault)
    return (('under_test.inc', code),)


@pytest.mark.parametrize('case', CASES)
def test_case(case):
    status, output = run(build('projectile_owner_gone', generated()), case)
    assert status == 0, output


@pytest.mark.parametrize('before,after,case', CONTROLS)
def test_negative_control(before, after, case):
    status, output = run(build('projectile_owner_gone', generated((before, after))), case)
    assert status == CHECK_FAILED, output
