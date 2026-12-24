"""Release manifest/press agreement, false-PASS mutations, isolation, timeout and farm cleanup."""
from argparse import Namespace
import copy
import hashlib
import json
import os
import random
from pathlib import Path
import re
import subprocess
import sys
import threading
import time

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools/pc'))
import ready_clock
import release_check as rc
import release_farm as rf


def test_release_check_requires_launcher_smoke_and_notice():
    recipe = subprocess.run(["make", "-n", "release-check"], cwd=ROOT,
                            capture_output=True, text=True, check=True).stdout
    expected = ("build/pc/pc_launcher_demo --test", "build/pc-san/pc_launcher_demo --test",
                "cmp tools/imgui/LICENSE.txt build/pc/LICENSE.imgui.txt", "tools/pc/release_check.py")
    positions = [recipe.index(step) for step in expected]
    assert positions == sorted(positions)



@pytest.fixture(autouse=True)
def no_mjs_keep(monkeypatch, tmp_path_factory):
    # m7-relproc1 F8: a test run inside an MJS job never copies its fake results into that job's folder
    monkeypatch.setenv('MML_MJS_JOBS', str(tmp_path_factory.mktemp('no-mjs-share') / 'absent'))


def entry():
    return dict(id='first', start='new_game', frames=20, presses=['pass:2 START'], evidence='documented route',
                checks=[{'pass': 20, 'facts': {'stage': 0, 'hp': 80}, 'evidence': 'documented end'}])


def manifest(tmp_path, entries=None):
    (tmp_path / 'config').mkdir(exist_ok=True)
    p = tmp_path / 'config/release_milestones.yaml'
    p.write_text(yaml.safe_dump(dict(version=1, milestones=entries or [entry()])))
    return p


def test_real_yaml_and_all_lane6_routes_agree():
    doc, warnings = rc.load()
    assert all(w.startswith('route config/pc_play_') for w in warnings)
    represented = {e['milestone'] for e in doc['milestones']}
    # the story-chain rows of the lane6 routes (m7-pcplay12; row 31 and row 33's card routes joined at P21's re-record, m7-pcplay14;
    # row 34, City Hall's raid, m7-pcplay16; row 35, the support car and Yass, m7-pcplay18; row 36, the road to stage 10's boss, m7-pcplay19;
    # row 36 also holds the woods boss legs, m7-pcplay21..26: route-woods_after_boss is the 21st route (the boss won by inputs since m7-pcplay46);
    # row 37, the way out of the pit to City Hall's license, m7-pcplay27: route-woods_exit_license is the 22nd;
    # row 38, chapter 2 to the Forest entrance and lane3's Forest leg on that card, m7-pcplay28: a card entry and a replay, no route;
    # row 33 again, the uptown attack from the unforged attack card, m7-pcplay29: route-attack_unforged is the 23rd;
    # m7-pcplay47 retired route-attack_boss, the forged card's boss leg: 22 routes)
    story = {20, 21, 24, 25, 26, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38}
    assert {n for n in represented if type(n) is int} == set(range(1, 17)) | {19} | story
    routes = [e for e in doc['milestones'] if e['id'].startswith('route-')]
    assert len(routes) == 22 and all(e['press_file'] == f"config/pc_play_{e['id'][6:]}.press" for e in routes)
    # every route entry checks its own end pass, not only a shared prefix (m7-pcplay12 review fix)
    assert all(any(c['pass'] == e['frames'] for c in e['checks']) for e in routes)
    # Every lane6 press file has a milestone (P21's re-record, m7-pcplay14). A new seg_* file of another lane may wait for its entry;
    # death_continue (swfix) and town (m7-cardframe2) have entries since m7-relcover2 (death-continue-title, town-arrival).
    foreign = {f'config/{q.name}' for q in (ROOT / 'config').glob('pc_play_seg_*.press')}
    unrepresented = {w[len('route '):-len(' has no milestone')] for w in warnings}
    # pc_play_woods_forge.press went with card-earned-road-604-survey's retirement (m7-retire5, user 2026-11-20: no loader on any revision).
    # Retained input files for retired recipes are history, not a live milestone: since m7-relcover2 they are rows of
    # config/release_retained.yaml (no warning), e.g. pc_play_forest_entrance_s65.press (kept by master's merge of lane6 at 402f4e009;
    # lane6's pc_play_forest_entrance_earned.press went in that merge, master's P-S75 forest card from card-earned-woods-license
    # replaced both).
    assert unrepresented - foreign == set()
    assert 'config/pc_play_forest_entrance_s65.press' in doc['_retained']
    by_file = {}
    for e in doc['milestones']:
        for f in e.get('press_files', [e['press_file']] if e.get('press_file') else []):
            by_file.setdefault(f['file'] if isinstance(f, dict) else f, []).append(e['id'])
    assert by_file['config/pc_play_death_continue.press'] == ['death-continue-title']
    assert by_file['config/pc_play_town.press'] == ['town-arrival']
    # m7-relcover2fix (review finding 2): Continue after GAME OVER starts from a card the game saves with no override
    live, stage00 = (next(e for e in doc['milestones'] if e['id'] == i) for i in ('stage00-live-card', 'stage00-card'))
    assert next(e for e in doc['milestones'] if e['id'] == 'death-continue-title')['start'] == 'stage00-live-card'
    assert live['start'] == 'new_game' and live['card'] == {'generate': True, 'at': 8000, 'files': 1}
    assert live['presses'] == stage00['presses'] and stage00['card']['stage'] == 0
    assert '# Inherited forges: none' in (ROOT / 'config/pc_play_death_continue.press').read_text().splitlines()
    # the card routes continue from cards their New Game routes make on this tree, not from forged or kept cards
    # (m7-pcplay13 review P1): each card entry runs a route's own press file and saves before that route's end
    by_id = {e['id']: e for e in doc['milestones']}
    card_routes = {'sub9death': 'sub9west', 'attack_card': 'attack', 'attack_robot1': 'attack', 'attack_robots': 'attack', 'attack_item': 'attack'}
    for name, source in card_routes.items():
        card = by_id[by_id[f'route-{name}']['start']]
        assert card['start'] == 'new_game' and card['card']['generate'] and card['press_file'] == f'config/pc_play_{source}.press'
        assert card['card']['at'] < by_id[f'route-{source}']['frames']
    # m7-pcplay47: card-attack-boss (the attack card's save plus eleven flags and the uptown loadout, m7-pcplay15) is retired with
    # its users: the uptown boss is won by inputs on route-attack_unforged, and the uptown loadout is forged at the Forest entrance
    # instead, after the earned chain; lane6's story routes (card-*/route-*) forge equipment only there, with no flag.
    for gone in ('card-attack-boss', 'route-attack_boss', 'recipe-road-stage10', 'card-road-stage10-604-recipe', 'card-woods-boss-604'):
        assert gone not in by_id
    assert [e['id'] for e in doc['milestones']
            if e.get('card', {}).get('equipment') and e['id'].startswith(('card-', 'route-'))] == ['card-forest-entrance']
    forest = by_id['card-forest-entrance']
    # m7-pcplay49: the life item is bought by inputs on the way (Downtown chest 5's 0x55E sold, the Life Gauge bought at the Junk
    # Shop), so the forge narrows to uptown without it; the save moves to 50684 and the Forest check sees HP 96.
    assert forest['card'] == dict(generate=True, at=50684, files=1, chain='copy', equipment='uptown_nolife')
    assert [c['facts']['hp'] for c in forest['checks']] == [33, 96, 96]
    # P-S52: City Hall now starts from the earned attack-win copy.
    assert by_id['route-cityhall_raid']['start'] == 'card-attack-unforged-win'
    assert by_id['route-car_heal_yass']['start'] == 'card-attack-unforged-win'   # P-S52: earned full raid, heal and grounded Yass transfer
    assert by_id['route-road_stage10']['start'] == 'card-attack-unforged-win'   # P-S52: earned Yass prefix and adapted road
    # m7-segroute111: stage 9 (the husband's maze) live-walked with no hit, so the attack card saves at full life (80 of 80, was 30 at
    # 90028) at 87281 (press 6291 of the file), every later press moved by -2747; route-attack is the same file to its end at 91353
    att, route = by_id['card-attack'], by_id['route-attack']
    assert att['press_file'] == route['press_file'] == 'config/pc_play_attack.press'
    assert att['card'] == dict(generate=True, at=87281, files=1) and att['frames'] == 87281 and att['press_count'] == 6291
    assert route['frames'] == 91353 and [c['pass'] for c in route['checks']] == [65608, 91353]
    by_pass = {c['pass']: c['facts'] for c in att['checks']}
    assert sorted(by_pass) == [65608, 87279] and all(f['hp'] == 80 for f in by_pass.values())
    assert all(c['facts']['hp'] == 80 for c in route['checks'])
    end = by_pass[87279]
    assert (end['stage'], end['area'], end['x'], end['y'], end['z']) == (5, 1, 5634, -1, -1599)   # the old card's pose
    # m7-pcplay21: the woods boss legs' card, the road route Continued from that card and saved into a copy of it before the route's end
    road = by_id['card-road-stage10']
    assert road['start'] == 'card-cityhall-unforged-heal' and road['card']['generate'] and road['press_file'] == 'config/pc_play_road_stage10_shop.press'
    assert road['card']['at'] < road['frames'] and not set(road['card']) - {'generate', 'at', 'files', 'chain'} and road['card']['chain'] == 'copy'
    # m7-segroute107: Yass live-walked with no hit and the stage-10 hit jumped, so the card saves at full life (80 of 80, was 32 at 30352)
    # at 30476, frame budget 30477: stage 17 after the crossing, the road in control, the old save pose two passes before, Woods trigger clear
    assert road['card']['at'] == 30476 and road['frames'] == 30477
    by_pass = {c['pass']: c['facts'] for c in road['checks']}
    assert all(f['hp'] == 80 for f in by_pass.values())
    s17, s10 = by_pass[28676], by_pass[29932]
    assert (s17['stage'], s17['x'], s17['y'], s17['z'], s17['yaw']) == (17, 768, -513, 11136, 0)
    assert (s10['stage'], s10['x'], s10['y'], s10['z'], s10['yaw']) == (10, 2944, -1537, 6400, 1024)
    pre = by_pass[30474]
    assert (pre['stage'], pre['x'], pre['y'], pre['z'], pre['yaw'], pre['flag7e1']) == (10, -1934, -1537, 9695, 1280, 0)
    assert max(by_pass) == road['card']['at'] - 2
    assert by_id['route-woods_boss_gauge']['start'] == 'card-road-stage10'   # P-S53: both phase-one routes use the earned shop card
    assert by_id['route-woods_boss_mines']['start'] == 'card-road-stage10'   # m7-pcplay22: the mine leg, the same card
    # m7-segroute55: lane6's heal chain reaches the title by inputs, so seg_ch8_card's forge (chapter 8, the maingate loadout) and
    # every leg that started from it are retired (the older Main Gate survey cards are not on that chain and stay)
    gone = {'seg_ch8_card', 'seg_ch8_terminal', 'seg_ch9_uptown', 'seg_ch9_uptown_win', 'seg_ch9_subcity1', 'seg_ch9_subcity1_card',
            'seg_street1_card', 'seg_street1_big', 'seg_street1_roofs', 'seg_street2_card', 'seg_street2', 'seg_street3_card',
            'seg_street3', 'seg_key3room', 'seg_street3_out', 'seg_stage8_card', 'seg_stage8_ruins', 'seg_stage8_maingate',
            'seg_stage8_arena', 'seg_stage8_ending'}
    assert not gone & set(by_id)
    # chapter 8 to sub-city 1 on lane6's chain (m7-segroute54): one press file from seg_ch8_heal_card, no forge, each leg a prefix
    heal = [by_id[n] for n in ('seg_ch8_heal_terminal', 'seg_ch9_heal_uptown', 'seg_ch9_heal_uptown_win', 'seg_ch9_heal_subcity1')]
    assert {e['start'] for e in heal} == {'seg_ch8_heal_card'} and len({e['press_file'] for e in heal}) == 1
    assert [e.get('press_count') for e in heal] == [791, 979, 995, None] and not any(e.get('card') for e in heal)
    # the street to the title on lane6's chain (m7-segroute55): sub-city 1's card is a copy-chained save of that same file
    hcard = by_id['seg_ch9_heal_subcity1_card']
    assert hcard['start'] == 'seg_ch8_heal_card' and hcard['card']['chain'] == 'copy' and not {'chapter', 'equipment', 'set_flags', 'clear_flags'} & set(hcard['card'])
    assert hcard['press_file'] == by_id['seg_ch9_heal_subcity1']['press_file']
    assert all(by_id[n]['start'] == 'seg_ch9_heal_subcity1_card' for n in ('seg_heal_street1_big', 'seg_heal_street1_roofs'))
    # m7-segroute55: the heal chain's street cards and its stage 8 card, each a `chain: copy` of the one before
    for n, prev in (('seg_heal_street2_card', 'seg_ch9_heal_subcity1_card'), ('seg_heal_street3_card', 'seg_heal_street2_card'),
                    ('seg_heal_stage8_card', 'seg_heal_street3_card')):
        assert by_id[n]['start'] == prev and by_id[n]['card']['chain'] == 'copy'
    # m7-segroute64: chapter 9 to sub-city 1 by inputs on lane3's chain (no forged Lake start), a live save there
    chained = by_id['seg_ch9_chained_subcity1_card']
    assert chained['start'] == 'card-ch8-chained-heal' and chained['card']['chain'] == 'copy'
    assert not {'stage', 'entry', 'pos', 'car', 'chapter', 'equipment', 'set_flags', 'clear_flags', 'player_bytes'} & set(chained['card'])
    assert chained['checks'][-1]['facts']['stage'] == 29 and chained['card']['at'] > chained['checks'][-1]['pass']
    # m7-segroute66: sub-city 1's streets, key rooms and stage 8 by inputs on the same chain, each card saved live
    prev = 'seg_ch9_chained_subcity1_card'
    for n, stage in (('seg_ch9_chained_street2_card', 29), ('seg_ch9_chained_street3_card', 29), ('seg_ch9_chained_stage8_card', 8)):
        e = by_id[n]
        assert e['start'] == prev and e['card']['chain'] == 'copy', n
        assert not {'stage', 'entry', 'pos', 'car', 'chapter', 'equipment', 'set_flags', 'clear_flags', 'player_bytes'} & set(e['card']), n
        assert e['checks'][-1]['facts']['stage'] == stage and e['card']['at'] > e['checks'][-1]['pass'], n
        prev = n
    assert by_id['seg_ch9_chained_stage8_card']['checks'][-1]['facts']['chapter'] == 10
    mg = by_id['seg_ch9_chained_maingate']   # and on to the Main Gate's phase 1, no card (the fight is not won on this chain)
    assert mg['start'] == 'seg_ch9_chained_stage8_card' and 'card' not in mg
    assert mg['checks'][-1]['facts']['stage'] == 26 and mg['checks'][-1]['facts']['area'] == 15 and mg['checks'][-1]['pass'] <= mg['frames']
    # m7-segroute68: the same chain's phase 1 won (maingate's presses first), to phase 2's start, no card
    p1 = by_id['seg_ch9_chained_phase1']
    # m7-segroute90: the sale line's phase-1 legs are retired (they lost from life 112); the mb line reaches the title
    assert not {'seg_ch9_chained_sale_phase1', 'seg_ch9_chained_sale_phase1b'} & set(by_id)
    assert p1['start'] == 'seg_ch9_chained_stage8_card' and 'card' not in p1
    assert p1['_presses'][:len(mg['_presses'])] == mg['_presses'] and len(p1['_presses']) > len(mg['_presses'])
    assert p1['checks'][-1]['facts']['area'] == 15 and p1['checks'][-1]['pass'] < p1['frames']
    # m7-segroute90: the same chain re-rooted on lane6's earned Clozer boss card, every card a live `chain: copy` save
    prev = 'pcplay_chained_clozer_boss_card'
    for n, stage in (('seg_clozer_boss_console_card', 19), ('seg_ch8_clozer_heal_card', 25), ('seg_ch9_clozer_subcity1_card', 29),
                     ('seg_ch9_clozer_street2_card', 29), ('seg_ch9_clozer_street3_card', 29), ('seg_ch9_clozer_stage8_card', 8),
                     ('seg_ch9_clozer_mb_maingate_card', 26)):
        e = by_id[n]
        assert e['start'] == prev and e['card']['chain'] == 'copy', n
        assert not {'stage', 'entry', 'pos', 'car', 'chapter', 'equipment', 'set_flags', 'clear_flags', 'player_bytes'} & set(e['card']), n
        assert e['checks'][-1]['facts']['stage'] == stage and e['card']['at'] > e['checks'][-1]['pass'], n
        prev = n
    assert by_id['seg_ch9_clozer_stage8_card']['checks'][-1]['facts']['chapter'] == 10
    assert by_id['seg_ch9_clozer_mb_maingate_card']['checks'][-1]['facts']['wsel'] == 2
    assert by_id['seg_ch9_clozer_street3_card']['press_file'] == by_id['seg_ch9_chained_street3_card']['press_file']
    # m7-segroute64: the heal chain's cards after chapter 8 save live, with no stage, entry or position override
    for n in ('seg_ch8_heal_card', 'seg_ch9_heal_subcity1_card', 'seg_heal_street2_card', 'seg_heal_street3_card', 'seg_heal_stage8_card'):
        assert not {'stage', 'entry', 'pos', 'car'} & set(by_id[n]['card']), n
    # m7-segroute55: from the heal chain's stage 8 card to the title by inputs, checked at the title
    end = by_id['seg_heal_stage8_ending']
    assert end['start'] == 'seg_heal_stage8_card' and 'card' not in end and end['checks'][-1]['facts']['stage'] == 1
    assert {n for n in represented if isinstance(n, str)} == {
        'seg_earned_ch9_heal_terminal',
        'seg_earned_ch9_uptown',
        'seg_lake_earned_life_clozer_city_heal',
        'seg_lake_earned_machine_buster',   # m7-pcplay56
        'seg_lake_earned_mb_ruins',   # m7-pcplay57
        'seg_lake_earned_mb_key1',   # m7-pcplay57
        'seg_lake_earned_mb_key2',   # m7-pcplay57
        'seg_lake_earned_mb_key2_home',   # m7-pcplay57
        'seg_lake_earned_mb_key3',   # m7-pcplay57
        'seg_lake_earned_mb_gate',   # m7-pcplay57
        'seg_lake_earned_mb_boss_won',   # m7-pcplay57
        'seg_lake_earned_mb_takeoff',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_area5',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_area9',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_key535',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_generator',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_guidance_flutter',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_active_flutter',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_key534',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_roof',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_boss',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_console_area4',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_console',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_air_first',   # m7-pcplay57
        'seg_lake_earned_mb_clozer_air_win',   # m7-pcplay57
        'seg_lake_earned_mb_city_gauge',   # m7-pcplay58 (replaces m7-pcplay57's seg_lake_earned_mb_clozer_city_heal)
        'seg_lake_earned_mb_uptown_win',   # m7-pcplay58
        'seg_lake_earned_mb_subcity1',   # m7-pcplay58
        'seg_lake_earned_mb_street1_foes', 'seg_lake_earned_mb_street1_roofa', 'seg_lake_earned_mb_street1_roofb',   # m7-pcplay59
        'seg_lake_earned_mb_street1_buster', 'seg_lake_earned_mb_street1_buster_roofs_ab', 'seg_lake_earned_mb_street1_roofc',   # m7-pcplay60
        'seg_lake_earned_mb_street2', 'seg_lake_earned_mb_street3',   # m7-pcplay60
        'seg_lake_earned_mb_street3_train',   # m7-pcplay61
        'seg_lake_earned_mb_street3_engine', 'seg_lake_earned_mb_street3_engine0',   # m7-pcplay62
        'seg_lake_earned_mb_street3_clear', 'seg_lake_earned_mb_key3room', 'seg_lake_earned_mb_street3_out',   # m7-pcplay63
        'seg_lake_earned_mb_junkshop', 'seg_lake_earned_mb_maingate_entry',   # m7-pcplay64
        'seg_lake_earned_mb_maingate_area1', 'seg_lake_earned_mb_maingate_area2', 'seg_lake_earned_mb_maingate_door',   # m7-pcplay65
        'seg_lake_earned_mb_maingate_entry_blaster', 'seg_lake_earned_mb_maingate_door_blaster',  # m7-segroute99
        'seg_lake_earned_mb_maingate_omega_gauge', 'seg_lake_earned_mb_maingate_door_omega',  # m7-segroute100
        'seg_lake_earned_mb_maingate_omega_mb_won',  # m7-segroute102
        'seg_lake_earned_mb_maingate_omega_through',  # m7-segroute105 (replaces m7-segroute104's ending leg)
        'seg_lake_earned_mb_maingate_arena',   # m7-pcplay65
        'seg_lake_earned_mb_maingate_phase1',   # m7-segroute98
        'seg_lake_earned_mb_maingate_phase1_life64',   # m7-segroute101
        'seg_lake_earned_mb_maingate_mb_won',   # m7-segroute103
        'seg_lake_earned_mb_maingate_through',   # m7-segroute110 (replaces m7-segroute108's ending leg)
        'seg_lake_earned_mb_city_gauge_machine',   # m7-pcplay58
        'seg_lake_earned_mb_heal_terminal_machine',   # m7-pcplay58
        'seg_lake_earned_mb_heal_terminal',   # m7-pcplay57
        'seg_lake_earned_life_clozer_air_win',
        'seg_lake_earned_life_clozer_air_first',
        'seg_lake_earned_life_clozer_console',
        'seg_lake_earned_life_clozer_boss',
        'seg_lake_earned_life_clozer_roof',
        'seg_lake_earned_life_clozer_key534',
        'seg_lake_earned_life_clozer_active_flutter',
        'seg_lake_earned_life_clozer_guidance_flutter',
        'seg_lake_earned_life_clozer_generator',
        'seg_lake_earned_life_clozer_key535',
        'seg_lake_earned_life_clozer_area9',
        'seg_lake_earned_life_clozer_area5',
        'seg_lake_earned_life_takeoff',
        'seg_lake_earned_life_boss_won',
        'seg_lake_earned_life_gate',
        'seg_clozer_chained_air_buster_win', 'card-ch8-chained',
        'seg_ch8_chained_city_walk', 'card-ch8-chained-heal',
        'seg_lake_earned_life_ruins', 'seg_lake_earned_life_key1', 'seg_lake_earned_life_key2', 'seg_lake_earned_life_key2_home', 'seg_lake_earned_life_key3',
        'seg_lake_earned_boats_won', 'seg_lake_earned_ruins', 'seg_lake_earned_pair_takeoff', 'seg_lake_earned_boat1_card', 'seg_lake_earned_range_takeoff', 'seg_lake_earned_takeoff', 'seg_lake_earned_boat1', 'seg_lake_card', 'seg_lake_workshop', 'seg_lake_dock',
        'seg_lake_cardon_card', 'seg_lake_boat', 'seg_lake_battle', 'seg_lake_waves',
        'seg_lake_key_card', 'seg_lake_key', 'seg_lake_boss_card', 'seg_lake_boss',
        'seg_lake_takeoff_card', 'seg_lake_takeoff', 'card-clozer-chained-key535', 'card-clozer-chained-keys535-534', 'seg_clozer_console_chain', 'seg_clozer_area3_door', 'seg_clozer_key535', 'seg_clozer_key534', 'seg_lake_takeoff_join_card', 'seg_clozer_two_keys', 'seg_clozer_boss', 'seg_clozer_boss_card', 'seg_clozer_console_join_card', 'seg_clozer_console_keys', 'seg_clozer_air_battle_win', 'seg_ch8_city_walk', 'seg_clozer_generator', 'seg_clozer_gen_console_join_card', 'seg_clozer_flutter_return', 'seg_clozer_way_back', 'seg_clozer_way_back_air_win', 'seg_ch8_heal_card', 'seg_air_battle_card', 'seg_air_battle_win', 'card-clozer-chained-console-join', 'card-clozer-chained-gen-boss-join', 'card-clozer-chained-gen-console-join', 'seg_clozer_chained_air_battle', 'seg_clozer_chained_boss', 'seg_clozer_chained_console_keys', 'seg_clozer_chained_flutter_return', 'seg_clozer_chained_generator', 'card-clozer-chained-boss', 'seg_clozer_air_buster_boundary',
        'seg_clozer_gen_flutter', 'seg_clozer_flutter_buster', 'seg_clozer_down_panel', 'seg_clozer_ledge_lift',   # m7-pcplay43
        'pcplay_chained_clozer_raised_walk', 'pcplay_chained_clozer_boss', 'pcplay_chained_clozer_boss_card',   # m7-pcplay48
        'museum-open',   # m7-pcplay51
        'museum-open-earned',   # m7-stagecover3
        'jump-springs-earned',   # m7-pcplay52
        'seg_cardon_yellow_card', 'seg_cardon_yellow_finish',
        'seg_forest_chapter2_card', 'seg_forest_chapter3', 'seg_forest_cardon_chapter3', 'seg_cardon_battle_first', 'seg_cardon_battle_win',
        'seg_cardon_underground_entry', 'seg_cardon_key1_approach',
        'card_earned_ch9_uptown_win', 'card_earned_ch9_subcity1',
        'seg_clozer_boss_console_card', 'seg_ch8_clozer_heal_card', 'seg_ch9_clozer_subcity1_card', 'seg_ch9_clozer_street2_card',
        'seg_ch9_clozer_street3_card', 'seg_ch9_clozer_stage8_card', 'seg_ch9_clozer_mb_maingate_card', 'seg_ch9_clozer_mb_dodge_phase1', 'seg_ch9_clozer_mb_ending', 'seg_ch9_earned_uptown', 'seg_ch9_mb_detour',
        'seg_ch9_chained_subcity1_card', 'seg_ch9_chained_street2_card', 'seg_ch9_chained_street3_card', 'seg_ch9_chained_stage8_card', 'seg_ch9_chained_maingate', 'seg_ch9_chained_phase1', 'seg_ch9_chained_sale_maingate', 'seg_ch9_chained_mb_maingate_card', 'seg_ch9_chained_mb_phase1', 'seg_ch9_chained_mb_dodge_phase1', 'seg_ch9_chained_mb_ending',
        'seg_ch8_heal_terminal', 'seg_ch9_heal_uptown', 'seg_ch9_heal_uptown_win', 'seg_ch9_heal_subcity1', 'seg_ch9_heal_subcity1_card', 'seg_heal_street1_big', 'seg_heal_street1_roofs', 'seg_heal_street2_card', 'seg_heal_street3_card', 'seg_heal_stage8_card', 'seg_heal_stage8_ending',
        'seg_cardon_healthy_entry', 'seg_cardon_console_intro', 'seg_cardon_area1_entry', 'seg_cardon_area2_entry', 'seg_cardon_area2_health', 'seg_cardon_healthy_ramp', 'seg_cardon_switch1', 'seg_cardon_middle_gap', 'seg_cardon_north_stairs', 'seg_cardon_spring_set', 'seg_cardon_key1', 'seg_cardon_key2', 'seg_cardon_key3', 'seg_cardon_chained', 'seg_cardon_earned_arrival', 'seg_cardon_earned_keys',
        'seg_lake_pickup1_card', 'seg_lake_pickup1',
        'seg_lake_pickup2_card', 'seg_lake_pickup2',
        'seg_lake_pickup3_card', 'seg_lake_pickup3',
        'seg_lake_allkeys_card', 'seg_lake_allkeys',
        'seg_lake_bosskill_card', 'seg_lake_bosskill',
        'seg_lake_boatwin_card', 'seg_lake_boatwin',
        'seg_lake_return_card', 'seg_lake_return',
        'seg_lake_chained', 'seg_flutter_clozer_chained', 'card-clozer-chained-area5',
        'seg_maingate_card',
        'seg_maingate_eq_card',
        'seg_maingate_front_card',
        'seg_maingate_front2_card',
        'seg_maingate',
        'seg_maingate_fight',
        'seg_maingate_win',
        'seg_maingate_phase2',
        'seg_maingate_phase2_win',
        'seg_maingate_front',
        'seg_maingate_front2',
        'seg_clozer_card',
        'seg_clozer_jump_card',
        'seg_clozer_approach',
        'seg_clozer_return_road',
        'seg_clozer_ruins_entry',
        'seg_clozer_yass_entry',
        'seg_clozer_cityhall_entry',
        'seg_clozer_downtown_entry',
        'seg_clozer_market_entry',
        'seg_clozer_forest_entry',
        'seg_clozer_cardon_front',
        'seg_clozer_cardon_inner',
        'seg_clozer_cardon_area1',
        'seg_clozer_cardon_area2',
        'seg_clozer_jump_ledge',
    }
    long = next(e for e in doc['milestones'] if e['id'] == 'long-play')
    assert len(long['_presses']) == 80176
    assert hashlib.sha256(rc.pressscript.format_script(long['_presses']).encode()).hexdigest() == long['input_sha256']
    # Captured inputs stay beneath the per-file hygiene cap; no hidden dependence on another worktree.
    assert all((ROOT / f).stat().st_size < 512 * 1024 for f in long['press_files'])
    assert len([e for e in doc['milestones'] if e['id'].endswith('-continue') and e['id'].startswith('stage')]) == 31
    for e in doc['milestones']:
        for p in e['_presses']:
            if p['spec'].startswith('pass:'):
                assert int(p['spec'][5:]) <= e['frames']
        assert e.get('checks') or e.get('windows') or e.get('card')


def test_release_checklist_categories_are_checked_not_only_reached():
    # m7-relcover1: docs/pc-playthrough.md "Release checklist coverage": the fights, reset, attract and death checks each
    # entry carries (exact press file, frames and checks); a weakened check fails here before a release run could hide it
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}

    def facts(name):
        return {c['pass']: c['facts'] for c in by_id[name]['checks']}

    ff = by_id['first-fights']
    assert (ff['press_file'], ff['frames']) == ('config/pc_play_area2.press', 4400)
    f = facts('first-fights')
    assert f[1400]['zenny_raw'] == 0 and f[1700] == {'stage': 0, 'area': 1, 'hp': 80, 'zenny_raw': 20}
    assert f[4400] == {'stage': 0, 'area': 2, 'hp': 80, 'zenny_raw': 20}
    rs = by_id['reset-attract-second-game']
    assert (rs['press_file'], rs['frames']) == ('config/pc_r5_bgm.press', 40000)
    f = facts('reset-attract-second-game')
    assert sorted(f) == [10800, 11500, 12110, 13000, 13500, 14725, 40000]
    assert f[10800] == {'stage': 0, 'win': 19, 'area': 1, 'gmode': 3, 'hp': 80}
    assert f[11500] == {'stage': 0, 'gmode': 4, 'hp': 0}
    assert f[13000] == {'stage': 7, 'win': 26, 'area': 2} and f[13500] == {'stage': 7, 'win': 26, 'area': 4}
    sd = by_id['route-sub9death']
    assert (sd['press_file'], sd['frames'], sd['start']) == ('config/pc_play_sub9death.press', 99500, 'card-sub9west')
    f = facts('route-sub9death')
    assert sorted(f)[:2] == [93000, 94100]
    assert f[93000] == {'stage': 9, 'win': 28, 'area': 1, 'gmode': 3, 'hp': 0}
    assert f[94100] == {'stage': 9, 'gmode': 9, 'step': 6}
    # death then the title (row 13) and the generated card's Continue (row 14) stay checked as before
    assert facts('death-gameover-title')[3200] == {'gmode': 9, 'step': 6}
    assert by_id['stage00-card']['card']['generate'] and by_id['stage00-continue']['windows'] == [19]


def test_route_with_a_short_hold_loads(tmp_path):
    # pc_game takes a 1-pass hold; the routes after flutter2 carry m7-pcplay7's `UP,3` (m7-pcplay12)
    e = entry()
    del e['presses']
    e['press_file'] = 'config/pc_play_short.press'
    p = manifest(tmp_path, [e])
    (tmp_path / 'config/pc_play_short.press').write_text('pass:2 UP,3\npass:6 CROSS,1\n')
    doc, warnings = rc.load(p, tmp_path)
    assert warnings == []
    assert [x['hold'] for x in doc['milestones'][0]['_presses']] == [3, 1]
    assert rc.pressscript.format_script(doc['milestones'][0]['_presses'], min_hold=rc.MIN_HOLD).splitlines() == ['pass:2 UP,3', 'pass:6 CROSS,1']


def test_new_route_warns_but_still_loads(tmp_path):
    p = manifest(tmp_path)
    (tmp_path / 'config/pc_play_future.press').write_text('pass:1 START\n')
    doc, warnings = rc.load(p, tmp_path)
    assert len(doc['milestones']) == 1
    assert warnings == ['route config/pc_play_future.press has no milestone']


def test_new_route_warning_keeps_success_exit(tmp_path, monkeypatch, capsys):
    p = manifest(tmp_path)
    (tmp_path / 'config/pc_play_future.press').write_text('pass:1 START\n')
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc, 'run_local', lambda *args: 0)
    monkeypatch.setattr(rc, 'check_timing_option', lambda *args: None)
    # the fixture has no charged overlay: the pre-2026-12-01 run (m7-cdcharge5 made the charged one the default)
    assert rc.main(['--config', str(p), '--no-build', '--program', sys.executable, '--no-stage-setup-charge']) == 0
    assert 'WARN route config/pc_play_future.press' in capsys.readouterr().out


@pytest.mark.parametrize('mutate', [
    lambda e: e.update(frames=0),
    lambda e: e.update(start='missing'),
    lambda e: e.update(press_file='../foreign.press'),
    lambda e: e.update(press_count=2),
    lambda e: e.update(input_sha256='bad'),
    lambda e: e['checks'][0].update(facts={'bogus': 3}),
    lambda e: e['checks'][0].update(facts={'hp': [80, 70]}),
    lambda e: e['checks'][0].update(evidence=''),
    lambda e: e['checks'][0].update(pass_=21, **{'pass': 21}),
    lambda e: e.update(card={'generate': True, 'at': 19, 'files': 1}),
    lambda e: e.update(card={'generate': True, 'at': 0, 'files': 1}),
    lambda e: e.update(card={'generate': True, 'at': 21, 'files': 1}),
    lambda e: e.update(card={'generate': True, 'at': 20, 'files': 16}),
])
def test_bad_expectation_is_setup_error(tmp_path, mutate):
    e = entry()
    mutate(e)
    with pytest.raises(ValueError):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_dependency_must_produce_card(tmp_path):
    e = entry()
    other = {**entry(), 'id': 'second', 'start': 'first'}
    with pytest.raises(ValueError, match='produces no card'):
        rc.load(manifest(tmp_path, [e, other]), tmp_path)


@pytest.mark.parametrize('chapter', [-1, 128, True, '4'])
def test_survey_chapter_rejects_invalid_value(tmp_path, chapter):
    e = entry()
    e['card'] = dict(generate=True, at=20, files=1, chapter=chapter)
    e['checks'] = []
    with pytest.raises(ValueError, match='chapter'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_survey_chapter_requires_generator(tmp_path):
    e = entry()
    e['card'] = dict(files=1, chapter=4)
    with pytest.raises(ValueError, match='chapter'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


@pytest.mark.parametrize('preset', ['unknown', None, [], True])
def test_survey_equipment_rejects_invalid_presets(tmp_path, preset):
    e = entry()
    e['card'] = dict(generate=True, at=20, files=1, equipment=preset)
    e['checks'] = []
    with pytest.raises(ValueError, match='equipment'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_survey_equipment_requires_generator(tmp_path):
    e = entry()
    e['card'] = dict(files=1, equipment='maingate')
    with pytest.raises(ValueError, match='equipment'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


@pytest.mark.parametrize('flags', [[-1], [2048], [True], ['30'], [30, 30], 30, None])
@pytest.mark.parametrize('key', ['set_flags', 'clear_flags'])
def test_survey_flags_reject_invalid_values(tmp_path, flags, key):
    e = entry()
    e['card'] = dict(generate=True, at=20, files=1, **{key: flags})
    e['checks'] = []
    with pytest.raises(ValueError, match=key):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_survey_flags_require_generator_and_disjoint_operations(tmp_path):
    e = entry()
    e['card'] = dict(files=1, set_flags=[30])
    with pytest.raises(ValueError, match='set_flags'):
        rc.load(manifest(tmp_path, [e]), tmp_path)
    e['card'].update(generate=True, at=20, clear_flags=[30])
    e['checks'] = []
    with pytest.raises(ValueError, match='both set and cleared'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


@pytest.mark.parametrize('card', [dict(files=1, equipment='maingate'), dict(files=1, equipment='uptown'),
                                  dict(generate=True, at=20, files=1, equipment='nope')])
def test_survey_equipment_requires_generator_and_preset(tmp_path, card):
    e = entry()
    e['card'] = card
    e['checks'] = []
    with pytest.raises(ValueError, match='equipment'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_generated_survey_card_forges_equipment_from_the_executable(isolated, monkeypatch):
    # m7-segroute20: the maingate loadout; synthetic tables stand in for the user's executable
    root, work, e = isolated
    e['card'] = dict(generate=True, at=20, files=1, chapter=8, equipment='maingate')
    e['checks'] = []
    table = bytes(b for r in range(32) for b in (0, 0, 0, 0, r & 7, r >> 3, 1, 2))
    seen = []
    monkeypatch.setattr(rc, 'equipment_tables', lambda exe=None: seen.append(exe) or (table, lambda slot, level: 0x100 * slot + level))
    path = root / 'build/pc/cards/mg.mcd'
    path.parent.mkdir(parents=True)
    card = bytearray(131072)
    card[128:132] = (0x51).to_bytes(4, 'little')
    card[138:158] = b'BASLUS-00603-DASH00\0'
    card[8192:8192 + rc.savesum_check.IMAGE] = rc.savesum_check.seal(bytes(rc.savesum_check.IMAGE))
    program = fake_program(root, 'pc_game: press 1 pass:2 START down at pass=2\npc_game: saved card result 0')
    program.write_text(program.read_text().replace('print(lines, flush=True)',
                      f'Path({str(path)!r}).write_bytes({bytes(card)!r})\nprint(lines, flush=True)'))
    a = args(program)
    a.exe = root / 'ROCK_NEO.EXE'
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(e, a, work, {'first': path}, guard)
    assert result['pass'], result
    assert seen == [a.exe]
    image = path.read_bytes()[8192:8192 + rc.savesum_check.IMAGE]
    for f in (*rc.story_card.EQUIPMENT['maingate']['parts'], 0x526, 0x523, 0x53A):
        assert rc.story_card.flag_value(image, f), hex(f)
    assert rc.card_error(path, 1) is None


def test_farm_job_uploads_the_executable_only_for_equipment():
    a = args(ROOT / 'build/pc/pc_game')
    assert '--exe' not in rf.script(a, '--chd')
    text = rf.script(a, '--chd', exe=True)
    assert '--exe ../ROCK_NEO.EXE' in text
    assert subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0
    doc = dict(milestones=[entry(), {**entry(), 'card': dict(generate=True, at=20, files=1, equipment='maingate')}])
    assert rc.uses_equipment(doc) and not rc.uses_equipment(dict(milestones=[entry()]))


def test_generated_survey_card_gets_its_equipment(isolated, monkeypatch):
    root, work, e = isolated
    e['card'] = dict(generate=True, at=20, files=1, set_flags=[30], equipment='uptown')
    e['checks'] = []
    path = root / 'build/pc/cards/boss.mcd'
    path.parent.mkdir(parents=True)
    card = bytearray(131072)
    card[128:132] = (0x51).to_bytes(4, 'little')
    card[138:158] = b'BASLUS-00603-DASH00\0'
    image = bytearray(rc.savesum_check.IMAGE)
    image[0x1CC:0x1D0] = (80).to_bytes(2, 'little') * 2
    card[8192:8192 + rc.savesum_check.IMAGE] = rc.savesum_check.seal(bytes(image))
    monkeypatch.setattr(rc, 'equipment_tables', lambda exe=None: (bytes(256), None))   # synthetic parts table, no executable
    program = fake_program(root, 'pc_game: press 1 pass:2 START down at pass=2\npc_game: saved card result 0')
    program.write_text(program.read_text().replace('print(lines, flush=True)',
                      f'Path({str(path)!r}).write_bytes({bytes(card)!r})\nprint(lines, flush=True)'))
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(e, args(program), work, {'first': path}, guard)
    assert result['pass'], result
    image = path.read_bytes()[8192:8192 + rc.savesum_check.IMAGE]
    assert rc.story_card.flag_value(image, 30) and rc.story_card.flag_value(image, 0x53A)
    assert int.from_bytes(image[0x1CC:0x1CE], 'little') == 96 and image[0x1D6] == 3
    assert rc.card_error(path, 1) is None
    assert result['card_sha256'] == hashlib.sha256(path.read_bytes()).hexdigest()       # the forged card as it was left


@pytest.mark.parametrize('equipment', [None, 'maingate'])
def test_generated_survey_card_is_forged_and_resealed_before_success(isolated, monkeypatch, equipment):
    root, work, e = isolated
    e['card'] = dict(generate=True, at=20, files=1, chapter=4, set_flags=[30], clear_flags=[49], player_bytes={0x16A: 7})
    if equipment:
        e['card']['equipment'] = equipment
        exe = root / 'own.exe'
        exe.write_bytes(b'own executable fixture')
        monkeypatch.setattr(rc.story_card, 'MAIN_EXE', exe)
        monkeypatch.setattr(rc.story_card, 'parts_table', lambda data: bytes(256) if data == exe.read_bytes() else None)
        monkeypatch.setattr(rc.story_card, 'slot_energy', lambda data, slot, level: 1234 if (data == exe.read_bytes() and slot == 13 and level == 3) else 0)
    e['checks'] = []
    path = root / 'build/pc/cards/lake.mcd'
    path.parent.mkdir(parents=True)
    card = bytearray(131072)
    card[128:132] = (0x51).to_bytes(4, 'little')
    card[138:158] = b'BASLUS-00603-DASH00\0'
    card[8192:8192 + rc.savesum_check.IMAGE] = rc.savesum_check.seal(bytes(rc.savesum_check.IMAGE))
    card = rc.story_card.forge(card, sets=[49])
    program = fake_program(root, 'pc_game: press 1 pass:2 START down at pass=2\npc_game: saved card result 0')
    # The subprocess writes the generated card, just as pc_game's save-at does.
    program.write_text(program.read_text().replace('print(lines, flush=True)',
                      f'Path({str(path)!r}).write_bytes({bytes(card)!r})\nprint(lines, flush=True)'))
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(e, args(program), work, {'first': path}, guard)
    assert result['pass'], result
    assert path.read_bytes()[8192 + 0x196:8192 + 0x198] == b'\x04\x04'
    image = path.read_bytes()[8192:8192 + rc.savesum_check.IMAGE]
    assert rc.story_card.flag_value(image, 30)
    assert not rc.story_card.flag_value(image, 49)
    assert image[rc.story_card.PLAYER_BYTES[0x16A]] == 7
    if equipment:
        assert rc.story_card.flag_value(image, 0x523)
        assert image[rc.story_card.EQUIPPED:rc.story_card.EQUIPPED + 3] == bytes([3, 6, 21])
        assert int.from_bytes(image[rc.story_card.SLOTS + 13 * 8 + 6:rc.story_card.SLOTS + 13 * 8 + 8], 'little') == 1234
    assert rc.card_error(path, 1) is None
    # A corrupt generator must not be hidden by resealing a story edit.
    program.write_text(program.read_text().replace(repr(bytes(card)), repr(bytes(131072))))
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(e, args(program), work, {'first': path}, guard)
    assert not result['pass']


def test_fact_missing_and_wrong_mutants_fail():
    checks = entry()['checks']
    assert rc.wrong_fact(checks, 'S pass=20 stage=0 hp=80\n') is None
    assert 'hp=70' in rc.wrong_fact(checks, 'S pass=20 stage=0 hp=70\n')
    assert 'missing state probe' in rc.wrong_fact(checks, '')
    checks[0]['facts'] = {'x': [-16, 16]}
    assert rc.wrong_fact(checks, 'S pass=20 x=-16\n') is None
    assert 'x=17' in rc.wrong_fact(checks, 'S pass=20 x=17\n')
    with pytest.raises(ValueError, match='duplicate probe'):
        rc.samples('S pass=20 hp=80\nS pass=20 hp=80\n')


def args(program):
    # 60 s, not 1 s: the fake programs start a Python under `nice -n 19`, which a loaded host can delay past a second, and only
    # test_timeout_kills_even_forked_descendant is about the timeout (it sets its own); a fake that finishes returns at once (m7-pcplay55)
    return Namespace(program=program, cue=None, chd=None, cd_timing='off', jobs=2, timeout=60)


@pytest.fixture
def isolated(tmp_path, monkeypatch):
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc.gr, 'disc_args', lambda *args: ['--cue', 'fake.cue'])
    work = tmp_path / 'work'
    work.mkdir()
    e = entry()
    e['_presses'] = rc.pressscript.parse_script('\n'.join(e['presses']))
    return tmp_path, work, e


def fake_program(root, lines, code=0):
    p = root / 'fake'
    p.write_text('#!/usr/bin/env python3\nimport sys\nfrom pathlib import Path\n'
                 f'lines={lines!r}\n'
                 'if "--jev-log" in sys.argv:\n'
                 ' Path(sys.argv[sys.argv.index("--jev-log")+1]).write_text("\\n".join(s for s in lines.splitlines() if s.startswith("S ")))\n'
                 f'print(lines, flush=True)\nraise SystemExit({code})\n')
    p.chmod(0o700)
    return p


GOOD = 'pc_game: press 1 pass:2 START down at pass=2\nS pass=20 stage=0 hp=80\npc_game: frames 20 reached'


def test_results_are_kept_in_the_mjs_job_folder(isolated, tmp_path_factory, capsys, monkeypatch):
    # m7-relproc1 F8: MJS keeps <share>/jobs/<id>/ after the job, not its scratch: the run's results.json is copied there
    root, _, e = isolated
    monkeypatch.setenv('MML_RELEASE_REVISION', 'a' * 40)
    share = tmp_path_factory.mktemp('share')
    (share / '261202-000000-abcdef').mkdir()
    monkeypatch.setenv('MML_MJS_JOBS', str(share))
    path = manifest(root)
    charged_overlay(root, [])
    doc, _ = rc.load(path, root, charged=True)
    monkeypatch.delenv('MJS_JOB_ID', raising=False)
    assert rc.run_local(doc, args(fake_program(root, GOOD))) == 0
    assert 'release-check: kept' not in capsys.readouterr().out and not list(share.rglob('results.json'))
    monkeypatch.setenv('MJS_JOB_ID', '261202-000000-abcdef')
    assert rc.run_local(doc, args(fake_program(root, GOOD))) == 0
    out = capsys.readouterr().out
    evidence = root / re.search(r'release-check: evidence (\S+)', out).group(1)
    kept = Path(re.search(r'release-check: kept (\S+)', out).group(1))
    assert kept == share / '261202-000000-abcdef/release-check' / evidence.parent.name / 'results.json'
    assert kept.read_bytes() == evidence.read_bytes() and json.loads(kept.read_text())['results'][0]['pass']


@pytest.mark.parametrize('text, code', [(GOOD, 0), (GOOD.replace('hp=80', 'hp=70'), 1)])
def test_a_local_run_tells_its_folder_beside_its_exit_code(isolated, capsys, monkeypatch, text, code):
    root = isolated[0]
    monkeypatch.setenv('MML_RELEASE_REVISION', 'a' * 40)
    path = manifest(root)
    charged_overlay(root, [])
    doc, _ = rc.load(path, root, charged=True)
    a = args(fake_program(root, text))
    assert rc.run_local(doc, a) == code
    capsys.readouterr()
    made = []
    assert rc.run_local(doc, a, made) == code
    folder, = made
    assert f'release-check: evidence {folder.relative_to(root)}/results.json' in capsys.readouterr().out
    assert len(list((root / 'build/pc/release-check').glob('run-*'))) == 2


def test_data_root_follows_the_program(isolated, tmp_path_factory):
    # m7-relproc1 F2: the developer pc_game confines to the checkout's build/, a release build to its own folder's build/
    root = isolated[0]
    other = tmp_path_factory.mktemp('checkout')
    assert rc.data_root(root / 'build/pc/pc_game') == root
    assert rc.data_root(root / 'build/pc/release/pc_game') == root / 'build/pc/release'
    assert rc.data_root(other / 'unpacked/pc_game') == other / 'unpacked'
    assert rc.data_root(other / 'build/pc/pc_game') == other


def test_release_program_outside_the_checkout_runs_in_its_own_build(isolated, tmp_path_factory, capsys, monkeypatch):
    # m7-relproc1 F2 (rehearsal: `--jev-log: not under the repository's build/ directory`): the unpacked release pc_game's run folder
    # and cards lie under <program dir>/build/, and results.json is collected there
    root, _, e = isolated
    monkeypatch.setenv('MML_RELEASE_REVISION', 'a' * 40)   # the tmp root is no git checkout
    outside = tmp_path_factory.mktemp('unpacked')
    program = fake_program(outside, GOOD)
    text = program.read_text().replace('if "--jev-log" in sys.argv:\n',
                                       'if "--jev-log" in sys.argv:\n'
                                       ' assert Path(sys.argv[sys.argv.index("--jev-log")+1]).resolve().is_relative_to('
                                       f'{str(outside.resolve() / "build")!r}), "not under the program\'s build/"\n')
    program.write_text(text)
    path = manifest(root)
    charged_overlay(root, [])
    doc, _ = rc.load(path, root, charged=True)
    assert rc.run_local(doc, args(program)) == 0
    out = capsys.readouterr().out
    evidence = Path(re.search(r'release-check: evidence (\S+)', out).group(1))
    assert evidence.is_file() and evidence.is_relative_to(outside / 'build/pc/release-check')
    assert json.loads(evidence.read_text())['results'][0]['pass']
    assert not (root / 'build/pc/release-check').exists()


@pytest.mark.parametrize('text, code, expected', [
    (GOOD, 0, True),
    (GOOD.replace('hp=80', 'hp=70'), 0, False),
    (GOOD.replace('press 1 ', 'press 0 '), 0, False),
    (GOOD.replace('frames 20 reached', 'frames 19 reached'), 0, False),
    (GOOD, 1, False),
    (GOOD.replace('S pass=20', 'other pass=20'), 0, False),
])
def test_actual_subprocess_false_pass_mutants(isolated, text, code, expected):
    root, work, e = isolated
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, text, code)), work, {}, guard)
    assert r['pass'] is expected


def test_results_bind_each_entry_to_its_start_card_and_its_own_card(isolated):
    # m7-e7retire1fix: each row records the sha256 of the card it started from (and, with a card, of the card it left), which
    # tools/statecmp.py's pieces ruling checks against the new card; a New Game entry records neither
    root, work, e = isolated
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, GOOD)), work, {}, guard)
    assert r['pass'] and 'start_card_sha256' not in r and 'card_sha256' not in r
    parent = root / 'build/pc/cards/parent.mcd'
    parent.parent.mkdir(parents=True, exist_ok=True)
    parent.write_bytes(b'the parent card' * 64)
    e['start'] = 'parent'
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, GOOD)), work, {'parent': parent}, guard)
    assert r['pass'], r
    assert r['start_card_sha256'] == hashlib.sha256(parent.read_bytes()).hexdigest() and 'card_sha256' not in r
    parent.unlink()                                                      # a missing parent card records None, never a stale digest
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, GOOD)), work, {'parent': parent}, guard)
    assert r['start_card_sha256'] is None


def test_farm_script_keeps_captures_only_when_asked():
    a = args(ROOT / 'build/pc/pc_game')
    assert 'captures' not in rf.script(a, '--chd')
    text = rf.script(a, '--chd', captures=True)
    assert 'build/pc/release-check/run-* "${cards[@]}"' in text and '"$D/captures.sha256"' in text
    assert text.index('captures.tar.zst') < text.index('> "$D/status"\nexit')
    assert subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0


def captures_tail(text, rc_value):
    """The farm script from the replay's exit on, with the replay's status fixed (m7-e7retire1fix2)."""
    tail = text[text.index('rc=$?\n') + len('rc=$?\n'):]
    return 'set -uo pipefail\nD=$(pwd -P)\nrc=%d\ncd tree\n' % rc_value + tail


def captures_fixture(tmp_path, cards):
    run = tmp_path / 'tree/build/pc/release-check/run-1'
    (run / 'logs').mkdir(parents=True)
    (run / 'logs/card-a.log').write_text('leg log\n')
    (run / 'results.json').write_text('{"pass": true}\n')
    (tmp_path / 'tree/build/pc/cards').mkdir(parents=True)
    for name in cards:
        (tmp_path / 'tree/build/pc/cards' / name).write_bytes(b'card')
    (tmp_path / 'release.log').write_text('release-check: PASS\n')
    return tmp_path


def archived(tmp_path):
    out = subprocess.run(f'zstd -dc {tmp_path}/captures.tar.zst | tar -tf -', shell=True, capture_output=True, text=True, check=True)
    return set(out.stdout.split())


@pytest.mark.parametrize('rc_value', [0, 1])
@pytest.mark.parametrize('cards', [[], ['release-run-a.mcd']])
def test_farm_captures_archive_the_run_without_cards_and_keep_the_replay_status(tmp_path, rc_value, cards):
    # m7-e7retire1fix2: a run with no card (a route-only config, or a replay failing before its first save) once passed the literal
    # glob to tar, which exited 2 and overwrote the replay's status; the client then dropped the result JSON
    d = captures_fixture(tmp_path, cards)
    text = rf.script(args(ROOT / 'build/pc/pc_game'), '--chd', captures=True)
    p = subprocess.run(['bash', '-c', captures_tail(text, rc_value)], cwd=d, capture_output=True, text=True)
    assert p.returncode == rc_value and (d / 'status').read_text() == f'{rc_value}\n'
    assert (d / 'results.json').read_text() == '{"pass": true}\n'
    names = archived(d)
    assert {'build/pc/release-check/run-1/logs/card-a.log', 'build/pc/release-check/run-1/results.json'} <= names
    assert ('build/pc/cards/release-run-a.mcd' in names) == bool(cards)
    assert 'captures archive failed' not in (d / 'release.log').read_text()
    assert subprocess.run(['sha256sum', '-c', 'captures.sha256'], cwd=d, capture_output=True).returncode == 0


def test_keep_captures_needs_farm(capsys):
    with pytest.raises(SystemExit):
        rc.main(['--keep-captures'])
    assert '--keep-captures needs --farm' in capsys.readouterr().err


def test_overlay_window_must_actually_load(isolated):
    root, work, e = isolated
    e['windows'] = [22]
    with rc.gr.smoke.terminate_guard() as guard:
        r = rc.run_one(e, args(fake_program(root, GOOD)), work, {}, guard)
    assert not r['pass'] and 'never loaded' in r['detail']


def test_command_is_null_sink_timing_opt_in_and_scratch_card(isolated):
    root, work, e = isolated
    a = args(root / 'pc_game')
    e['start'] = 'earlier'
    cmd = rc.command(e, a, work, {'earlier': root / 'own.mcd'})
    assert cmd[:3] == ['nice', '-n', '19']
    assert '--no-audio' in cmd and '--no-card2' in cmd and '--card1-scratch' in cmd
    assert cmd[cmd.index('--cd-timing') + 1] == 'off'
    a.cd_timing = 'cpu'
    cmd = rc.command(e, a, work, {'earlier': root / 'own.mcd'})
    assert cmd[cmd.index('--cd-timing') + 1] == 'cpu'
    e['cd_timing'] = 'off'
    cmd = rc.command(e, a, work, {'earlier': root / 'own.mcd'})
    assert cmd[cmd.index('--cd-timing') + 1] == 'off'


def test_generated_card_from_an_earlier_card_seeds_the_save(isolated):
    """m7-pcplay21: a generator entry with a start card and `chain: copy` Continues from it and saves into a copy
    (--save-card-from), never --card1 or --card2"""
    root, work, e = isolated
    a = args(root / 'pc_game')
    e['card'] = {'generate': True, 'at': 5, 'files': 1, 'chain': 'copy'}
    cards = {'earlier': root / 'own.mcd', e['id']: root / 'new.mcd'}
    cmd = rc.command(e, a, work, cards)
    assert '--save-card-from' not in cmd and '--no-card1' not in cmd and '--card1' not in cmd
    e['start'] = 'earlier'
    cmd = rc.command(e, a, work, cards)
    assert cmd[cmd.index('--save-card') + 1] == 'new.mcd' and cmd[cmd.index('--save-card-from') + 1] == str(root / 'own.mcd')
    assert '--card1' not in cmd and '--card1-scratch' not in cmd and '--no-card1' not in cmd
    assert '--card2' not in cmd and '--no-card2' in cmd
    # without `chain` the same entry is m7-segroute32's kind: the earlier card as card 2, a fresh card 1
    del e['card']['chain']
    cmd = rc.command(e, a, work, cards)
    assert '--save-card-from' not in cmd and cmd[cmd.index('--card2') + 1] == str(root / 'own.mcd')


@pytest.mark.parametrize('card, start', [({'chain': 'copy'}, 'earlier'), ({'generate': True, 'at': 19, 'chain': 'copy'}, None),
                                         ({'generate': True, 'at': 19, 'chain': 'card2'}, 'earlier')])
def test_chain_needs_a_generated_card_from_a_start_card(tmp_path, card, start):
    """`chain` is only `copy`, only on a generated card that has a start card"""
    first = dict(entry(), card=dict(generate=True, at=19, files=1))
    first['checks'][0]['pass'] = 10
    second = dict(entry(), id='second', card=dict(files=1, **card))
    second['checks'] = [dict(first['checks'][0])]
    if start:
        second['start'] = 'first'
    with pytest.raises(ValueError, match='chain: copy requires'):
        rc.load(manifest(tmp_path, [first, second]), tmp_path)


@pytest.mark.parametrize('mode', [None, True, 0, 'auto', [], {}])
def test_entry_timing_rejects_unknown_modes(tmp_path, mode):
    e = entry()
    e['cd_timing'] = mode
    with pytest.raises(ValueError, match='cd_timing'):
        rc.load(manifest(tmp_path, [e]), tmp_path)


def test_timeout_kills_even_forked_descendant(isolated, monkeypatch):
    root, work, e = isolated
    p = root / 'hang'
    p.write_text('#!/usr/bin/env python3\nimport os,signal,time\n'
                 'signal.signal(signal.SIGTERM, signal.SIG_IGN)\n'
                 'pid=os.fork()\n'
                 'if pid == 0:\n open("child.new","w").write(str(os.getpid()))\n os.rename("child.new","child.pid")\n'
                 'while True: time.sleep(.05)\n')
    p.chmod(0o700)
    a = args(p)
    # The kill must find a forked child: the timeout begins when the child has published its pid (ready_clock).
    a.timeout = .5
    ready_clock.install(monkeypatch, rc, ready_clock.published(root / 'child.pid'))
    with rc.gr.smoke.terminate_guard() as guard:
        result = rc.run_one(e, a, work, {}, guard)
    assert not result['pass'] and 'timed out' in result['detail']
    pid = int((root / 'child.pid').read_text())
    status = Path(f'/proc/{pid}/stat')
    assert not status.exists() or status.read_text().split()[2] == 'Z'


def card_with(*names):
    """A card image with a valid sealed save under each of NAMES (0 is DASH00)."""
    card = bytearray(131072)
    for block, n in enumerate(names, 1):
        card[128 * block:128 * block + 4] = (0x51).to_bytes(4, 'little')
        card[128 * block + 10:128 * block + 30] = f'BASLUS-00603-DASH{n:02d}\0'.encode()
        card[8192 * block:8192 * block + rc.savesum_check.IMAGE] = rc.savesum_check.seal(bytes(rc.savesum_check.IMAGE))
    return bytes(card)


@pytest.fixture
def saver(isolated):
    """Two entries as support-save2 and support-continue-save3 are: `second` saves on from the generated card of `first`, `third` from
    second's. The program is a fake that keeps the rule of 2.0 in its own words: it saves to the -2.0 file, never to the one given."""
    root, work, e = isolated
    cards = {i: root / f'build/pc/cards/{i}.mcd' for i in ('first', 'second', 'third')}
    cards['first'].parent.mkdir(parents=True)
    cards['first'].write_bytes(card_with(0))
    second = {**copy.deepcopy(e), 'id': 'second', 'start': 'first', 'card': {'files': 2}}
    third = {**copy.deepcopy(e), 'id': 'third', 'start': 'second', 'card': {'files': 3}}

    def run(entry, *names, given=None):
        a = args(fake_program(root, GOOD))
        src = a.program.read_text()
        body = 'card = Path(sys.argv[sys.argv.index("--card1") + 1])\nPath("GIVEN").write_bytes(card.read_bytes())\n'
        if names:
            body += 'card.with_name(card.stem + "-2.0.mcd").write_bytes(Path("SAVED").read_bytes())\n'
        if given:
            body += 'card.write_bytes(Path("ONE").read_bytes())\n'
            (root / 'ONE').write_bytes(card_with(*given))
        (root / 'SAVED').write_bytes(card_with(*names))
        a.program.write_text(src.replace('print(lines', body + 'print(lines'))
        with rc.gr.smoke.terminate_guard() as guard:
            return rc.run_one(entry, a, work, cards, guard)
    return root, cards, second, third, run


def test_an_entry_that_saves_on_is_judged_by_its_2_0_card_and_hands_it_on(saver):
    root, cards, second, third, run = saver
    r = run(second, 0, 1)
    assert r['pass'], r
    assert r['card_sha256'] == hashlib.sha256(card_with(0, 1)).hexdigest()
    given = root / 'build/pc/cards/second.mcd'
    assert given.read_bytes() == card_with(0)                                           # the given file: the import source, one save
    assert rc.left_card(second, given) == cards['second'] != given and rc.left_card({'card': {'generate': True}}, given) == given
    r = run(third, 0, 1, 2)
    assert r['pass'], r
    assert (root / 'GIVEN').read_bytes() == card_with(0, 1)                             # third starts from the second save
    assert r['start_card_sha256'] == hashlib.sha256(card_with(0, 1)).hexdigest()
    assert cards['first'].read_bytes() == card_with(0)


@pytest.mark.parametrize('names, given, message', [
    ((), None, '2.0 card second-2.0.mcd was not written'),
    ((), (0, 1), '2.0 card second-2.0.mcd was not written'),                            # the 1.0 file would pass: never looked at
    ((0,), (0, 1), "card entries ['BASLUS-00603-DASH00'], expected"),
    ((0, 1, 2), (0, 1), "expected ['BASLUS-00603-DASH00', 'BASLUS-00603-DASH01']")])
def test_a_missing_or_wrong_2_0_card_fails_whatever_the_1_0_file_holds(saver, names, given, message):
    _, _, second, _, run = saver
    r = run(second, *names, given=given)
    assert not r['pass'] and message in r['detail']


def test_planted_look_at_the_1_0_card_is_seen(saver, monkeypatch):
    _, _, second, _, run = saver
    monkeypatch.setattr(rc.gr, 'card20_name', str)                                      # the helper returns the 1.0 name
    assert run(second, 0, 1)['detail'] == '2.0 card second.mcd exists before the run'
    monkeypatch.setattr(rc, 'written_card', lambda cmd: None)                           # the check before this repair
    assert "card entries ['BASLUS-00603-DASH00'], expected" in run(second, 0, 1)['detail']


def test_a_2_0_card_from_before_the_run_is_an_error(saver):
    root, _, second, _, run = saver
    (root / 'build/pc/cards/second-2.0.mcd').write_bytes(card_with(0, 1))
    r = run(second)
    assert not r['pass'] and r['detail'] == '2.0 card second-2.0.mcd exists before the run'


def test_scratch_generated_and_absent_cards_keep_their_name(isolated):
    root, work, e = isolated
    a = args(root / 'pc_game')
    cards = {'earlier': root / 'own.mcd', 'first': root / 'new.mcd'}
    assert rc.written_card(rc.command(e, a, work, cards)) is None                       # New Game, no card
    e['start'] = 'earlier'
    assert rc.written_card(rc.command(e, a, work, cards)) is None                       # scratch
    for card in ({'chain': 'copy'}, {}):                                                # generated, chained both ways
        e['card'] = {'generate': True, 'at': 5, 'files': 1, **card}
        assert rc.written_card(rc.command(e, a, work, cards)) is None
    e['start'] = 'new_game'
    assert rc.written_card(rc.command(e, a, work, cards)) is None


@pytest.mark.parametrize('card, ok', [(None, False), ({'generate': True, 'at': 19, 'files': 1}, False),
                                      ({'generate': True, 'at': 19, 'files': 1, 'chain': 'copy'}, True), ({'files': 3}, True)])
def test_a_game_saved_card_is_only_handed_on_as_a_copy(tmp_path, card, ok):
    first = dict(entry(), card=dict(generate=True, at=19, files=1), checks=[])
    second = dict(entry(), id='second', start='first', card=dict(files=2))
    third = dict(entry(), id='third', start='second')
    if card:
        third.update(card=card, checks=[])
    path = manifest(tmp_path, [first, second, third])
    if ok:
        rc.load(path, tmp_path)
    else:
        with pytest.raises(ValueError, match='third: starts from the card the game saved in second'):
            rc.load(path, tmp_path)


def test_card20_name_is_the_rule_of_card20_h(tmp_path):
    fixed = {'a.mcd': 'a-2.0.mcd', '/x/run-1.b/card': '/x/run-1.b/card-2.0', 'x/a.b.mcd': 'x/a.b-2.0.mcd', '.mcd': '.mcd-2.0',
             'x/.mcd': 'x/.mcd-2.0', 'a.': 'a-2.0.', 'a-2.0.mcd': None, 'a-2.0': None, 'a.mcd-2.0': None, 'x/': None, '': None}
    source = tmp_path / 'rule.c'
    source.write_text('#include "card20.h"\n#include <stdio.h>\nint main(int c, char **v) { char d[4096];\n'
                      'for (int i = 1; i < c; i++) puts(card20_path(v[i], d, sizeof d) ? "refused" : d); return 0; }\n')
    subprocess.run(['cc', '-I', str(ROOT / 'src/pc/card'), '-o', str(tmp_path / 'rule'), str(source)], check=True)
    pick = random.Random(20)
    names = [*fixed, *(''.join(pick.choice(['a', '.', '/', '-2.0', '-', 'mcd']) for _ in range(pick.randint(1, 7))) for _ in range(2000))]
    out = subprocess.run([str(tmp_path / 'rule'), *names], check=True, capture_output=True, text=True).stdout.splitlines()
    assert len(out) == len(names)

    def ours(name):
        try:
            return rc.gr.card20_name(name)
        except ValueError:
            return 'refused'
    for name, theirs in zip(names, out):
        assert ours(name) == theirs, name
    assert {name: None if ours(name) == 'refused' else ours(name) for name in fixed} == fixed


def test_card_seal_and_file_count_mutants(tmp_path):
    p = tmp_path / 'card.mcd'
    assert rc.card_error(p, 1) == 'card was not written'
    card = bytearray(131072)
    card[128:132] = (0x51).to_bytes(4, 'little')
    card[138:158] = b'BASLUS-00603-DASH00\0'
    card[8192:8192 + rc.savesum_check.IMAGE] = rc.savesum_check.seal(bytes(rc.savesum_check.IMAGE))
    p.write_bytes(card)
    assert rc.card_error(p, 1) is None
    assert 'expected' in rc.card_error(p, 2)
    card[8192 + 120] ^= 1
    p.write_bytes(card)
    assert 'invalid save seal' in rc.card_error(p, 1)


def test_farm_script_builds_only_game_and_one_runner():
    a = args(ROOT / 'build/pc/pc_game')
    text = rf.script(a, '--chd')
    assert 'ninja -f build/pc/build.ninja -j8 build/pc/pc_game' in text
    assert text.count('tools/pc/release_check.py') == 1
    assert '--no-build' in text and '--jobs 2' in text
    assert '--cd-timing off' in text and 'pc-san' not in text
    assert subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0
    a.cd_timing = 'cpu'
    assert '--cd-timing cpu' in rf.script(a, '--cue')


def test_farm_script_callmap_builds_the_callmap_tree_and_merges():
    # m7-callmap1: the call-map tree replays the manifest, each leg's table goes to legs/, the merge writes callmap.tsv in the run folder
    a = args(ROOT / 'build/pc/pc_game')
    text = rf.script(a, '--chd', callmap=True)
    assert 'configure_pc.py --repo-root "$PWD" --callmap' in text
    assert 'ninja -f build/pc-callmap/build.ninja -j8 build/pc-callmap/pc_game' in text and 'build/pc/pc_game' not in text
    assert 'PC_CALLMAP_DIR=$PWD/build/pc-callmap/legs .venv/bin/python tools/pc/release_check.py' in text
    assert '--program build/pc-callmap/pc_game' in text and 'callmap.py merge' in text and '"$D/callmap.tsv"' in text
    assert subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0
    assert 'callmap' not in rf.script(a, '--chd')


def test_callmap_needs_farm(capsys):
    import pytest
    with pytest.raises(SystemExit):
        rc.main(['--callmap'])
    assert '--callmap needs --farm' in capsys.readouterr().err


def test_local_build_caps_nested_builds_even_with_larger_inherited_limit(tmp_path, monkeypatch):
    calls = []
    monkeypatch.setenv('PC_JOBS', '16')
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc.subprocess, 'run', lambda cmd, **kw: calls.append((cmd, kw)))
    rc.build()
    assert len(calls) == 2
    assert all(cmd[:3] == ['nice', '-n', '19'] and kw['env']['PC_JOBS'] == '8' and kw['check'] for cmd, kw in calls)
    assert calls[1][0][-2:] == ['-j8', 'build/pc/pc_game']


def test_two_builds_of_one_tree_take_turns(tmp_path, monkeypatch):
    seen = []

    def run(cmd, **kw):
        seen.append((threading.get_ident(), cmd[-1]))
        time.sleep(0.05)
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc.subprocess, 'run', run)
    threads = [threading.Thread(target=rc.build) for _ in range(4)]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    assert len(seen) == 8 and all(a[0] == b[0] for a, b in zip(seen[::2], seen[1::2]))     # configure and ninja of one caller, then the next


@pytest.mark.parametrize('broken, ran', [('tools/pc/configure_pc.py', 1), ('build/pc/pc_game', 2)])
def test_a_failed_build_is_told_and_lets_the_next_one_in(tmp_path, monkeypatch, broken, ran):
    real, seen = subprocess.run, []

    def run(cmd, **kw):
        seen.append(cmd[-1])
        return real([sys.executable, '-c', f'raise SystemExit({int(cmd[-1] == broken)})'], check=kw.get('check', False))
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc.subprocess, 'run', run)
    for _ in range(2):      # the second call would wait for ever for a lock the first one kept
        seen.clear()
        with pytest.raises(subprocess.CalledProcessError):
            rc.build()
        assert len(seen) == ran


@pytest.mark.parametrize('failed_upload, contradictory, expected', [(True, False, 2), (False, True, 2), (False, False, 0)])
def test_farm_cleanup_on_failure_and_success(tmp_path, monkeypatch, failed_upload, contradictory, expected):
    doc = dict(version=1, milestones=[entry()])
    class Build:
        rev = 'a' * 40
        dir = '/owned'
        job = 'abc123'
        cleaned = False
        def __init__(self, *args): pass
        def prepare(self): pass
        def stage(self, *args): pass
        def submit(self, post=None): return self.job
        def wait(self, *args): pass
        def status(self): return {'state': 'done', 'exit': 0, 'node': 'test'}
        def read(self, name):
            return {'status': '0', 'release.log': 'release-check: PASS\n',
                    'results.json': json.dumps({'revision': self.rev, 'results': [{'id': 'first', 'pass': not contradictory}]})}.get(name, '')
        def finish(self, verified):
            Build.cleaned = True
            assert verified == (expected == 0)
    monkeypatch.setattr(rf.pb, 'Build', Build)
    monkeypatch.setattr(rf.pb, 'find_zstd', lambda: 'zstd')
    monkeypatch.setattr(rf.pb, 'make_pack', lambda root, p, z: p.write_bytes(b'pack'))
    monkeypatch.setattr(rf.gr, 'ROOT', tmp_path)
    monkeypatch.setattr(rf.gr, 'disc_args', lambda *args: ['--chd', 'disc.chd'])
    def upload(*args):
        if failed_upload: raise rf.ff.FarmError('injected upload failure')
    monkeypatch.setattr(rf, 'upload', upload)
    assert rf.run(args(tmp_path / 'build/pc/pc_game'), copy.deepcopy(doc)) == expected
    assert Build.cleaned



def test_farm_config_keeps_integer_player_bytes(tmp_path):
    # m7-pcplay19: the farm copy was JSON, so player_bytes' integer keys came back as strings and the farm side's load failed
    doc, _ = rc.load()
    with_bytes = [e for e in doc['milestones'] if 'player_bytes' in (e.get('card') or {})]
    assert with_bytes, 'the manifest has a generated card with player_bytes'
    config = tmp_path / 'release-config.yaml'
    config.write_text(rf.farm_config_text(doc))
    again, _ = rc.load(config)
    assert [e['id'] for e in again['milestones']] == [e['id'] for e in doc['milestones']]
    assert not any(k.startswith('_') for e in yaml.safe_load(config.read_text())['milestones'] for k in e)

def test_existing_jev_probe_reads_release_facts(tmp_path):
    program = ROOT / 'build/pc/pc_game'
    if not program.exists():
        pytest.skip('build pc_game first')
    # The real output directory must obey the existing Jev build/ confinement.
    import tempfile
    with tempfile.TemporaryDirectory(dir=ROOT / 'build/pc') as d:
        log = Path(d) / 'probe.jev'
        p = subprocess.run([str(program), '--frames', '2', '--no-audio', '--no-card1', '--no-card2',
                            '--jev-log', str(log), '--jev-from', '1', '--jev-step', '1'],
                           cwd=ROOT, env={**os.environ, 'SDL_VIDEODRIVER': 'dummy', 'SDL_AUDIODRIVER': 'dummy'},
                           capture_output=True, text=True, timeout=120)
        assert p.returncode == 0, p.stderr
        rows = rc.samples(log.read_text())
        assert {1, 2} <= rows.keys()
        assert set('chapter pending_chapter area step title flag1a flag0 flag4 flag605 flag606 flag608 flag609 flag7e1 flag607 flag2a flag53d flag521 boat_hp boat_max zenny_raw buster_attack buster_energy buster_range buster_rapid part0 part1 part2 flag50b flag50d flag50f hp_max flag523'.split()) <= rows[1].keys()


def test_optional_release_observer_fields_compare_only_when_shared():
    import jev_run
    base = {'pass': 5, 'stage': 0, 'hp': 80}
    newer = {**base, **{k: 0 for k in jev_run.OPTIONAL_KEYS}}
    old = {'states': [base], 'end': base}
    pc = {'states': [newer], 'end': newer}
    assert jev_run.compare_trajectories(old, pc) == []
    assert jev_run.compare_trajectories(pc, old) == []
    changed = {**newer, 'area': 1}
    assert jev_run.compare_trajectories(pc, {'states': [changed], 'end': changed})


def test_missing_game_timing_option_is_setup_error(monkeypatch):
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(stdout='', stderr='usage: pc_game'))
    with pytest.raises(ValueError, match='lacks --cd-timing off'):
        rc.check_timing_option(Path('old_pc_game'))
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(
        stdout='', stderr='--cd-timing off|cpu] [--stage-setup-charge | --no-stage-setup-charge]'))
    rc.check_timing_option(Path('new_pc_game'))


@pytest.mark.parametrize('fields', [dict(equipment='unknown'), dict(equipment=4), dict(equipment=[]),
    dict(player_bytes={0x999: 0}), dict(player_bytes={0x16B: 256}),
    dict(player_bytes={0x16B: True}), dict(player_bytes=[])])
def test_invalid_survey_loadout(tmp_path, fields):
    e = entry()
    e['checks'] = []
    e['card'] = dict(generate=True, at=20, files=1, **fields)
    with pytest.raises(ValueError):
        rc.load(manifest(tmp_path, [e]), tmp_path)



@pytest.mark.parametrize('fields', [dict(equipment='jump-springs'), dict(player_bytes={0x16B: 1})])
def test_survey_loadout_requires_fresh_generator(tmp_path, fields):
    e = entry()
    e['card'] = dict(files=1, **fields)
    with pytest.raises(ValueError):
        rc.load(manifest(tmp_path, [e]), tmp_path)


@pytest.mark.parametrize('field', ['chapter', 'pending_chapter'])
def test_chapter_finish_requires_both_bytes(field):
    checks = [{'pass': 20, 'facts': {'chapter': 2, 'pending_chapter': 3}}]
    assert rc.wrong_fact(checks, 'S pass=20 chapter=2 pending_chapter=3\n') is None
    wrong = {'chapter': 2, 'pending_chapter': 3}
    wrong[field] = 0
    assert field in rc.wrong_fact(checks, 'S pass=20 ' + ' '.join(f'{k}={v}' for k, v in wrong.items()))
    del wrong[field]
    assert rc.wrong_fact(checks, 'S pass=20 ' + ' '.join(f'{k}={v}' for k, v in wrong.items()))


@pytest.mark.parametrize('field', ['flag607', 'flag2a'])
def test_air_win_requires_both_completion_flags(tmp_path, field):
    e = entry()
    e['checks'] = [{'pass': 20, 'facts': {'flag607': 1, 'flag2a': 1}, 'evidence': 'air win and chapter transfer'}]
    rc.load(manifest(tmp_path, [e]), tmp_path)
    assert rc.wrong_fact(e['checks'], 'S pass=20 flag607=1 flag2a=1\n') is None
    for value in ('0', None):
        fields = {'flag607': '1', 'flag2a': '1'}
        if value is None:
            del fields[field]
        else:
            fields[field] = value
        assert field in rc.wrong_fact(e['checks'], 'S pass=20 ' + ' '.join(f'{k}={v}' for k, v in fields.items()))


def test_route_skip_and_chained_card_generator(tmp_path, monkeypatch):
    # m7-segroute32: a card generated from an earlier card loads that card from card 2 (the generator refuses card 1) and drops
    # the route file's own Continue presses ({file, skip}) for the chained card's own Continue file
    (tmp_path / 'config').mkdir()
    (tmp_path / 'config/pc_play_x.press').write_text('pass:2 START\npass:4 CROSS\npass:6 UP\n')
    (tmp_path / 'config/cont.press').write_text('pass:1 START\n')
    first = dict(entry(), card=dict(generate=True, at=19, files=1))
    first['checks'][0]['pass'] = 10
    second = dict(entry(), id='second', start='first', presses=None,
                  press_files=['config/cont.press', {'file': 'config/pc_play_x.press', 'skip': 2}],
                  card=dict(generate=True, at=19, files=1))
    second['checks'] = [dict(first['checks'][0])]
    del second['presses']
    doc, warnings = rc.load(manifest(tmp_path, [first, second]), tmp_path)
    assert not warnings
    got = doc['milestones'][1]['_presses']
    assert got == rc.pressscript.parse_script('pass:1 START\npass:6 UP\n', min_hold=rc.MIN_HOLD)
    monkeypatch.setattr(rc.gr, 'disc_args', lambda *args: ['--cue', 'fake.cue'])
    cards = {'first': tmp_path / 'first.mcd', 'second': tmp_path / 'second.mcd'}
    cmd = rc.command(doc['milestones'][1], args(tmp_path / 'pc_game'), tmp_path, cards)
    assert '--no-card2' not in cmd and '--card1' not in cmd
    assert cmd[cmd.index('--card2') + 1:cmd.index('--card2') + 3] == [str(cards['first']), '--card2-scratch']
    assert cmd[cmd.index('--save-card') + 1] == 'second.mcd'
    cmd = rc.command(doc['milestones'][0], args(tmp_path / 'pc_game'), tmp_path, cards)
    assert '--no-card2' in cmd and '--card2' not in cmd
    second['press_files'][1]['skip'] = 3
    with pytest.raises(ValueError, match='invalid skip'):
        rc.load(manifest(tmp_path, [first, second]), tmp_path)


def test_lake_chained_card_continues_cardon_chain_without_new_forge():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    card = by_id['card-lake-chained-chapter7']
    assert card['start'] == 'card-cardon-chapter4'
    assert card['card'] == {'generate': True, 'at': 133999, 'files': 1, 'chain': 'copy'}
    assert not {'seg_lake_connected_card', 'seg_lake_connected', 'seg_lake_takeoff_join'} & by_id.keys()
    end = card['checks'][-1]
    assert end['pass'] < card['card']['at'] < card['frames']
    assert end['facts']['chapter'] == end['facts']['pending_chapter'] == 7
    takeoff = by_id['seg_lake_takeoff']['checks'][-1]['facts']
    assert all(end['facts'][k] == takeoff[k] for k in ('stage', 'area', 'x', 'y', 'z', 'yaw'))


def test_flutter_clozer_chain_replaces_recipe_and_copies_endpoint():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    assert 'seg_flutter_clozer' not in by_id
    assert {e['id'] for e in doc['milestones'] if e.get('start') == 'seg_lake_takeoff_join_card'} == {
        'seg_clozer_two_keys', 'seg_clozer_generator',   # m7-pcplay45: seg_clozer_gen_boss_join_card retired
        # m7-pcplay43: the generator's chain walked on by inputs to the Flutter (the Guidance Unit), Roll's Active Buster, area 6's
        # panel and area 7's ledge lift
        'seg_clozer_gen_flutter', 'seg_clozer_flutter_buster', 'seg_clozer_down_panel', 'seg_clozer_ledge_lift',
        # m7-pcplay44: the boss won by inputs on that chain and its card (seg_clozer_boss_join_card retired)
        'seg_clozer_boss', 'seg_clozer_boss_card'}
    route = by_id['seg_flutter_clozer_chained']
    assert route['start'] == 'card-lake-chained-chapter7' and 'card' not in route
    assert route['checks'][0]['facts']['hp'] == 96
    end = route['checks'][-1]
    assert end['pass'] == route['frames'] == 15200
    assert end['facts']['stage'] == 19 and end['facts']['area'] == 0
    assert end['facts']['chapter'] == end['facts']['pending_chapter'] == 7
    card = by_id['card-clozer-chained-area0']
    assert card['start'] == route['start']
    assert card['press_file'] == route['press_file']
    assert card['card'] == {'generate': True, 'at': 15199, 'files': 1, 'chain': 'copy'}
    assert card['checks'][-1]['pass'] < card['card']['at'] < card['frames']


def test_clozer_console_continues_flutter_clozer_unforged():
    # P-S51: continue the actual chapter7 Flutter route, then earn console flag0x4C.
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    route, prev = by_id['seg_clozer_console_chain'], by_id['seg_flutter_clozer_chained']
    assert route['start'] == prev['start'] and 'card' not in route
    assert route['press_files'][:1] == [prev['press_file']]
    assert route['_presses'][:len(prev['_presses'])] == prev['_presses']
    end = route['checks'][-1]
    assert end['pass'] == route['frames'] and end['facts']['stage'] == 19 and end['facts']['area'] == 2
    assert end['facts']['chapter'] == 7 and end['facts']['pending_chapter'] == 7


def test_clozer_area3_door_continues_console_chain_unforged():
    # P-S51: preserve the chained console prefix before the adapted fight and doors.
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    route, prev = by_id['seg_clozer_area3_door'], by_id['seg_clozer_console_chain']
    assert route['start'] == prev['start'] and 'card' not in route
    assert route['press_files'][:2] == prev['press_files']
    assert route['_presses'][:len(prev['_presses'])] == prev['_presses']
    end = route['checks'][-1]
    assert end['pass'] == route['frames'] and end['facts']['stage'] == 19 and end['facts']['area'] == 5
    assert end['facts']['chapter'] == 7 and end['facts']['pending_chapter'] == 7


def test_clozer_area5_card_copies_the_chained_endpoint():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    card, route = by_id['card-clozer-chained-area5'], by_id['seg_clozer_area3_door']
    assert card['start'] == route['start'] == 'card-lake-chained-chapter7'
    assert card['press_files'] == route['press_files']
    assert card['_presses'] == route['_presses']
    assert card['card'] == {'generate': True, 'at': 24759, 'files': 1, 'chain': 'copy'}
    assert card['checks'][-1]['pass'] < card['card']['at'] < card['frames']
    assert card['checks'][-1]['facts']['area'] == 5
    assert card['checks'][-1]['facts']['hp'] == 92


def test_clozer_keys_continue_the_chain_and_copy_each_endpoint():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    first, second = by_id['seg_clozer_key535'], by_id['seg_clozer_key534']
    assert first['start'] == 'card-clozer-chained-area5'
    assert second['start'] == 'card-clozer-chained-key535'
    assert first['press_file'] == 'config/pc_play_seg_clozer_key535.press'
    assert second['press_file'] == 'config/pc_play_seg_clozer_key534.press'
    assert first['checks'][0]['facts']['hp'] == second['checks'][0]['facts']['hp'] == 96
    assert first['checks'][-1]['facts']['flag535'] == 1 and first['checks'][-1]['facts']['flag534'] == 0
    end = second['checks'][-1]
    assert end['pass'] == second['frames'] and end['facts']['area'] == 5 and end['facts']['y'] == -1
    assert end['facts']['flag535'] == end['facts']['flag534'] == 1
    assert end['facts']['flag536'] == end['facts']['flag53'] == end['facts']['flag44'] == end['facts']['flag21'] == 0
    assert end['facts']['chapter'] == end['facts']['pending_chapter'] == 7
    for route, name in [(first, 'card-clozer-chained-key535'), (second, 'card-clozer-chained-keys535-534')]:
        card = by_id[name]
        assert card['start'] == route['start'] and card['_presses'] == route['_presses']
        assert card['card'] == {'generate': True, 'at': route['frames'] + 1, 'files': 1, 'chain': 'copy'}
        assert card['checks'][-1]['pass'] < card['card']['at'] < card['frames']


def test_unforged_attack_win_card_copies_the_earned_route():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    route, card = by_id['route-attack_unforged'], by_id['card-attack-unforged-win']
    assert card['start'] == route['start'] == 'card-attack'
    assert card['_presses'] == route['_presses']
    # m7-e7retire1fix: E7 replays its own press file (as E6 does); the twin keeps the route's, with the same presses
    assert (card['press_file'], route['press_file']) == ('config/pc_play_attack_unforged_win.press', 'config/pc_play_attack_unforged.press')
    assert card['card'] == {'generate': True, 'at': route['frames'] + 1, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == route['checks']
    assert card['checks'][-1]['pass'] < card['card']['at'] < card['frames']
    # m7-segroute112: robot 0's second cube left, robot 1 with one hit and its cube clear of the Zenny drops, the boss with three hits (m7-segroute117: no hit)
    assert route['frames'] == 38200 and card['card']['at'] == 38201
    assert [(c['pass'], c['facts']['hp']) for c in route['checks']] == [(22600, 73), (31800, 80), (38200, 80)]
    assert route['checks'][0]['facts']['x'] == [1194, 1226] and route['checks'][0]['facts']['z'] == [4722, 4754]
    assert route['checks'][-1]['facts']['x'] == [-528, -496] and route['checks'][-1]['facts']['z'] == [6384, 6416]
    raid = by_id['route-cityhall_raid']
    assert raid['start'] == card['id']
    assert raid['checks'][-1]['facts']['pending_chapter'] == 1
    assert raid['frames'] == raid['checks'][-1]['pass'] == 38006
    continuation = by_id['attack-unforged-win-continue']
    assert continuation['start'] == card['id']
    assert continuation['checks'][-1]['pass'] == continuation['frames']
    assert continuation['checks'][-1]['facts']['hp'] == 80
    assert not any(p['spec'].startswith('pass:') for p in continuation['_presses'])
    seven = by_id['cityhall-unforged-seven']
    assert seven['start'] == card['id']
    assert seven['checks'][-1]['pass'] == seven['frames']
    assert seven['checks'][-1]['facts']['chapter'] == 0
    assert seven['checks'][-1]['facts']['pending_chapter'] == 0


def test_unforged_support_heal_yass_and_road_and_the_earned_woods_chain():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    heal = by_id['cityhall-unforged-heal']
    assert heal['start'] == 'card-attack-unforged-win'
    assert heal['checks'][0]['facts']['hp'] == 36
    end = heal['checks'][-1]
    assert end['pass'] == heal['frames'] == 53682
    assert end['facts']['hp'] == 80 and end['facts']['gmode'] == 3
    assert end['facts']['chapter'] == end['facts']['pending_chapter'] == 1
    assert by_id['route-car_heal_yass']['start'] == 'card-attack-unforged-win'
    assert by_id['route-road_stage10']['start'] == 'card-attack-unforged-win'
    assert by_id['route-road_stage10']['checks'][-1]['pass'] == 59070
    road = by_id['card-road-stage10']
    assert road['start'] == 'card-cityhall-unforged-heal'
    assert by_id[road['start']]['start'] == 'card-attack-unforged-win'
    assert set(road['card']) == {'generate', 'at', 'files', 'chain'}
    assert by_id['route-woods_boss_mines']['start'] == road['id']

    assert by_id['route-woods_boss_gauge']['start'] == road['id']
    # m7-pcplay46: the Woods boss won by inputs on the earned road card; 0x604 is the game's own (no forge), and the two legs that
    # started from the forged card keep their ids and end places on the won chain
    after, won, out = by_id['route-woods_after_boss'], by_id['card-woods-boss-won'], by_id['route-woods_exit_license']
    for e in (after, won, out):
        assert e['start'] == road['id']
    assert won['press_file'] == after['press_file'] and won['card'] == dict(generate=True, at=36920, files=1, chain='copy')
    assert won['card']['at'] < after['frames'] and all(c['facts']['flag604'] == 1 for c in won['checks'])
    flags = [c['facts']['flag604'] for c in after['checks']]
    assert flags[0] == 0 and flags[-1] == 1 and after['checks'][-1]['pass'] == after['frames'] == 36926
    assert (after['checks'][-1]['facts']['x'], after['checks'][-1]['facts']['z']) == ([-4752, -4720], [7792, 7824])
    gauge = rc.pressscript.parse_script((ROOT / by_id['route-woods_boss_gauge']['press_file']).read_text(), min_hold=rc.MIN_HOLD)
    walk = rc.pressscript.parse_script((ROOT / after['press_file']).read_text(), min_hold=rc.MIN_HOLD)
    leave = rc.pressscript.parse_script((ROOT / out['press_file']).read_text(), min_hold=rc.MIN_HOLD)
    assert walk[:len(gauge)] == gauge and leave[:len(walk)] == walk
    end = out['checks'][-1]
    assert end['pass'] == out['frames'] == 43716 and (end['facts']['stage'], end['facts']['area'], end['facts']['hp']) == (6, 4, 33)
    assert end['facts']['chapter'] == 1 and end['facts']['pending_chapter'] == 2
    # m7-pcplay47: the Forest entrance card follows the exit leg's presses on the same earned road card (card-woods-boss-604 retired);
    # only its loadout is forged, after the save, for lane3's Cardon/Lake/Clozer chain below it (m7-pcplay49: less the life item, bought
    # on the way at the Junk Shop, check 49460)
    forest = by_id['card-forest-entrance']
    walk_on = rc.pressscript.parse_script((ROOT / forest['press_file']).read_text(), min_hold=rc.MIN_HOLD)
    assert forest['start'] == road['id'] and walk_on[:len(leave)] == leave and forest['card']['at'] < forest['frames'] == 50685
    assert not {'set_flags', 'clear_flags', 'chapter'} & set(forest['card'])
    assert [c['pass'] for c in forest['checks']] == [45800, 49460, 50674] and forest['checks'][-1]['facts']['yaw'] == 2136


def test_input_earned_woods_replaces_only_own_survey_and_preserves_history():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    # m7-retire5 (user 2026-11-20): the 0x604 survey forge is retired with its press file; no entry starts from it.
    assert 'card-earned-road-604-survey' not in by_id and not (ROOT / 'config/pc_play_woods_forge.press').exists()
    assert all(e['start'] != 'card-earned-road-604-survey' for e in doc['milestones'])
    woods = by_id['card-earned-woods-license']
    assert woods['start'] == 'card-road-stage10'
    assert woods['frames'] == 55526  # m7-pcplay70: Data's heal before the save (+8008)
    assert woods['card'] == {'generate': True, 'at': 55524, 'files': 1, 'chain': 'copy'}
    assert woods['press_file'] == 'config/pc_play_seg_woods_earned_license.press'
    assert woods['input_sha256'] == '95569f27e2015765ebe475c845b2a72e363980e31ae7cda852da1e2964b7e87a'
    assert woods['checks'] == [{'pass': 36910, 'facts': {'stage': 10, 'win': 29, 'area': 0, 'hp': 33, 'msg': 0, 'x': -4736, 'y': -1, 'z': 7808, 'chapter': 1, 'pending_chapter': 1}, 'evidence': 'P-S75 full replay of input-earned Woods ancestry; ordinary Continue/save copy, no override.'}, {'pass': 52900, 'facts': {'stage': 6, 'win': 25, 'area': 0, 'hp': 80, 'gmode': 3, 'msg': 0, 'x': 544, 'y': -769, 'z': 1408, 'yaw': 1024, 'chapter': 2, 'pending_chapter': 2}, 'evidence': "m7-pcplay70 replay from card-road-stage10; Data's Energy Charge done (life 80 at 47124), control back after Leave."}, {'pass': 55518, 'facts': {'stage': 5, 'win': 24, 'area': 0, 'hp': 80, 'msg': 0, 'x': 6177, 'y': -1, 'z': -1503, 'yaw': 2136, 'chapter': 2, 'pending_chapter': 2}, 'evidence': 'm7-pcplay70 replay from card-road-stage10 (the P-S75 end place, old pass 47510 + 8008); life 80 (was 33).'}]
    forest = by_id['card-earned-forest-604-survey']
    assert forest['start'] == 'card-earned-woods-license'
    assert forest['frames'] == 6190
    assert forest['card'] == {'generate': True, 'at': 6188, 'files': 1, 'chain': 'copy'}
    assert forest['press_file'] == 'config/pc_play_seg_forest_earned_entrance.press'
    assert forest['input_sha256'] == '0bdf371d0ccf721ccfbe3361c0ad3815df290c8db9b49d7aaa043d3e727c8d77'
    assert forest['checks'] == [{'pass': 5200, 'facts': {'stage': 5, 'area': 0, 'hp': 80, 'msg': 0, 'chapter': 2, 'pending_chapter': 2}, 'evidence': 'P-S75 full replay of input-earned Woods ancestry; ordinary Continue/save copy, no override.'}, {'pass': 6184, 'facts': {'stage': 3, 'win': 22, 'area': 2, 'hp': 80, 'msg': 0, 'gmode': 3, 'chapter': 2, 'pending_chapter': 2, 'x': 6144, 'y': -1, 'z': 24576, 'yaw': 2136}, 'evidence': 'P-S75 full replay of input-earned Woods ancestry; ordinary Continue/save copy, no override.'}]
    for card in (woods, forest):
        for check in card['checks']:
            for key in check['facts']:
                changed = dict(check['facts'])
                changed[key] += 1
                line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
                assert key in rc.wrong_fact([check], line)
    historic = by_id['card-forest-entrance']                # lane6 m7-pcplay47: from the earned road card, the forge retired
    assert historic['start'] == 'card-road-stage10'
    assert 'card-woods-boss-604' not in by_id and 'card-road-stage10-604-recipe' not in by_id
    assert historic['checks'][-1]['facts']['hp'] == 96
    assert by_id['card-cardon-chapter4']['start'] == historic['id']
    arrival = by_id['card-earned-cardon-arrival-survey']
    # m7-segroute96 re-rooted it onto seg_forest_earned80_card (P-S96, historical); it follows master's road
    # (card-earned-forest-604-survey from the input-earned card-earned-woods-license, P-S75). The m7-segroute96merge
    # merge dropped seg_forest_earned80_card, a second route to master's earned forest card.
    assert arrival['start'] == 'card-earned-forest-604-survey'
    assert 'seg_forest_earned80_card' not in by_id
    assert by_id['card-earned-forest-604-survey']['start'] == 'card-earned-woods-license'
    assert arrival['frames'] == 34668  # m7-pcplay71: Data's heal before the save (+9548)
    assert arrival['card'] == {'generate': True, 'at': 34667, 'files': 1, 'chain': 'copy'}
    assert arrival['press_file'] == 'config/pc_play_seg_cardon_earned_arrival.press'
    assert [(c['pass'], c['facts']['stage'], c['facts']['hp']) for c in arrival['checks']] == [
        (21172, 12, 60), (30924, 12, 80), (34664, 14, 80)]
    end = arrival['checks'][-1]['facts']
    assert end['sp_energy'] == 12  # the charge's special-energy refill spent back (state identity)
    assert (end['area'], end['x'], end['y'], end['z'], end['yaw']) == (0, -3179, -418, 2816, 2048)
    assert end['chapter'] == end['pending_chapter'] == 3

    finish = by_id['card-earned-cardon-chapter4-survey']
    assert finish['start'] == arrival['id']
    assert finish['press_file'] == 'config/pc_play_seg_cardon_earned_keys.press'
    assert finish['frames'] == 30548  # m7-pcplay75: the last area-2 visit walked live, the rest moved by -2088
    assert finish['card'] == {'generate': True, 'at': 30547, 'files': 1, 'chain': 'copy'}
    assert finish['input_sha256'] == '5f5f5b5315bd707c7e20a07001415ab74aea34a74fa07fb2b35e148a9ae3af9b'
    assert [(c['pass'], c['facts']['area'], c['facts']['hp']) for c in finish['checks']] == [
        (16200, 0, 80), (21630, 1, 80), (26420, 2, 80), (30544, 0, 80)]   # no hit: 40/40/46/46 before
    assert [(c['facts']['x'], c['facts']['z'], c['facts']['yaw']) for c in finish['checks'][1:3]] == [
        (-2367, -2879, 0), (-524, -9557, 1304)]
    assert all(c['facts']['flag609'] == 1 for c in finish['checks'])
    end = finish['checks'][-1]['facts']
    assert (end['x'], end['y'], end['z'], end['yaw']) == (656, -481, 2848, 3052)
    assert (end['chapter'], end['pending_chapter'], end['flag608']) == (3, 4, 1)



def test_chained_clozer_generator_coexists_with_recipe():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    assert 'seg_lake_takeoff_join_card' in by_id
    gen = by_id['seg_clozer_chained_generator']
    assert gen['start'] == 'card-clozer-chained-keys535-534' and 'card' not in gen
    assert gen['checks'][0]['facts']['flag49'] == 0
    assert gen['checks'][-1]['facts']['flag49'] == 1
    assert gen['checks'][-1]['facts']['hp'] == 96
    assert gen['checks'][-1]['pass'] == gen['frames']


def test_chained_clozer_boss_discloses_only_entrance_position_join():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    gen = by_id['seg_clozer_chained_generator']
    for name in ('card-clozer-chained-gen-boss-join',):   # m7-pcplay56: the boss join twin retired (no loaders)
        card = by_id[name]
        assert card['start'] == gen['start'] and card['press_file'] == gen['press_file']
        assert card['input_sha256'] == gen['input_sha256']
        assert card['card'] == dict(generate=True, at=gen['frames'] + 1, files=1, chain='copy',
                                    stage=19, entry=8, pos='-1280,-769,-1344,2048')
        assert 'DISCLOSED JOIN CARD' in card['evidence']
        assert all(c['pass'] < card['card']['at'] < card['frames'] for c in card['checks'])
    boss = by_id['seg_clozer_chained_boss']
    assert boss['start'] == 'card-clozer-chained-gen-boss-join' and 'card' not in boss
    end = boss['checks'][-1]
    assert end['pass'] == boss['frames'] and end['facts']['hp'] == 1
    assert all(end['facts'][f] == 1 for f in ('flag53', 'flag534', 'flag535', 'flag536', 'flag49'))
    saved = by_id['card-clozer-chained-boss']
    assert saved['start'] == boss['start'] and saved['press_file'] == boss['press_file']
    assert saved['card'] == dict(generate=True, at=boss['frames'] + 1, files=1, chain='copy')


def test_chained_clozer_console_return_has_no_position_override():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    for name in ('card-clozer-chained-console-join', 'card-clozer-chained-gen-console-join'):
        card = by_id[name]
        assert card['start'] == 'card-clozer-chained-boss'
        assert card['card'] == dict(generate=True, at=18665, files=1, chain='copy')
        end = card['checks'][-1]['facts']
        assert (end['stage'], end['area'], end['hp']) == (19, 2, 33)
        assert all(end[f] == 1 for f in ('flag49', 'flag53', 'flag534', 'flag535', 'flag536'))
        assert all(c['pass'] < card['card']['at'] < card['frames'] for c in card['checks'])
    keys = by_id['seg_clozer_chained_console_keys']
    assert keys['start'] == 'card-clozer-chained-console-join' and 'card' not in keys
    assert keys['checks'][-1]['facts']['flag44'] == keys['checks'][-1]['facts']['flag21'] == 1
    ret = by_id['seg_clozer_chained_flutter_return']
    assert ret['start'] == 'card-clozer-chained-gen-console-join' and 'card' not in ret
    assert ret['press_files'][0] == keys['press_file']
    assert ret['checks'][-1]['facts']['stage'] == 23
    assert ret['checks'][-1]['facts']['hp'] == 96


def test_chained_air_boundary_keeps_decomp_recipe_root():
    by_id = {e['id']: e for e in yaml.safe_load((ROOT / 'config/release_milestones.yaml').read_text())['milestones']}
    assert {'seg_clozer_air_battle_win',  # seg_clozer_air_join_card: retired by lane6 m7-pcplay39
            'seg_ch8_city_walk', 'seg_ch8_heal_card'} <= by_id.keys()
    for name in ('seg_clozer_chained_air_battle', 'seg_clozer_air_buster_boundary'):
        route = by_id[name]
        assert route['start'] == 'card-clozer-chained-gen-console-join'
        assert 'card' not in route
        assert route['checks'][-1]['facts']['chapter'] == 7


RECIPE_CLOZER_FILES = [
    'config/pc_play_seg_lake_connected.press', 'config/pc_play_seg_lake_takeoff_join.press',
    'config/pc_play_seg_flutter_clozer.press', 'config/pc_play_seg_clozer_console_chain.press',
    'config/pc_play_seg_clozer_area3_door.press',
]


def test_clozer_two_keys_continues_key534_unforged():
    # m7-pcplay37: the recipe's five files and pcplay36's key534 file unchanged, then area 9 and the left chest by inputs: both side keys, no new forge.
    # At the merge with lane3's m7-segroute52 (which joined seg_clozer_key534 onto the chained card and retired the recipe), the recipe
    # files were restored for lane6's legs and pcplay36's key534 inputs kept as pc_play_seg_clozer_recipe_key534.press, until lane3 joins them.
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    route = by_id['seg_clozer_two_keys']
    assert route['start'] == 'seg_lake_takeoff_join_card' and 'card' not in route
    assert route['press_files'][:6] == RECIPE_CLOZER_FILES + ['config/pc_play_seg_clozer_recipe_key534.press'] and len(route['press_files']) == 7
    end = route['checks'][-1]
    assert end['pass'] == route['frames'] and end['facts']['area'] == 8 and end['facts']['chapter'] == 7
    assert end['facts']['flag534'] == 1 and end['facts']['flag535'] == 1 and end['facts']['flag536'] == 0 and end['facts']['flag53'] == 0


def test_clozer_boss_won_on_the_walked_chain_and_saved_without_a_forge():
    # m7-pcplay44: the boss is won by inputs on pcplay43's walked chain (the ledge lift's files plus one leg); its card is the
    # chain's own save (no stage, entry or position forged) and seg_clozer_boss_join_card is retired
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    assert 'seg_clozer_boss_join_card' not in by_id
    boss, lift, card = by_id['seg_clozer_boss'], by_id['seg_clozer_ledge_lift'], by_id['seg_clozer_boss_card']
    assert boss['start'] == lift['start'] == card['start'] == 'seg_lake_takeoff_join_card' and 'card' not in boss
    assert boss['press_files'] == lift['press_files'] + ['config/pc_play_seg_clozer_chain_boss.press'] == card['press_files']
    assert boss['input_sha256'] == card['input_sha256']
    assert card['card'] == dict(generate=True, at=boss['frames'], files=1, chain='copy')
    win = {c['pass']: c['facts'] for c in boss['checks']}
    assert win[134966]['area'] == 7 and win[134966]['flag53'] == 1 and win[134966]['flag536'] == 0 and win[134966]['hp'] == 57
    end = boss['checks'][-1]
    assert end['pass'] < boss['frames'] and end['facts']['area'] == 8 and end['facts']['flag53'] == 1 and end['facts']['hp'] == 53
    assert end['facts']['flag534'] == 1 and end['facts']['flag535'] == 1 and end['facts']['flag536'] == 1 and end['facts']['flag44'] == 0
    assert (end['facts']['x'], end['facts']['z']) == (3741, 736)


def test_clozer_console_join_card_forges_only_the_position():
    # m7-pcplay37: the console's disclosed join card is seg_clozer_boss's chain saved with a forged position only
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    card = by_id['seg_clozer_console_join_card']
    # m7-pcplay44: the console's join card is the boss card Continued (card 1) and saved with the same forged position
    assert card['start'] == 'seg_clozer_boss_card' and card['press_file'] == 'config/release_inputs/continue_card1.press'
    assert card['checks'][-1]['facts']['hp'] == 80 and card['checks'][-1]['facts']['flag53'] == card['checks'][-1]['facts']['flag536'] == 1
    assert set(card['card']) == {'generate', 'at', 'files', 'chain', 'stage', 'entry', 'pos'} and card['card']['chain'] == 'copy'
    assert card['card']['at'] == 8300 and (card['card']['stage'], card['card']['entry']) == (19, 2)
    assert all(c['pass'] < card['card']['at'] for c in card['checks'])
    keys = by_id['seg_clozer_console_keys']
    assert keys['start'] == 'seg_clozer_console_join_card' and 'card' not in keys
    end = keys['checks'][-1]
    assert end['pass'] == keys['frames'] and end['facts']['flag44'] == 1 and end['facts']['flag21'] == 1
    # m7-pcplay39: the air battle won on the 0x49 chain from the Flutter return's end; the air join card is retired
    assert 'seg_clozer_air_join_card' not in by_id and 'seg_clozer_air_battle' not in by_id
    back = by_id['seg_clozer_way_back']   # m7-pcplay44: from the boss card (no forge) back to the console by inputs
    assert back['start'] == 'seg_clozer_boss_card' and 'card' not in back
    assert back['press_files'] == ['config/pc_play_seg_clozer_chain_way_back.press'] and back['checks'][-1]['facts']['hp'] == 43
    end = back['checks'][-1]['facts']
    assert back['checks'][-1]['pass'] == back['frames'] and end['flag44'] == end['flag21'] == end['flag49'] == 1 and end['hp'] > 0
    # m7-pcplay45: seg_clozer_gen_boss_join_card is retired. The Flutter return, the air battle (the Shining Laser chosen at Roll's,
    # HP 80 from Data) and chapter 8 follow the way back on the walked chain from the boss card: no card, no forge
    assert 'seg_clozer_gen_boss_join_card' not in by_id
    chain = ['config/pc_play_seg_clozer_chain_way_back.press', 'config/pc_play_seg_clozer_chain_air_win.press']
    ret = by_id['seg_clozer_flutter_return']
    win = by_id['seg_clozer_air_battle_win']
    wair = by_id['seg_clozer_way_back_air_win']
    city = by_id['seg_ch8_city_walk']
    heal = by_id['seg_ch8_heal_card']
    for e in (ret, win, wair, city, heal):
        assert e['start'] == 'seg_clozer_boss_card' and e['press_files'][:2] == chain
    for e in (ret, win, wair, city):
        assert 'card' not in e
    assert ret['press_count'] < len(rc.pressscript.parse_script('\n'.join(Path(f).read_text() for f in chain), min_hold=rc.MIN_HOLD))
    assert ret['checks'][-1]['pass'] == ret['frames'] == 33953 and ret['checks'][-1]['facts']['stage'] == 23
    assert ret['checks'][-1]['facts']['hp'] == 80 and ret['checks'][0]['facts']['hp'] == 43
    assert all(c['facts'].get('flag49', 1) == 1 for c in ret['checks'])
    for e in (win, wair):
        assert e['press_files'] == chain and e['checks'][-1]['pass'] == e['frames'] == 51579
        f = e['checks'][-1]['facts']
        assert f['chapter'] == 8 and (f['stage'], f['area'], f['hp']) == (27, 8, 44) and f['flag49'] == 1
    assert city['press_files'][2] == 'config/pc_play_seg_ch8_chain_city_walk.press'
    assert city['checks'][-1]['pass'] == city['frames'] and city['checks'][-1]['facts']['hp'] == 44
    assert heal['press_files'][2] == 'config/pc_play_seg_ch8_chain_car_heal.press'
    assert heal['card'] == dict(generate=True, at=68912, files=1, chain='copy')
    assert all(c['pass'] < heal['card']['at'] < heal['frames'] for c in heal['checks'])
    assert heal['checks'][0]['facts']['hp'] == wair['checks'][-1]['facts']['hp'] and heal['checks'][-1]['facts']['hp'] == 96  # m7-pcplay40: the Life Gauge
    assert heal['checks'][-1]['facts']['stage'] == city['checks'][-1]['facts']['stage'] == 25
    # m7-pcplay38: the generator (0x49) after the two keys
    gen = by_id['seg_clozer_generator']
    two = by_id['seg_clozer_two_keys']
    assert gen['start'] == two['start'] and gen['press_files'][:-1] == two['press_files']
    assert gen['checks'][0]['facts']['flag49'] == 0 and gen['checks'][-1]['facts']['flag49'] == 1
    assert gen['checks'][-1]['pass'] == gen['frames']
    # the generator's console join card stays by id: now the boss card's Continue with the console card's forged position
    new, old = 'seg_clozer_gen_console_join_card', 'seg_clozer_console_join_card'
    assert by_id[new]['start'] == by_id[old]['start'] == 'seg_clozer_boss_card' and by_id[new]['card'] == by_id[old]['card']
    assert by_id[new]['press_file'] == by_id[old]['press_file'] and 'DISCLOSED JOIN CARD' in by_id[new]['evidence']
    assert not [e for e in doc['milestones'] if e.get('start') == new]


def test_chapter8_chained_card_checks_kill_before_arrival_without_overrides():
    doc, _ = rc.load()
    entries = {e['id']: e for e in doc['milestones']}
    win, card = (entries[k] for k in ('seg_clozer_chained_air_buster_win', 'card-ch8-chained'))
    assert win['start'] == card['start'] == 'card-clozer-chained-gen-console-join'
    assert card['card'] == dict(generate=True, at=38205, files=1, chain='copy')
    killed = next(c for c in win['checks'] if c['facts'].get('flag607') == 1)
    arrived = win['checks'][-1]
    assert killed['pass'] < arrived['pass'] < card['card']['at'] < card['frames']
    assert killed['facts']['chapter'] == 7 and arrived['facts']['chapter'] == 8
    assert arrived['facts']['pending_chapter'] == 8 and arrived['facts']['flag2a'] == 1
    assert arrived['facts']['stage'] == 27 and arrived['facts']['area'] == 8 and arrived['facts']['hp'] > 0
    # The winning route must keep the previously reviewed first two phases byte-for-byte at the pad.
    prefix = entries['seg_clozer_air_buster_boundary']
    assert rc.pressscript.pass_masks(prefix['_presses'], prefix['frames']) == rc.pressscript.pass_masks(win['_presses'], prefix['frames'])


def test_chapter8_chained_heal_card_preserves_live_damage_until_energy_charge():
    doc, _ = rc.load()
    entries = {e['id']: e for e in doc['milestones']}
    route, card = (entries[k] for k in ('seg_ch8_chained_city_walk', 'card-ch8-chained-heal'))
    assert route['start'] == card['start'] == 'card-clozer-chained-gen-console-join'
    assert route['press_files'] == card['press_files'] == [
        'config/pc_play_seg_clozer_air_win_chained.press',
        'config/pc_play_seg_ch8_car_heal_chained.press',
    ]
    assert card['card'] == dict(generate=True, at=53001, files=1, chain='copy')
    before, after = route['checks'][1:3]
    assert before['facts']['gmode'] == after['facts']['gmode'] == 5
    assert before['facts']['hp'] == 46 and after['facts']['hp'] == 96
    end = route['checks'][-1]
    assert after['pass'] < end['pass'] < card['card']['at'] < card['frames']
    assert end['facts']['stage'] == 25 and end['facts']['area'] == 3
    assert end['facts']['chapter'] == end['facts']['pending_chapter'] == 8
    air = entries['seg_clozer_chained_air_buster_win']
    assert rc.pressscript.pass_masks(air['_presses'], air['frames'] - 1) == rc.pressscript.pass_masks(route['_presses'], air['frames'] - 1)


@pytest.mark.parametrize('field', ['flag44b', 'flag563', 'flag4c8'])
def test_weapon_route_flags_are_facts(tmp_path, field):
    # m7-pcplay43: the raised west chest (0x44B), the Guidance Unit (0x563) and the developed Active Buster (0x4C8)
    e = entry()
    e['checks'] = [{'pass': 20, 'facts': {field: 1}, 'evidence': 'the weapon route'}]
    rc.load(manifest(tmp_path, [e]), tmp_path)
    assert rc.wrong_fact(e['checks'], f'S pass=20 {field}=1\n') is None
    assert field in rc.wrong_fact(e['checks'], f'S pass=20 {field}=0\n')


def test_chosen_special_weapon_is_a_fact(tmp_path):
    # m7-pcplay45: Player_work +0x172, the weapon Change Weapon at Roll's chooses (13 = the Shining Laser), apart from `mode` (+0x170)
    e = entry()
    e['checks'] = [{'pass': 20, 'facts': {'wsel': 13, 'mode': 0}, 'evidence': 'the swap in the Flutter'}]
    rc.load(manifest(tmp_path, [e]), tmp_path)
    assert rc.wrong_fact(e['checks'], 'S pass=20 mode=0 wsel=13\n') is None
    assert 'wsel' in rc.wrong_fact(e['checks'], 'S pass=20 mode=0 wsel=8\n')
    import jev_run
    assert 'wsel' in jev_run.OPTIONAL_KEYS


def test_woods_boss_flag_is_a_fact(tmp_path):
    # m7-pcplay46: scene flag 0x604, set only by the Woods boss's death handler (st0a func_8010E254 state 3)
    e = entry()
    e['checks'] = [{'pass': 20, 'facts': {'flag604': 1}, 'evidence': 'the boss won'}]
    rc.load(manifest(tmp_path, [e]), tmp_path)
    assert rc.wrong_fact(e['checks'], 'S pass=20 flag604=1\n') is None
    assert 'flag604' in rc.wrong_fact(e['checks'], 'S pass=20 flag604=0\n')
    import jev_run
    assert 'flag604' in jev_run.OPTIONAL_KEYS


def _checks(entry):
    return {c['pass']: c['facts'] for c in entry['checks']}


def test_pcplay43_two_keys_and_generator_facts():
    # m7-pcplay43 (review P2-3): area 9 door 1's turn re-recorded, HP 31 kept, ends 294 passes earlier
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    keys = by_id['seg_clozer_two_keys']
    assert keys['frames'] == 112536
    k = _checks(keys)
    assert k[111906]['area'] == 8 and k[111906]['hp'] == 31
    assert k[112536]['hp'] == 31 and k[112536]['flag534'] == k[112536]['flag535'] == 1 and k[112536]['flag536'] == 0
    gen = by_id['seg_clozer_generator']
    assert gen['frames'] == 114506
    g = _checks(gen)
    assert g[113506]['hp'] == 31 and g[113506]['flag49'] == 0
    assert g[114506]['hp'] == 31 and g[114506]['flag49'] == 1 and g[114506]['area'] == 8


def test_pcplay43_walked_chain_weapon_part_and_climb_facts():
    # m7-pcplay43 (review P2-3): the Guidance Unit's chest, the part used up at Roll's, the Active Buster, Data's charge, mode 8
    # down to area 6, the climb to -577 and the arena floor; each entry starts where the one before it ends
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    order = ['seg_clozer_generator', 'seg_clozer_gen_flutter', 'seg_clozer_flutter_buster', 'seg_clozer_down_panel',
             'seg_clozer_ledge_lift']
    for a, b in zip(order, order[1:]):
        ea, eb = by_id[a], by_id[b]
        assert eb['start'] == ea['start'] == 'seg_lake_takeoff_join_card' and 'card' not in eb
        assert eb['press_files'][:len(ea['press_files'])] == ea['press_files'] and len(eb['press_files']) == len(ea['press_files']) + 1
        assert eb['frames'] > ea['frames']
    fl = _checks(by_id['seg_clozer_gen_flutter'])
    assert fl[122970]['flag44b'] == fl[122970]['flag563'] == 1 and fl[122970]['flag4c8'] == 0 and fl[122970]['y'] == -769
    assert fl[125200]['hp'] == 31 and fl[125200]['flag563'] == 1
    bu = _checks(by_id['seg_clozer_flutter_buster'])
    assert bu[125740]['flag563'] == 0 and bu[125740]['flag4c8'] == 0 and bu[125740]['gmode'] == 5
    assert bu[127272]['flag563'] == 0 and bu[127272]['flag4c8'] == 1 and bu[127272]['hp'] == 80
    dp = _checks(by_id['seg_clozer_down_panel'])
    assert all(f['mode'] == 8 for f in dp.values())
    assert dp[131528]['area'] == 6 and dp[132150]['hp'] == 80
    ll = _checks(by_id['seg_clozer_ledge_lift'])
    assert ll[132360]['area'] == 6 and ll[132360]['y'] == -577 and ll[132360]['hp'] == 77
    assert ll[133380]['area'] == 7 and ll[133380]['y'] == -1153
    assert ll[134418]['area'] == 7 and ll[134418]['y'] == -38 and ll[134418]['flag49'] == ll[134418]['flag4c8'] == 1


def test_pcplay43_boss_join_cards_saved_at_the_new_ends():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    assert 'seg_clozer_boss_join_card' not in by_id   # m7-pcplay44: retired (the boss is won on the walked chain)
    assert 'seg_clozer_gen_boss_join_card' not in by_id   # m7-pcplay45: retired (the air battle is won on the walked chain)


def test_pcplay48_lane3_chain_reaches_the_raised_walk_by_inputs():
    # m7-pcplay48: lane3's chain from card-clozer-chained-keys535-534 onto area 8's raised walk, the boss and the right chest by inputs
    # (the Guidance Unit chest, the Active Buster at Roll's, tile 278, the ledge lift); lane3's join card and its entries are unchanged
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    files = ['config/pc_play_seg_clozer_generator_chained.press', 'config/pc_play_pcplay_chained_clozer.press']
    walk, boss, card = (by_id[f'pcplay_chained_clozer_{n}'] for n in ('raised_walk', 'boss', 'boss_card'))
    for e in (walk, boss, card):
        assert e['start'] == 'card-clozer-chained-keys535-534' and e['press_files'] == files and e['cd_timing'] == 'cpu'
        assert e['input_sha256'] == walk['input_sha256']
    assert 'card' not in walk and 'card' not in boss and walk['press_count'] == 2124 and 'press_count' not in boss
    assert card['card'] == {'generate': True, 'at': 29400, 'files': 1, 'chain': 'copy'}
    w = {c['pass']: c['facts'] for c in walk['checks']}
    assert w[14970]['flag563'] == w[14970]['flag44b'] == 1 and w[19600]['wsel'] == 8 and w[19600]['flag4c8'] == 1
    assert (w[28790]['area'], w[28790]['x'], w[28790]['y'], w[28790]['z']) == (8, -1280, -769, -1344) and w[28400]['flag53'] == 1
    end = boss['checks'][-1]
    assert end['pass'] == 29390 and card['checks'] == [end]
    assert (end['facts']['x'], end['facts']['z'], end['facts']['yaw'], end['facts']['hp'], end['facts']['flag536']) == (3741, 736, 2968, 31, 1)
    # lane3's entries keep their join card (lane3 re-places them)
    assert by_id['seg_clozer_chained_boss']['start'] == by_id['card-clozer-chained-boss']['start'] == 'card-clozer-chained-gen-boss-join'


def test_pcplay51_museum_opened_by_inputs():
    # m7-pcplay51: the museum (stage 28) opened by inputs on the earned card-forest-entrance: the painter girl, the Market's Lipstick
    # 0x549 and the painter's scene (flag 0x37 unlocks stage 8 door 4, st08 func_80100578), then the museum's area 1
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['museum-open']
    assert e['start'] == 'card-forest-entrance' and e['press_file'] == 'config/pc_play_museum_open.press' and e['cd_timing'] == 'cpu'
    assert e['press_count'] == 2270 and 'card' not in e and e['frames'] == 31380
    # pcplay51 review P2: the start card's forged equipment is disclosed
    assert 'INHERITED FORGE' in e['evidence'] and 'uptown_nolife' in e['evidence']
    (c,) = e['checks']
    f = c['facts']
    assert c['pass'] == 31370 and (f['stage'], f['area'], f['x'], f['y'], f['z'], f['hp'], f['chapter']) == (28, 1, -128, -1, 128, 90, 2)


def test_jump_springs_facts(tmp_path):
    # m7-pcplay52: 0x521, the Jump Springs Roll develops from the Spring Set, and bit 0 of Player_work +0x16B, their START-screen switch
    e = entry()
    e['checks'] = [{'pass': 20, 'facts': {'flag521': 1, 'jump': 1}, 'evidence': 'developed and equipped'}]
    rc.load(manifest(tmp_path, [e]), tmp_path)
    assert rc.wrong_fact(e['checks'], 'S pass=20 flag521=1 jump=1\n') is None
    assert 'jump' in rc.wrong_fact(e['checks'], 'S pass=20 flag521=1 jump=0\n')
    import jev_run
    assert 'flag521' in jev_run.OPTIONAL_KEYS and 'jump' in jev_run.OPTIONAL_KEYS


def test_pcplay52_jump_springs_earned_by_inputs():
    # m7-pcplay52: on the earned card-cardon-chapter4, Roll develops the earned Spring Set into the Jump Springs (0x521), the START
    # screen equips them (+0x16B bit 0), and the sprung jump opens stage 14's ledge: stage 9 areas 1 and 5 by inputs
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['jump-springs-earned']
    assert e['start'] == 'card-cardon-chapter4' and e['press_file'] == 'config/pc_play_jump_springs.press' and e['cd_timing'] == 'cpu'
    assert e['press_count'] == 1530 and 'card' not in e and e['frames'] == 23710
    assert 'INHERITED FORGE' in e['evidence'] and 'uptown_nolife' in e['evidence']
    got = [(c['pass'], c['facts']['stage'], c['facts']['area'], c['facts']['flag521'], c['facts']['jump']) for c in e['checks']]
    assert got == [(14650, 12, 0, 1, 1), (18800, 9, 1, 1, 1), (23700, 9, 5, 1, 1)]


def test_earned_lake_takeoff_preserves_recipe_and_checks_every_checkpoint():
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    card = by_id['card-lake-earned-takeoff-survey']
    assert card['start'] == 'card-earned-cardon-chapter4-survey'
    assert card['frames'] == 33498  # m7-pcplay71: the Uptown road walked clear of the traffic cars (-506)
    assert card['card'] == {'generate': True, 'at': 33497, 'files': 1, 'chain': 'copy'}
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_takeoff.press'
    assert [(c['pass'], c['facts']) for c in card['checks']] == [
        (8000, dict(stage=14, win=33, area=0, hp=80, x=656, y=-481, z=2848, yaw=3052,
                    gmode=3, msg=0, chapter=4, pending_chapter=4)),
        (11000, dict(stage=12, win=31, area=0, hp=80, x=33, y=-1, z=-31, yaw=0,
                     gmode=3, msg=0, chapter=4, pending_chapter=4)),
        (23000, dict(stage=12, win=31, area=0, hp=80, x=-6916, y=-1, z=8613, yaw=3296,
                     gmode=3, msg=0, chapter=4, pending_chapter=4)),
        (32884, dict(stage=8, win=27, area=0, hp=80, x=-7135, y=-1025, z=2276, yaw=1064,
                     gmode=3, msg=0, chapter=4, pending_chapter=4)),
        (33494, dict(stage=13, win=32, area=0, hp=80, x=-1664, y=-129, z=1376, yaw=3072,
                     gmode=3, msg=0, chapter=4, pending_chapter=4, flag53d=1, flag521=1))]
    recipe = by_id['seg_lake_takeoff_join_card']
    assert recipe['card']['pos'] == '-1280,-129,1280,0'
    assert recipe['card']['car'] == '8,0'
    assert recipe['card']['equipment'] == 'lake_boat_jump_nolife'
    assert recipe['card']['set_flags'] == [0x1e, 0x528, 0x53d]


def test_earned_lake_first_boat_starts_from_the_copied_takeoff_card():
    doc, _ = rc.load()
    entries = {e['id']: e for e in doc['milestones']}
    route = entries['seg_lake_earned_boat1']
    assert route['start'] == 'card-lake-earned-takeoff-survey'
    assert 'card' not in route
    assert route['press_file'] == 'config/pc_play_seg_lake_earned_boat1.press'
    assert route['frames'] == 43812
    assert [(c['pass'], c['facts']) for c in route['checks']] == [
        (31400, dict(stage=11, area=2, win=30, x=2074, y=-610, z=3137, yaw=2048,
                     hp=80, gmode=3, msg=1, chapter=5, pending_chapter=5)),
        (43812, dict(stage=13, area=0, win=30, x=1800, y=-129, z=-40, yaw=0,
                     hp=80, gmode=1, msg=0, chapter=5, pending_chapter=5))]


@pytest.mark.parametrize('field', ['flag53d', 'flag521'])
def test_earned_takeoff_requires_support_and_springs(field):
    doc, _ = rc.load()
    card = next(e for e in doc['milestones'] if e['id'] == 'card-lake-earned-takeoff-survey')
    check = card['checks'][-1]
    facts = check['facts']
    good = f"S pass={check['pass']} " + ' '.join(f'{k}={v}' for k, v in facts.items())
    assert rc.wrong_fact([check], good) is None
    for value in (0, None):
        changed = dict(facts)
        if value is None:
            del changed[field]
        else:
            changed[field] = value
        log = f"S pass={check['pass']} " + ' '.join(f'{k}={v}' for k, v in changed.items())
        assert field in rc.wrong_fact([check], log)


def test_earned_range_shop_card_has_no_overrides_and_checks_loadout_and_money():
    doc, _ = rc.load()
    card = next(e for e in doc['milestones'] if e['id'] == 'card-lake-earned-range-takeoff-survey')
    assert card['start'] == 'card-earned-cardon-chapter4-survey'
    assert card['frames'] == 42604
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_range.press'
    assert card['card'] == {'generate': True, 'at': 42603, 'files': 1, 'chain': 'copy'}
    assert [(c['pass'], c['facts']) for c in card['checks']] == [(42600, {'stage': 13, 'win': 32, 'area': 0, 'hp': 80, 'x': -1664, 'y': -129, 'z': 1376, 'yaw': 3072, 'gmode': 3, 'msg': 0, 'chapter': 4, 'pending_chapter': 4, 'flag53d': 1, 'flag521': 1, 'zenny_raw': 1, 'buster_attack': 1, 'buster_energy': 0, 'buster_range': 2, 'buster_rapid': 0, 'part0': 14, 'part1': 12, 'part2': 0, 'flag50b': 1, 'flag50d': 1, 'flag50f': 0})]
    check = card['checks'][0]
    for key in check['facts']:
        changed = dict(check['facts'])
        changed[key] += 1
        line = 'S pass=42600 ' + ' '.join(f'{k}={v}' for k, v in changed.items())
        assert key in rc.wrong_fact([check], line)


def test_earned_boat1_copy_card_preserves_win_and_loadout():
    doc, _ = rc.load()
    card = next(e for e in doc['milestones'] if e['id'] == 'card-lake-earned-boat1-won-survey')
    old = next(e for e in doc['milestones'] if e['id'] == 'seg_lake_earned_boat1')
    assert card['start'] == old['start'] == 'card-lake-earned-takeoff-survey'
    assert card['press_file'] == old['press_file']
    assert card['frames'] == 43812
    assert card['card'] == {'generate': True, 'at': 43811, 'files': 1, 'chain': 'copy'}
    check = card['checks'][0]
    assert check['pass'] == 43810
    assert check['facts'] == dict(old['checks'][-1]['facts'], zenny_raw=38, flag53d=1, flag521=1, buster_attack=1, buster_energy=1, buster_range=0, buster_rapid=0, part0=14, part1=16, part2=0)
    for key in check['facts']:
        changed = dict(check['facts'])
        changed[key] += 1
        line = 'S pass=43810 ' + ' '.join(f'{k}={v}' for k, v in changed.items())
        assert key in rc.wrong_fact([check], line)


def test_earned_pair_card_checks_purchased_parts_and_money_without_override():
    doc, _ = rc.load()
    card = next(e for e in doc['milestones'] if e['id'] == 'card-lake-earned-pair-takeoff-survey')
    assert card['start'] == 'card-lake-earned-boat1-won-survey'
    assert card['frames'] == 26390
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_pair.press'
    assert card['card'] == {'generate': True, 'at': 26389, 'files': 1, 'chain': 'copy'}
    assert [(c['pass'], c['facts']) for c in card['checks']] == [(26380, {'stage': 13, 'win': 32, 'area': 0, 'x': -1664, 'y': -129, 'z': 1376, 'yaw': 1072, 'hp': 72, 'gmode': 3, 'msg': 0, 'chapter': 5, 'pending_chapter': 5, 'zenny_raw': 28, 'flag53d': 1, 'flag521': 1, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for key in card['checks'][0]['facts']:
        changed = dict(card['checks'][0]['facts'])
        changed[key] += 1
        line = 'S pass=26380 ' + ' '.join(f'{k}={v}' for k, v in changed.items())
        assert key in rc.wrong_fact(card['checks'], line)


def test_earned_interception_cards_preserve_both_wins_and_ruins_handoff():
    doc, _ = rc.load()
    assert len(doc["milestones"]) == 373  # m7-stagecover3 adds the unmodified Forest save and museum replay; m7-retire5 retires card-earned-road-604-survey
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-boats-won-survey')
    assert card['start'] == 'card-lake-earned-boat1-won-survey'
    assert card['frames'] == 41840
    assert card['press_count'] == 4309
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_intercept.press'
    assert card['card'] == {'generate': True, 'at': 41839, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(41838, {'stage': 11, 'win': 30, 'area': 2, 'x': -512, 'y': -257, 'z': -768, 'yaw': 2048, 'hp': 72, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'boat_hp': 494, 'boat_max': 2048, 'zenny_raw': 28, 'flag53d': 1, 'flag521': 1, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for key in card["checks"][0]["facts"]:
        changed = dict(card["checks"][0]["facts"])
        changed[key] += 1
        line = "S pass=" + str(card["checks"][0]["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
        assert key in rc.wrong_fact(card["checks"], line)
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-ruins-survey')
    assert card['start'] == 'card-lake-earned-boat1-won-survey'
    assert card['frames'] == 45000
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_intercept.press'
    assert card['card'] == {'generate': True, 'at': 44999, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(44996, {'stage': 20, 'win': 39, 'area': 0, 'x': 256, 'y': -34, 'z': -29440, 'yaw': 2048, 'hp': 72, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'boat_hp': 494, 'boat_max': 2048, 'zenny_raw': 28, 'flag53d': 1, 'flag521': 1, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for key in card["checks"][0]["facts"]:
        changed = dict(card["checks"][0]["facts"])
        changed[key] += 1
        line = "S pass=" + str(card["checks"][0]["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
        assert key in rc.wrong_fact(card["checks"], line)



def test_lake_life_key_chain_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    assert len(doc["milestones"]) == 373  # m7-retire5: - card-earned-road-604-survey = 373; m7-stagecover3: + Forest save and museum replay = 374; m7-relcover2fix: + stage00-live-card = 372; m7-relcover2: 369 + town-arrival and death-continue-title = 371; before it: merge of master into decomp for m7-segroute109: 368 on master (decomp t50 + lane3 t49: seg_lake_earned_mb_maingate_omega_ending and the Ω win card retired, seg_lake_earned_mb_maingate_omega_through added) + m7-segroute108's seg_lake_earned_mb_maingate_ending = 369
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-ruins-survey')
    assert card['milestone'] == 'seg_lake_earned_life_ruins'
    assert card['start'] == 'card-lake-earned-boat1-won-survey'
    assert card['frames'] == 52500
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_ruins.press'
    assert card['input_sha256'] == '4328248387fed417e9507ae09a520440b2cfcb16c1b521342110b51589b664cf'
    assert card['card'] == {'generate': True, 'at': 52498, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(24808, {'stage': 4, 'win': 23, 'area': 1, 'x': -32, 'y': -1, 'z': 304, 'yaw': 0, 'hp': 96, 'gmode': 3, 'msg': 14, 'chapter': 5, 'pending_chapter': 5, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 148, 'buster_attack': 1, 'buster_energy': 1, 'buster_range': 0, 'buster_rapid': 0, 'part0': 14, 'part1': 16, 'part2': 0}), (25096, {'stage': 4, 'win': 23, 'area': 1, 'x': -32, 'y': -1, 'z': 304, 'yaw': 0, 'hp': 96, 'gmode': 3, 'msg': 14, 'chapter': 5, 'pending_chapter': 5, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 1, 'buster_energy': 1, 'buster_range': 0, 'buster_rapid': 0, 'part0': 14, 'part1': 16, 'part2': 0}), (35688, {'stage': 13, 'win': 32, 'area': 0, 'x': -1664, 'y': -129, 'z': 1376, 'yaw': 1072, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 5, 'pending_chapter': 5, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0}), (49368, {'stage': 11, 'win': 30, 'area': 2, 'x': -512, 'y': -257, 'z': -768, 'yaw': 2048, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 524, 'boat_max': 2048, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0}), (52496, {'stage': 20, 'win': 39, 'area': 0, 'x': 256, 'y': -34, 'z': -29440, 'yaw': 2048, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 524, 'boat_max': 2048, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-key1-survey')
    assert card["press_count"] == 560  # Save at12620 exits before the final CIRCLE down.
    assert card['milestone'] == 'seg_lake_earned_life_key1'
    assert card['start'] == 'card-lake-earned-life-ruins-survey'
    assert card['frames'] == 12622
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_key1.press'
    assert card['input_sha256'] == '5dab3d34c87caa059eab6f427da82d4df813ad2749b12a72fff92853e3e650a4'
    assert card['card'] == {'generate': True, 'at': 12620, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(12616, {'stage': 20, 'win': 39, 'area': 1, 'x': -5831, 'y': -769, 'z': -15627, 'yaw': 1084, 'hp': 66, 'gmode': 3, 'msg': 1, 'chapter': 6, 'pending_chapter': 6, 'flag606': 1, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-key2-survey')
    assert card['milestone'] == 'seg_lake_earned_life_key2'
    assert card['start'] == 'card-lake-earned-life-key1-survey'
    assert card['frames'] == 11792
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_key2.press'
    assert card['input_sha256'] == 'c9d9a9e990394d7e129416837c448fed3b98894954e420556bd46f4e3b228dca'
    assert card['card'] == {'generate': True, 'at': 11790, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(11788, {'stage': 20, 'win': 39, 'area': 2, 'x': -5290, 'y': -769, 'z': -6416, 'yaw': 1048, 'hp': 48, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag606': 1, 'flag607': 1, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-key2-home-survey')
    assert card['milestone'] == 'seg_lake_earned_life_key2_home'
    assert card['start'] == 'card-lake-earned-life-key2-survey'
    assert card['frames'] == 9402
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_key2_home.press'
    assert card['input_sha256'] == '0e2e00c51dd3d991989adfaa5a18b3426bb48b6ed2fb98780cd4b62a7be1b767'
    assert card['card'] == {'generate': True, 'at': 9400, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(9396, {'stage': 20, 'win': 39, 'area': 1, 'x': 1280, 'y': -769, 'z': -11168, 'yaw': 0, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag606': 1, 'flag607': 1, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-key3-survey')
    assert card['milestone'] == 'seg_lake_earned_life_key3'
    assert card['start'] == 'card-lake-earned-life-key2-home-survey'
    assert card['frames'] == 11902
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_key3.press'
    assert card['input_sha256'] == '98dc27f96b4d1acb0bd6dfd235579f9d95748a4e07e5de1cd75cc610d295e917'
    assert card['card'] == {'generate': True, 'at': 11900, 'files': 1, 'chain': 'copy'}
    assert [(c["pass"], c["facts"]) for c in card["checks"]] == [(11896, {'stage': 20, 'win': 39, 'area': 2, 'x': 7344, 'y': -769, 'z': -6392, 'yaw': 3048, 'hp': 48, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag606': 1, 'flag607': 1, 'flag608': 1, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0})]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_gate_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-gate-survey')
    assert card['milestone'] == 'seg_lake_earned_life_gate'
    assert card['start'] == 'card-lake-earned-life-key3-survey'
    assert card['frames'] == 24116
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_gate.press'
    assert card['input_sha256'] == 'e780f1c707d75b6e08e791651ebd9ebac6d087a75604df61b690863562a52dc2'
    assert card['card'] == {'generate': True, 'at': 24114, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 24112, 'facts': {'stage': 20, 'win': 39, 'area': 4, 'x': -223, 'y': -97, 'z': 321, 'yaw': 12, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag605': 1, 'flag606': 1, 'flag607': 1, 'flag608': 1, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_boss_won_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-boss-won-survey')
    assert card['milestone'] == 'seg_lake_earned_life_boss_won'
    assert card['start'] == 'card-lake-earned-life-gate-survey'
    assert card['frames'] == 16000
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_boss_won.press'
    assert card['input_sha256'] == 'f8c1c3d3d9373d3122fa4d964735a885bc7e5717b26768b110c21f9e44aebcb1'
    assert card['card'] == {'generate': True, 'at': 15998, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 15996, 'facts': {'stage': 20, 'win': 39, 'area': 4, 'x': -123, 'y': -1, 'z': -8376, 'yaw': 2384, 'hp': 32, 'gmode': 3, 'msg': 0, 'chapter': 6, 'pending_chapter': 6, 'flag605': 1, 'flag606': 1, 'flag607': 1, 'flag608': 1, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_takeoff_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-takeoff-survey')
    assert card['milestone'] == 'seg_lake_earned_life_takeoff'
    assert card['start'] == 'card-lake-earned-life-boss-won-survey'
    assert card['frames'] == 41000
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_takeoff.press'
    assert card['input_sha256'] == 'a785c5c6fdc1a6b29d95ee906d12771b766570e9a5d3ffba375b335d575d5aa2'
    assert card['card'] == {'generate': True, 'at': 40998, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 40996, 'facts': {'stage': 27, 'win': 46, 'area': 6, 'x': -64, 'y': -1, 'z': 192, 'yaw': 2048, 'hp': 16, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_area5_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-area5-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_area5'
    assert card['start'] == 'card-lake-earned-life-takeoff-survey'
    assert card['frames'] == 26736
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_area5.press'
    assert card['input_sha256'] == '7b89bf75a7f769cb9afb93278b59f72d232ddb8791b56bb1494550ecafc1fb6e'
    assert card['card'] == {'generate': True, 'at': 26735, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 26732, 'facts': {'stage': 19, 'win': 38, 'area': 5, 'x': -4864, 'y': -769, 'z': -1312, 'yaw': 2048, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 10, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 0, 'flag535': 0, 'flag536': 0, 'flag49': 0, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_area9_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-area9-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_area9'
    assert card['start'] == 'card-lake-earned-life-clozer-area5-survey'
    assert card['frames'] == 8280
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_area9.press'
    assert card['input_sha256'] == 'bfe9e7d09d2f1cbe1ccdb0f2f2e18da92ed58c2f7bb0b4448f88e0666791896d'
    assert card['card'] == {'generate': True, 'at': 8279, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 8276, 'facts': {'stage': 19, 'win': 38, 'area': 9, 'x': -4352, 'y': -1153, 'z': -672, 'yaw': 0, 'hp': 56, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 0, 'flag535': 0, 'flag536': 0, 'flag49': 0, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_key535_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-key535-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_key535'
    assert card['start'] == 'card-lake-earned-life-clozer-area9-survey'
    assert card['frames'] == 8870
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_key535.press'
    assert card['input_sha256'] == '0e702241f0e19c2aec2d50ba5a3ed57ccdd1ce41e912d2c478fc197c40beb599'
    assert card['card'] == {'generate': True, 'at': 8868, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 8864, 'facts': {'stage': 19, 'win': 38, 'area': 8, 'x': -6200, 'y': -1, 'z': 781, 'yaw': 1048, 'hp': 16, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 0, 'flag535': 1, 'flag536': 0, 'flag49': 0, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_generator_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-generator-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_generator'
    assert card['start'] == 'card-lake-earned-life-clozer-key535-survey'
    assert card['frames'] == 7334
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_generator.press'
    assert card['input_sha256'] == '7fb65e5746caf3e18055452ad45e014d5391584cc2bfcd6b09e8907bdfb3ae1d'
    assert card['card'] == {'generate': True, 'at': 7332, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 7328, 'facts': {'stage': 19, 'win': 38, 'area': 8, 'x': -41, 'y': -1, 'z': 833, 'yaw': 3048, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 0, 'flag535': 1, 'flag536': 0, 'flag49': 1, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_guidance_flutter_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-guidance-flutter-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_guidance_flutter'
    assert card['start'] == 'card-lake-earned-life-clozer-generator-survey'
    assert card['frames'] == 14800
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_guidance_flutter.press'
    assert card['input_sha256'] == '5156efb66943ba7638940305b9230db0b14ded7689f21c00f8549e8322c6f4b8'
    assert card['card'] == {'generate': True, 'at': 14798, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 14796, 'facts': {'stage': 19, 'win': 38, 'area': 11, 'x': -424, 'y': -1, 'z': -192, 'yaw': 2048, 'hp': 64, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 0, 'flag535': 1, 'flag536': 0, 'flag49': 1, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive end-state mechanism read; input-earned continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_active_flutter_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-active-flutter-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_active_flutter'
    assert card['start'] == 'card-lake-earned-life-clozer-guidance-flutter-survey'
    assert card['frames'] == 7500
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_active_flutter.press'
    assert card['input_sha256'] == '56a3a5dd7e56b94ff40500afbe61c81ea484521a8257f2ab5d2c8d5a3996e232'
    assert card['card'] == {'generate': True, 'at': 7498, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 7496, 'facts': {'stage': 19, 'win': 38, 'area': 11, 'x': -64, 'y': -1, 'z': 192, 'yaw': 2048, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 0, 'flag535': 1, 'flag536': 0, 'flag49': 1, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_key534_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-key534-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_key534'
    assert card['start'] == 'card-lake-earned-life-clozer-active-flutter-survey'
    assert card['frames'] == 9804
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_key534.press'
    assert card['input_sha256'] == '53c820bb81fd855cb11c0e673e5676d1bf53402cea7a34d0a09bfab301d2d8b5'
    assert card['card'] == {'generate': True, 'at': 9802, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 9800, 'facts': {'stage': 19, 'win': 38, 'area': 5, 'x': 5725, 'y': -769, 'z': -257, 'yaw': 3064, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 0, 'flag49': 1, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_roof_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-roof-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_roof'
    assert card['start'] == 'card-lake-earned-life-clozer-key534-survey'
    assert card['frames'] == 6478
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_roof.press'
    assert card['input_sha256'] == 'fb665c642406144870b1811dc5d7f1c0021768e092993b547c192e1c822a9888'
    assert card['card'] == {'generate': True, 'at': 6476, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 6474, 'facts': {'stage': 19, 'win': 38, 'area': 6, 'x': 797, 'y': -577, 'z': -1538, 'yaw': 0, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 0, 'flag49': 1, 'flag53': 0, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_boss_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-boss-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_boss'
    assert card['start'] == 'card-lake-earned-life-clozer-roof-survey'
    assert card['frames'] == 11826
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_boss.press'
    assert card['input_sha256'] == 'e347861b6c799c41e7d56d5f767ebf79dd1e21c6c838d96be1c33817999a837d'
    assert card['card'] == {'generate': True, 'at': 11824, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 11820, 'facts': {'stage': 19, 'win': 38, 'area': 8, 'x': 3741, 'y': -769, 'z': 758, 'yaw': 2968, 'hp': 0, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 1, 'flag49': 1, 'flag53': 1, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_console_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-console-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_console'
    assert card['start'] == 'card-lake-earned-life-clozer-boss-survey'
    assert card['frames'] == 9426
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_console.press'
    assert card['input_sha256'] == '7f894b7e59f96f5d851730bed179fd316b69e70f6d94dba514825c98c518ba7e'
    assert card['card'] == {'generate': True, 'at': 9424, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 9420, 'facts': {'stage': 19, 'win': 38, 'area': 2, 'x': 256, 'y': -97, 'z': 128, 'yaw': 2048, 'hp': 4, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 1, 'flag49': 1, 'flag53': 1, 'flag44': 0, 'flag21': 0}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_air_first_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-air-first-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_air_first'
    assert card['start'] == 'card-lake-earned-life-clozer-console-survey'
    assert card['frames'] == 23376
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_air_first.press'
    assert card['input_sha256'] == '1b7994ae46ba0328454f1cdf5c06be76872b11eabd48a120feaa1554fbe899c1'
    assert card['card'] == {'generate': True, 'at': 23374, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 23372, 'facts': {'stage': 23, 'win': 42, 'area': 3, 'x': 0, 'y': -1473, 'z': -256, 'yaw': 1024, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 7, 'pending_chapter': 7, 'flag605': 1, 'flag606': 0, 'flag607': 0, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 2848, 'boat_max': 6400, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 1, 'flag49': 1, 'flag53': 1, 'flag44': 1, 'flag21': 1}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_air_win_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-air-win-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_air_win'
    assert card['start'] == 'card-lake-earned-life-clozer-air-first-survey'
    assert card['frames'] == 26004
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_air_win.press'
    assert card['input_sha256'] == '56fcc421adb1b5d608e19f9f2cb512afe23977633b7b02e0cf18f09737813a98'
    assert card['card'] == {'generate': True, 'at': 26002, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 26000, 'facts': {'stage': 27, 'win': 46, 'area': 8, 'x': 112, 'y': -1, 'z': 216, 'yaw': 3072, 'hp': 67, 'gmode': 3, 'msg': 0, 'chapter': 8, 'pending_chapter': 8, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag2a': 1, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 1755, 'boat_max': 6400, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 1, 'flag49': 1, 'flag53': 1, 'flag44': 1, 'flag21': 1}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_seg_lake_earned_life_clozer_city_heal_checks_every_recorded_fact_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-lake-earned-life-clozer-city-heal-survey')
    assert card['milestone'] == 'seg_lake_earned_life_clozer_city_heal'
    assert card['start'] == 'card-lake-earned-life-clozer-air-win-survey'
    assert card['frames'] == 20804
    assert card['press_file'] == 'config/pc_play_seg_lake_earned_life_clozer_city_heal.press'
    assert card['input_sha256'] == '97587b671d5e46b5a449159c980c1a5c52e7325fcb6bcaf5fe7214a468d23db0'
    assert card['card'] == {'generate': True, 'at': 20802, 'files': 1, 'chain': 'copy'}
    assert card['checks'] == [{'pass': 20800, 'facts': {'stage': 25, 'win': 44, 'area': 3, 'x': -6144, 'y': -1, 'z': 8192, 'yaw': 3072, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 8, 'pending_chapter': 8, 'flag605': 0, 'flag606': 0, 'flag607': 0, 'flag2a': 1, 'flag608': 0, 'flag521': 1, 'flag53d': 1, 'boat_hp': 0, 'boat_max': 0, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag534': 1, 'flag535': 1, 'flag536': 1, 'flag49': 1, 'flag53': 1, 'flag44': 1, 'flag21': 1}, 'evidence': 'Full PC replay and passive mechanism reads; input-earned Clozer continuation, input-earned Woods via card-earned-woods-license (P-S75).'}]
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_earned_ch9_heal_terminal_checks_full_endpoint_without_overrides():
    doc, _ = rc.load()
    card = next(e for e in doc["milestones"] if e["id"] == 'card-earned-ch9-heal-terminal')
    assert {k: v for k, v in card.items() if k != '_presses'} == {'id': 'card-earned-ch9-heal-terminal', 'milestone': 'seg_earned_ch9_heal_terminal', 'start': 'card-lake-earned-life-clozer-city-heal-survey', 'frames': 13152, 'cd_timing': 'cpu', 'evidence': 'docs/pc-playthrough-segroute75.md; heal terminal and shutter by inputs on the fully earned chain; ordinary save copy, no forge.', 'press_file': 'config/pc_play_seg_earned_ch9_heal_terminal.press', 'input_sha256': '199d15f4a6eba1a48a103bfb7440c4f8797eb76d1b7966f54f91b5a80ff12af3', 'card': {'generate': True, 'at': 13150, 'files': 1, 'chain': 'copy'}, 'checks': [{'facts': {'stage': 26, 'win': 45, 'area': 0, 'x': -1578, 'y': -1, 'z': 3789, 'yaw': 1944, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 8, 'pending_chapter': 9, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag521': 1, 'flag53d': 1}, 'evidence': 'P-S75 full PC replay; saved flag 0x56 set, checksum valid; input-earned Woods ancestry.', 'pass': 13148}]}
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_earned_ch9_uptown_checks_arrival_without_overrides():
    doc, _ = rc.load()
    leg = next(e for e in doc["milestones"] if e["id"] == "seg-earned-ch9-uptown")
    assert {k: v for k, v in leg.items() if k != "_presses"} == {'id': 'seg-earned-ch9-uptown', 'milestone': 'seg_earned_ch9_uptown', 'start': 'card-earned-ch9-heal-terminal', 'frames': 13998, 'cd_timing': 'cpu', 'evidence': 'docs/pc-playthrough-segroute75.md; ordinary heal-card Continue and city walk on the fully earned chain; Uptown boss arrival, not a victory.', 'press_file': 'config/pc_play_seg_earned_ch9_uptown.press', 'input_sha256': '786b56cd9c2f1f1bcde3ea9d29a3c492ec73b8c55b27efe29c36d33f4f7f1ecc', 'checks': [{'facts': {'stage': 25, 'win': 44, 'area': 0, 'x': -3300, 'y': -1, 'z': -2460, 'yaw': 3072, 'hp': 96, 'gmode': 3, 'msg': 0, 'chapter': 9, 'pending_chapter': 9, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag521': 1, 'flag53d': 1}, 'evidence': 'P-S75 full PC replay; live selector 65 boss at HP8128; input-earned Woods ancestry.', 'pass': 13998}]}
    for check in leg["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_earned_uptown_win_and_subcity1_copy_contracts():
    doc, _ = rc.load()
    by_id = {e["id"]: e for e in doc["milestones"]}
    card = by_id['card-earned-ch9-uptown-win']
    assert {k: v for k, v in card.items() if k != "_presses"} == {'id': 'card-earned-ch9-uptown-win', 'milestone': 'card_earned_ch9_uptown_win', 'start': 'card-lake-earned-life-clozer-city-heal-survey', 'frames': 26920, 'cd_timing': 'cpu', 'evidence': 'docs/pc-playthrough-segroute77.md; full input-earned chain, no forge; live copied card after Uptown victory and scene0x42.', 'press_file': 'config/pc_play_seg_earned_ch9_uptown_win.press', 'input_sha256': '9c32bf6ca7776d0335b8f58948de48547b7568a57655f9a12526b6a8647381e6', 'card': {'generate': True, 'at': 26900, 'files': 1, 'chain': 'copy'}, 'checks': [{'facts': {'stage': 25, 'area': 3, 'x': 0, 'y': -1, 'z': 0, 'yaw': 0, 'hp': 48, 'gmode': 3, 'chapter': 9, 'pending_chapter': 9, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag521': 1, 'flag53d': 1, 'msg': 0}, 'evidence': 'P-S77 native replay; checksum-valid copied card; flag0x52 set in saved image.', 'pass': 26880}]}
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = by_id['card-earned-ch9-subcity1']
    assert {k: v for k, v in card.items() if k != "_presses"} == {'id': 'card-earned-ch9-subcity1', 'milestone': 'card_earned_ch9_subcity1', 'start': 'card-earned-ch9-uptown-win', 'frames': 13040, 'cd_timing': 'cpu', 'evidence': 'docs/pc-playthrough-segroute77.md; full input-earned chain, no forge; live copied card after sub-city1 arrival after installation.', 'press_file': 'config/pc_play_seg_earned_ch9_subcity1.press', 'input_sha256': '7caff01349f48784ba8c8a7ed082ee0a0db92dcff60ec738638edacf078f8e78', 'card': {'generate': True, 'at': 13020, 'files': 1, 'chain': 'copy'}, 'checks': [{'facts': {'stage': 29, 'area': 0, 'x': 512, 'y': -1, 'z': 8960, 'yaw': 0, 'hp': 96, 'gmode': 3, 'chapter': 9, 'pending_chapter': 9, 'zenny_raw': 85, 'buster_attack': 2, 'buster_energy': 1, 'buster_range': 2, 'buster_rapid': 0, 'part0': 10, 'part1': 11, 'part2': 0, 'flag521': 1, 'flag53d': 1}, 'evidence': 'P-S77 native replay; checksum-valid copied card; flag0x52 set in saved image.', 'pass': 13000}]}
    for check in card["checks"]:
        for key in check["facts"]:
            changed = dict(check["facts"])
            changed[key] += 1
            line = "S pass=" + str(check["pass"]) + " " + " ".join(f"{k}={v}" for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_pcplay56_machine_buster_from_earned_boat1_card_and_loaderless_forges_retired():
    # m7-pcplay56: pcplay54's recipe on the earned chain: chest 2's Blumebear Parts (0x55B), Roll's Item Development (0x4C2) and Change
    # Weapon by inputs from the last earned card with chest 2 closed (lane3's next leg sells the part), ending at the Apple Market
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    mb = by_id['card-lake-earned-machine-buster']
    assert mb['start'] == 'card-lake-earned-boat1-won-survey' and mb['cd_timing'] == 'cpu'
    assert mb['press_file'] == 'config/pc_play_seg_lake_earned_machine_buster.press'
    assert mb['card'] == dict(generate=True, at=28346, files=1, chain='copy')  # m7-pcplay70: +648 (Energy Charge)
    facts = mb['checks'][-1]['facts']
    assert (facts['stage'], facts['area'], facts['wsel'], facts['hp'], facts['zenny_raw'], facts['chapter']) == (4, 0, 2, 80, 38, 5)  # life 80 since m7-pcplay70
    assert mb['checks'][-1]['pass'] < mb['card']['at'] < mb['frames']
    # the forges no entry loaded (census rows 8 and 19)
    assert not {'seg_cardon_springs_owned_card', 'seg_cardon_springs_active_card', 'card-clozer-chained-boss-join'} & set(by_id)


def test_pcplay68_key2_and_key3_with_no_hit():
    # m7-pcplay68: the earned chain's key2 and key3 legs walk Lake area 1 live past the charging kind-61 records (livewalk's dodge
    # "rec"), then play segroute71's presses on: the same end places, key flags and money as pcplay57, at life 80 of 80, so the
    # Continue of key2-home and gate adds no life
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    for n, press, at, flags, where in (('key2', 'config/pc_play_seg_lake_earned_mb_key2.press', 11536, (1, 1, 0), (-5290, -6416)),
                                        ('key3', 'config/pc_play_seg_lake_earned_mb_key3.press', 11964, (1, 1, 1), (7344, -6392))):
        e = by_id[f'card-lake-earned-mb-{n}']
        assert e['press_file'] == press and e['card'] == dict(generate=True, at=at, files=1, chain='copy') and e['frames'] == at + 2
        f = e['checks'][-1]['facts']
        assert at - 6 <= e['checks'][-1]['pass'] < at and f['hp'] == 80 and (f['stage'], f['area'], f['x'], f['z']) == (20, 2) + where
        assert (f['flag606'], f['flag607'], f['flag608'], f['zenny_raw'], f['wsel'], f['chapter']) == flags + (28, 11, 6)

def test_pcplay57_machine_buster_branch_to_the_heal_terminal_without_the_life_gauge():
    # m7-pcplay57: from the Machine Buster card, the Junk Shop without the Life Gauge (max life 80), Roll's Change Weapon back to the
    # old special weapon at the Uptown car (wsel 11), the boat fight to the ruins, segroute71's legs (own files where max life 80 needed
    # a jump, a walk or a split), and segroute75's heal terminal: chapter 8, pending 9
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    legs = ['ruins', 'key1', 'key2', 'key2-home', 'key3', 'gate', 'boss-won', 'takeoff', 'clozer-area5', 'clozer-area9', 'clozer-key535', 'clozer-generator', 'clozer-guidance-flutter', 'clozer-active-flutter', 'clozer-key534', 'clozer-roof', 'clozer-boss', 'clozer-console-area4', 'clozer-console', 'clozer-air-first', 'clozer-air-win']
    # m7-pcplay68: key2 and key3 have their own files (area 1 walked live past the charging records, no hit); m7-pcplay67: clozer-boss
    # m7-pcplay72: clozer-area9 has its own file (a dodge and a closed-loop walk over the three 25-zenny shards, life 80)
    # m7-pcplay76: key1 has its own file (no hit, life 80, the same end place and kills)
    own = {'ruins', 'key1', 'key2', 'key3', 'boss-won', 'takeoff', 'clozer-area9', 'clozer-key535', 'clozer-boss', 'clozer-console-area4', 'clozer-console', 'clozer-active-flutter'}
    prev = 'card-lake-earned-machine-buster'
    for n in legs:
        e = by_id[f'card-lake-earned-mb-{n}']
        # m7-pcplay66: the Active Buster leg runs on from the generator's card in one press run (guidance-flutter off the chain)
        want = 'card-lake-earned-mb-clozer-generator' if n == 'clozer-active-flutter' else prev
        assert e['start'] == want and e['cd_timing'] == 'cpu' and e['card']['chain'] == 'copy'
        assert not {'chapter', 'equipment', 'set_flags', 'clear_flags', 'player_bytes'} & set(e['card'])
        if n not in own:
            lane3 = by_id[f'card-lake-earned-life-{n}-survey']
            assert (e['press_file'], e['input_sha256'], e['frames']) == (lane3['press_file'], lane3['input_sha256'], lane3['frames'])
        else:
            assert e['press_file'].startswith('config/pc_play_seg_lake_earned_') and e['press_file'] != 'config/pc_play_seg_lake_earned_machine_buster.press'
        for c in e['checks']:
            f = c['facts']
            money = 28 if legs.index(n) < legs.index('clozer-area9') else 103
            assert (f['buster_attack'], f['buster_energy'], f['buster_range'], f['part0'], f['part1'], f['zenny_raw']) == (2, 1, 2, 10, 11, money)
        prev = e['id']
    ruins = by_id['card-lake-earned-mb-ruins']
    assert ruins['press_file'] == 'config/pc_play_seg_lake_earned_mb_ruins.press'
    assert [c['facts']['wsel'] for c in ruins['checks']] == [2, 11, 11]
    end = ruins['checks'][-1]['facts']
    assert (end['stage'], end['area'], end['hp'], end['boat_hp']) == (20, 0, 80, 634)
    k1 = by_id['card-lake-earned-mb-key1']['checks'][-1]
    assert (k1['pass'], k1['facts']['x'], k1['facts']['y'], k1['facts']['z'], k1['facts']['yaw'], k1['facts']['hp']) == (12996, -5831, -769, -15627, 1084, 80)
    won = by_id['card-lake-earned-mb-boss-won']['checks'][-1]['facts']
    assert (won['stage'], won['area'], won['hp'], won['wsel']) == (20, 4, 80, 11)   # m7-segroute118: no hit, life 80
    tk = by_id['card-lake-earned-mb-takeoff']
    assert [(c['facts']['stage'], c['facts']['hp']) for c in tk['checks']] == [(20, 48), (27, 80)]   # m7-pcplay70: Data's Energy Charge
    # m7-pcplay72: area 9 at full life (pcplay57: 40), its own file; the save at 8293, the end check at 8290
    a9 = by_id['card-lake-earned-mb-clozer-area9']
    assert (a9['press_file'], a9['input_sha256'], a9['frames'], a9['card']['at']) == (
        'config/pc_play_seg_lake_earned_mb_clozer_area9.press', 'adfff6b6e1b4fd4ceec7d82dcb7ca2ffbd72478400d9f80f8a129a2f52990bc0', 8294, 8293)
    assert [c['pass'] for c in a9['checks']] == [8290]
    f9 = a9['checks'][-1]['facts']
    assert (f9['stage'], f9['area'], f9['x'], f9['y'], f9['z'], f9['yaw'], f9['hp']) == (19, 9, -4352, -1153, -672, 0, 80)
    key = by_id['card-lake-earned-mb-clozer-key535']['checks'][-1]['facts']
    assert (key['area'], key['hp'], key['flag535']) == (8, 80, 1)
    # m7-pcplay67: the boss won with no hit (own file, five dodges), the chest at the same place, life 80 (pcplay57: 0)
    boss = by_id['card-lake-earned-mb-clozer-boss']
    assert boss['press_file'] == 'config/pc_play_seg_lake_earned_mb_clozer_boss.press' and boss['card']['at'] == 11824
    bf = boss['checks'][-1]['facts']
    assert (bf['area'], bf['x'], bf['z'], bf['yaw'], bf['hp'], bf['flag53'], bf['flag536']) == (8, 3741, 758, 2968, 80, 1, 1)
    split = by_id['card-lake-earned-mb-clozer-console-area4']
    # m7-pcplay67: its own file (a side-step in area 9, then a walk), area 4 at life 80 with no hit (pcplay57's split: 337 presses, 8)
    assert split['press_file'] == 'config/pc_play_seg_lake_earned_mb_clozer_console_area4.press' and 'press_count' not in split
    assert (split['checks'][-1]['pass'], split['checks'][-1]['facts']['area'], split['checks'][-1]['facts']['hp']) == (8358, 4, 80)
    assert by_id['card-lake-earned-mb-clozer-active-flutter']['checks'][-1]['facts']['wsel'] == 8
    assert [c['facts']['hp'] for c in by_id['card-lake-earned-mb-clozer-active-flutter']['checks']] == [48, 80, 80]   # m7-pcplay66: the talk's refill
    # m7-pcplay58: card-lake-earned-mb-clozer-city-heal (life 80) is retired; the heal terminal starts from the Life Gauge leg
    assert 'card-lake-earned-mb-clozer-city-heal' not in by_id


def test_pcplay58_life_gauge_uptown_win_and_subcity1_on_the_machine_buster_branch():
    # m7-pcplay58: the Life Gauge bought by inputs at the Apple Market Junk Shop on the chapter-8 city walk (max life 96, 530z), then
    # segroute75's terminal and segroute77's Uptown win and sub-city-1 inputs unchanged (lane3's input hashes, own file names)
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    chain = [('city-gauge', 'clozer-air-first'), ('heal-terminal', 'city-gauge'),   # m7-pcplay66: city-gauge re-rooted, one run from air-first
             ('uptown-win', 'city-gauge'), ('subcity1', 'uptown-win')]
    for n, start in chain:
        e = by_id[f'card-lake-earned-mb-{n}']
        assert e['start'] == f'card-lake-earned-mb-{start}' and e['cd_timing'] == 'cpu' and e['card']['chain'] == 'copy'
        assert not {'chapter', 'equipment', 'set_flags', 'clear_flags', 'player_bytes'} & set(e['card'])
        assert e['press_file'].startswith('config/pc_play_seg_lake_earned_mb_')
        for c in e['checks']:
            f = c['facts']
            assert (f['buster_attack'], f['buster_energy'], f['buster_range'], f['part0'], f['part1'], f['wsel']) == (2, 1, 2, 10, 11, 8)
    gauge = [c['facts'] for c in by_id['card-lake-earned-mb-city-gauge']['checks']]
    assert [(f['stage'], f['area'], f['hp'], f['zenny_raw']) for f in gauge] == [
        (27, 8, 51, 103), (27, 1, 80, 103), (4, 0, 80, 103), (4, 1, 96, 53), (4, 0, 96, 53), (25, 3, 96, 53)]   # m7-pcplay66: 51 at the air base, Roll's 80
    assert (gauge[-1]['x'], gauge[-1]['z'], gauge[-1]['yaw']) == (-6144, 8192, 3072)
    heal = by_id['card-lake-earned-mb-heal-terminal']['checks'][-1]['facts']
    assert (heal['stage'], heal['chapter'], heal['pending_chapter'], heal['hp'], heal['zenny_raw']) == (26, 8, 9, 96, 53)
    lane3 = {'subcity1': '7caff01349f48784ba8c8a7ed082ee0a0db92dcff60ec738638edacf078f8e78'}
    for n, digest in lane3.items():
        assert by_id[f'card-lake-earned-mb-{n}']['input_sha256'] == digest
    # m7-uptown2: the Uptown fight won with no hit and with stage window record 59 kept (E3 retired): lane3's inputs to pass 20400,
    # then a live fight; the boss is gone at 29596; sub-city 1 replays identically from the new card
    up = by_id['card-lake-earned-mb-uptown-win']
    assert up['input_sha256'] == '81582ef6e9495954d766719dede1cc23a1073fbc1fba5b6a1bb87d9f7971fb25'
    assert (up['frames'], up['card']['at'], up['checks'][-1]['pass']) == (32012, 31992, 31972)
    win = up['checks'][-1]['facts']
    assert (win['stage'], win['area'], win['x'], win['z'], win['hp'], win['chapter']) == (25, 3, 0, 0, 96, 9)
    sub = by_id['card-lake-earned-mb-subcity1']['checks'][-1]['facts']
    assert (sub['stage'], sub['area'], sub['x'], sub['z'], sub['hp'], sub['chapter']) == (29, 0, 512, 8960, 96, 9)
    # m7-uptown2fix (uptown2 review P2): the child's start is the 96/96 card (Continue +0) and it inherits no forge
    ev = ' '.join(by_id['card-lake-earned-mb-subcity1']['evidence'].split())
    assert 'saves at 96/96' in ev and 'the Continue adds 0' in ev and 'no forge inherited' in ev and 'inherited Woods' not in ev
    head = [l for l in (rc.ROOT / 'config/pc_play_seg_lake_earned_mb_subcity1.press').read_text().splitlines() if l.startswith('#')]
    prose = ' '.join(l.lstrip('# ') for l in head)
    assert '96/96' in prose and 'the Continue adds 0' in prose and '48/96' not in prose
    assert any(l.startswith('# No forge inherited') for l in head) and '# Inherited forges: none' in head
    # m7-pcplay59 (pcplay58 review): the purchase and every handoff after it assert max life 96 and the Life Gauge flag 0x523
    assert [(f['hp_max'], f['flag523']) for f in gauge] == [(80, 0), (80, 0), (80, 0), (96, 1), (96, 1), (96, 1)]
    for n in ('heal-terminal', 'uptown-win', 'subcity1'):
        assert all((c['facts']['hp_max'], c['facts']['flag523']) == (96, 1) for c in by_id[f'card-lake-earned-mb-{n}']['checks'])


def test_pcplay60_buster_only_street_roof_c_by_the_active_buster_and_key_room_1():
    # m7-pcplay60: the buster-only street keeps the Active Buster's 32 energy; roofs A and B by the buster; roof C knocked off its
    # slab by the Active Buster; the door to key room 1 opens; its chest (0x537), then decomp's walk out to street 2 (card)
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    st, ab, c, s2 = (by_id[f'card-lake-earned-mb-{n}'] for n in ('street1-buster', 'street1-buster-roofs-ab', 'street1-roofc', 'street2'))
    f = 'config/pc_play_seg_lake_earned_mb_'
    assert st['press_file'] == f + 'street1_buster.press' and len(st['_presses']) == 1333
    assert ab['press_files'] == [st['press_file'], f + 'street1_buster_roofs_ab.press'] and len(ab['_presses']) == 2459
    assert c['press_files'] == ab['press_files'] + [f + 'street1_roofc.press'] and len(c['_presses']) == 2891
    assert s2['press_files'] == c['press_files'] + [f + 'key1room.press', 'config/pc_play_seg_heal_key1room_out.press']
    assert s2['_presses'][:2891] == c['_presses'] and s2['card'] == {'generate': True, 'at': 27690, 'files': 1, 'chain': 'copy'}
    for e in (st, ab, c, s2):
        assert e['start'] == 'card-lake-earned-mb-subcity1' and e['cd_timing'] == 'cpu'
        assert all((k['facts']['hp'], k['facts']['hp_max'], k['facts']['wsel']) == (96, 96, 8) for k in e['checks'])
    for e in (st, ab, c):
        assert 'card' not in e
    assert [(k['pass'], k['facts']['sp_energy']) for k in st['checks'] + ab['checks']] == [
        (7080, 32), (10730, 32), (11710, 32), (13394, 32), (13700, 32), (15560, 32), (18214, 32), (18676, 32)]
    assert [(k['pass'], k['facts']['sp_energy'], k['facts']['area']) for k in c['checks']] == [(19500, 21, 0), (19670, 0, 0), (20840, 0, 3)]
    assert [(k['facts']['stage'], k['facts']['area'], k['facts']['flag537']) for k in s2['checks']] == [
        (29, 3, 1), (29, 0, 1), (25, 3, 1), (26, 0, 1), (18, 0, 1), (5, 0, 1), (29, 1, 1), (29, 1, 1)]
    # street 2 by the buster only (the card's Continue refills the Active Buster; never fired), key room 2, decomp's walk to street 3
    s3 = by_id['card-lake-earned-mb-street3']
    assert s3['start'] == s2['id'] and s3['card'] == {'generate': True, 'at': 19210, 'files': 1, 'chain': 'copy'}
    assert s3['press_files'] == [f + 'street2.press', f + 'key2room.press', 'config/pc_play_seg_heal_key2room_out.press']
    assert all((k['facts']['hp'], k['facts']['flag537']) == (96, 1) for k in s3['checks'])
    assert [k['facts']['sp_energy'] for k in s3['checks']] == [32] * 9 + [0, 0, 32]   # 0 while the stage loads (18660, 18960)
    assert [k['facts']['flag538'] for k in s3['checks']] == [0] * 6 + [1] * 6
    assert (s3['checks'][-1]['facts']['stage'], s3['checks'][-1]['facts']['area']) == (29, 2)


def test_pcplay59_subcity1_street_foes_and_roofs_a_b_by_inputs_on_the_machine_buster_branch():
    # m7-pcplay59: sub-city 1's street on the Machine Buster branch without the Shining Laser: the four 0x57 records (Active Buster,
    # then the buster), then roofs A and B and their parts under R2's lock-on; no card (a card saved mid-street reloads emptied)
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    foes, roofa, roofb = (by_id[f'card-lake-earned-mb-street1-{n}'] for n in ('foes', 'roofa', 'roofb'))
    for e in (foes, roofa, roofb):
        assert e['start'] == 'card-lake-earned-mb-subcity1' and e['cd_timing'] == 'cpu' and 'card' not in e
        for c in e['checks']:
            f = c['facts']
            assert (f['stage'], f['area'], f['chapter'], f['wsel'], f['hp_max'], f['flag523'], f['buster_attack']) == (29, 0, 9, 8, 96, 1, 2)
    assert foes['press_file'] == 'config/pc_play_seg_lake_earned_mb_street1_foes.press' and len(foes['_presses']) == 1285
    assert roofa['press_files'] == [foes['press_file'], 'config/pc_play_seg_lake_earned_mb_street1_roofa.press']
    assert len(roofa['_presses']) == 1777 and roofa['_presses'][:1285] == foes['_presses']
    assert [(c['pass'], c['facts']['hp'], c['facts']['zenny_raw']) for c in foes['checks']] == [
        (6410, 96, 53), (9602, 64, 53), (11570, 64, 78), (13106, 64, 78)]
    assert [(c['pass'], c['facts']['x'], c['facts']['z'], c['facts']['hp']) for c in roofa['checks']] == [
        (13622, -310, 2547, 48), (14822, -310, 2547, 48), (15344, 1719, 1923, 48)]
    assert roofb['press_files'] == roofa['press_files'] + ['config/pc_play_seg_lake_earned_mb_street1_roofb.press']
    assert len(roofb['_presses']) == 2015 and roofb['_presses'][:1777] == roofa['_presses']
    assert [(c['pass'], c['facts']['x'], c['facts']['y'], c['facts']['z']) for c in roofb['checks']] == [
        (15990, 4657, -1, -2253), (16338, 2948, -395, -796), (16520, 2948, -395, -796)]


def test_pcplay58_machine_buster_selected_at_the_support_car_by_inputs():
    # m7-pcplay58: the city-gauge leg with Change Weapon at the support car (the cat moved by shots, Talk to Roll), the Machine
    # Buster selected (wsel 2) from the car on; the heal-terminal inputs replay unchanged from that card
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    g = by_id['card-lake-earned-mb-city-gauge-machine']
    t = by_id['card-lake-earned-mb-heal-terminal-machine']
    assert g['start'] == 'card-lake-earned-mb-clozer-air-win' and t['start'] == g['id']
    assert t['press_file'] == by_id['card-lake-earned-mb-heal-terminal']['press_file']
    assert t['input_sha256'] == by_id['card-lake-earned-mb-heal-terminal']['input_sha256']
    for e in (g, t):
        assert e['cd_timing'] == 'cpu' and e['card']['chain'] == 'copy'
        assert not {'chapter', 'equipment', 'set_flags', 'clear_flags', 'player_bytes'} & set(e['card'])
        assert all(c['facts']['wsel'] == 2 for c in e['checks'])
    gf = [c['facts'] for c in g['checks']]
    assert [(f['stage'], f['area'], f['hp'], f['zenny_raw']) for f in gf] == [
        (27, 1, 80, 103), (4, 0, 80, 103), (4, 1, 96, 53), (4, 0, 96, 53), (25, 3, 96, 53)]
    assert (gf[-1]['x'], gf[-1]['z']) == (-6144, 8192)
    assert [(f['hp_max'], f['flag523']) for f in gf] == [(80, 0), (80, 0), (96, 1), (96, 1), (96, 1)]
    assert all((c['facts']['hp_max'], c['facts']['flag523']) == (96, 1) for c in t['checks'])
    h = t['checks'][-1]['facts']
    assert (h['stage'], h['chapter'], h['pending_chapter'], h['hp']) == (26, 8, 9, 96)


def test_pcplay63_street3_cleared_by_inputs():
    # m7-pcplay63: pcplay62's engine0 line to 24800, a one-press dodge of its 24918 hit (life kept at 36), the engine destroyed and the
    # last eight small records killed by inputs: flags 0x68 / 0x618 at 28820, life 36; the card saved live at 29000
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['card-lake-earned-mb-street3-clear']
    assert e['start'] == 'card-lake-earned-mb-street3' and e['cd_timing'] == 'cpu' and e['frames'] == 29020
    assert e['card'] == {'generate': True, 'at': 29000, 'files': 1, 'chain': 'copy'} and all(k['pass'] < 29000 for k in e['checks'])
    assert e['press_file'] == 'config/pc_play_seg_lake_earned_mb_street3_clear.press' and len(e['_presses']) == 3920
    assert all((k['facts']['stage'], k['facts']['area'], k['facts']['wsel']) == (29, 2, 8) for k in e['checks'])
    assert [(k['pass'], k['facts']['flag68'], k['facts']['flag618']) for k in e['checks']][-3:] == [(28800, 0, 0), (28820, 1, 1), (28990, 1, 1)]
    assert [(k['pass'], k['facts']['hp']) for k in e['checks']][-6:] == [(24900, 36), (26000, 36), (27000, 36), (28800, 36), (28820, 36), (28990, 36)]
    assert e['checks'][-1]['facts']['zenny_raw'] == 318 and 'Woods 0x604' in e['evidence'] and 'no new forge' in e['evidence']
    for key in ('flag68', 'flag618'):
        line = 'S pass=28820 ' + ' '.join(f'{k}={v + (k == key)}' for k, v in e['checks'][-2]['facts'].items())
        assert key in rc.wrong_fact([e['checks'][-2]], line)


def test_pcplay64_junk_shop_by_inputs():
    # m7-pcplay64: from the stage-8 card (Continue: life 36 -> 96) to the Junk Shop: a Life Gauge (max 112, refilled) and the canteen
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['card-lake-earned-mb-junkshop']
    assert e['start'] == 'card-lake-earned-mb-street3-out' and e['frames'] == 10780 and e['card']['at'] == 10750 and len(e['_presses']) == 584
    assert [(k['pass'], k['facts']['stage'], k['facts']['hp'], k['facts']['hp_max'], k['facts']['zenny_raw'], k['facts']['canteen']) for k in e['checks']] == [
        (5050, 8, 96, 96, 318, 0), (9300, 4, 112, 112, 218, 0), (9450, 4, 112, 112, 153, 3), (10740, 4, 112, 112, 153, 3)]
    assert e['checks'][-1]['pass'] < e['card']['at'] and 'Woods 0x604' in e['evidence'] and 'no new forge' in e['evidence']
    line = 'S pass=9450 ' + ' '.join(f'{k}={v - (k == "canteen")}' for k, v in e['checks'][2]['facts'].items())
    assert 'canteen' in rc.wrong_fact([e['checks'][2]], line)


def test_pcplay64_main_gate_entry_by_inputs():
    # m7-pcplay64: the Junk Shop run goes on: the Market's door 1, Downtown, stages 25 and 18, the Main Gate's entry (stage 26 area 9).
    # m7-pcplay66: one run from card-lake-earned-mb-street3 (street3-out's presses, then these moved by routesearch splice), no save
    # at stage 8: life 36 there, 112 from the gauge buy
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['card-lake-earned-mb-maingate-entry']
    assert e['start'] == 'card-lake-earned-mb-street3' and e['frames'] == 39622 and e['card']['at'] == 39592 and len(e['_presses']) == 5250
    assert [(k['pass'], k['facts']['stage'], k['facts']['area'], k['facts']['hp']) for k in e['checks']] == [
        (30500, 8, 0, 36), (35140, 4, 1, 112), (36740, 5, 0, 112), (37690, 25, 3, 112), (38690, 18, 0, 112), (39272, 26, 9, 112),
        (39582, 26, 9, 112)]
    assert [(k['facts']['x'], k['facts']['z']) for k in e['checks'][-2:]] == [(-768, 20992), (-768, 20960)]
    assert e['checks'][-1]['facts']['canteen'] == 3 and e['checks'][-1]['facts']['zenny_raw'] == 153 and e['checks'][-1]['pass'] < e['card']['at']


def test_pcplay65_main_gate_to_the_door_by_inputs():
    # m7-pcplay65: from the Main Gate's entry card, one run: area 1 (7206), area 2, the boss door; three cards. m7-pcplay66: the guard
    # and area 2 searched again with no hit: area 2 at 21174 and the door (479, -817) at 26352, both at life 112 of 112
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}
    legs = [e['card-lake-earned-mb-maingate-area1'], e['card-lake-earned-mb-maingate-area2'], e['card-lake-earned-mb-maingate-door']]
    assert [(x['start'], x['frames'], x['card']['at'], len(x['_presses'])) for x in legs] == [
        ('card-lake-earned-mb-maingate-entry', 7330, 7300, 537), ('card-lake-earned-mb-maingate-entry', 21376, 21346, 3210),
        ('card-lake-earned-mb-maingate-entry', 26386, 26356, 5535)]
    assert [[(k['pass'], k['facts']['area'], k['facts']['hp']) for k in x['checks']] for x in legs] == [
        [(5200, 9, 112), (6650, 4, 112), (6900, 3, 112), (7250, 1, 112)],
        [(7250, 1, 112), (19300, 1, 112), (20150, 1, 112), (21296, 2, 112)],
        [(21296, 2, 112), (24000, 2, 112), (26330, 2, 112)]]
    for x in legs:   # each later leg repeats the earlier one's presses
        assert x['checks'][-1]['pass'] < x['card']['at'] and 'Woods 0x604' in x['evidence'] and 'no new forge' in x['evidence']
    assert legs[1]['_presses'][:537] == legs[0]['_presses'] and legs[2]['_presses'][:3210] == legs[1]['_presses']
    last = legs[2]['checks'][-1]['facts']
    assert (last['canteen'], last['zenny_raw'], last['wsel'], last['hp_max'], last['hp']) == (3, 298, 8, 112, 112)


def test_pcplay65_door_card_to_the_arena():
    # m7-pcplay65: the door card's Continue refills life to 112; turn, CIRCLE at the intro object, areas 14, 10, 13, the arena (15)
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['seg_lake_earned_mb_maingate_arena']
    assert e['start'] == 'card-lake-earned-mb-maingate-door' and e['frames'] == 8350 and 'card' not in e and len(e['_presses']) == 1521
    assert [(k['pass'], k['facts']['area'], k['facts']['x'], k['facts']['z'], k['facts']['hp']) for k in e['checks']] == [
        (5200, 2, 479, -817, 112), (6250, 14, 0, 0, 112), (8300, 15, 0, 2200, 112)]


def test_segroute98_phase1_won_from_the_door_card():
    # m7-segroute98: from the earned door card, the menu re-equip (attack 3), the arena and phase 1 (kind 19) won at life 16
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['seg_lake_earned_mb_maingate_phase1']
    assert e['start'] == 'card-lake-earned-mb-maingate-door' and e['frames'] == 18800 and 'card' not in e and len(e['_presses']) == 4399
    assert [(k['pass'], k['facts']['area'], k['facts']['hp'], k['facts']['buster_attack'], k['facts']['canteen']) for k in e['checks']] == [
        (9666, 15, 112, 3, 3), (14182, 15, 64, 3, 0), (18762, 15, 16, 3, 0)]
    assert 'no new forge' in e['evidence']


def test_segroute101_phase1_won_at_life_64():
    # m7-segroute101: segroute98's phase 1 with one hit fewer: the boss (kind 19) at 0 at 17980, life 64, so phase 2 starts at 64
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['seg_lake_earned_mb_maingate_phase1_life64']
    assert e['start'] == 'card-lake-earned-mb-maingate-door' and e['frames'] == 18020 and 'card' not in e and len(e['_presses']) == 4006
    assert [(k['pass'], k['facts']['area'], k['facts']['hp'], k['facts']['buster_attack'], k['facts']['canteen']) for k in e['checks']] == [
        (9666, 15, 112, 3, 3), (14182, 15, 64, 3, 0), (17982, 15, 64, 3, 0)]
    assert 'no new forge' in e['evidence']

def test_segroute103_phase2_won_at_life_56():
    # m7-segroute103: the life-64 phase-1 presses, then phase 2 won at attack 3 (kind 22 at 0 at 45486, life 56), on to stage 27, chapter 11
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['seg_lake_earned_mb_maingate_mb_won']
    p1 = {x['id']: x for x in doc['milestones']}['seg_lake_earned_mb_maingate_phase1_life64']
    assert e['start'] == 'card-lake-earned-mb-maingate-door' and e['frames'] == 54600 and len(e['_presses']) == 16759
    # m7-segroute108 gave the leg a card at 54590; m7-segroute110 retired it (the through leg plays on with no card)
    assert 'card' not in e
    assert e['_presses'][:len(p1['_presses']) - 1] == p1['_presses'][:-1]
    assert [(k['pass'], k['facts']['stage'], k['facts']['area'], k['facts']['hp'], k['facts']['chapter'], k['facts']['buster_attack']) for k in e['checks']] == [
        (20160, 26, 15, 64, 10, 3), (45490, 26, 15, 56, 10, 3), (54580, 27, 1, 56, 11, 3)]
    assert 'no new forge' in e['evidence']


def test_pcplay63_out_of_sub_city_1_by_inputs():
    # m7-pcplay63: the key-room-3 run walks on, north along x ~450 to street 3's north door and out to stage 8 area 0
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['card-lake-earned-mb-street3-out']
    assert e['start'] == 'card-lake-earned-mb-street3' and e['frames'] == 30820 and e['card']['at'] == 30790 and len(e['_presses']) == 4099
    assert [(k['pass'], k['facts']['stage'], k['facts']['area'], k['facts']['flag539'], k['facts']['chapter'], k['facts']['hp']) for k in e['checks']] == [
        (30090, 29, 2, 1, 10, 36), (30300, 29, 2, 1, 10, 36), (30500, 8, 0, 1, 10, 36)]
    assert 'Woods 0x604' in e['evidence'] and 'no new forge' in e['evidence']


def test_pcplay63_key_room_3_by_inputs():
    # m7-pcplay63: the street-clear run walks on: key room 3's chest (the third key, flag 0x539, pending chapter 10) and back to street 3
    doc, _ = rc.load()
    e = {x['id']: x for x in doc['milestones']}['card-lake-earned-mb-key3room']
    assert e['start'] == 'card-lake-earned-mb-street3' and e['frames'] == 30160 and e['card']['at'] == 30150 and len(e['_presses']) == 4034
    assert [(k['pass'], k['facts']['area'], k['facts']['flag539'], k['facts']['pending_chapter'], k['facts']['hp']) for k in e['checks']] == [
        (28990, 2, 0, 9, 36), (29400, 2, 0, 9, 36), (29600, 5, 0, 9, 36), (29700, 5, 1, 9, 36), (29900, 5, 1, 10, 36), (30100, 2, 1, 10, 36), (30140, 2, 1, 10, 36)]
    assert e['checks'][0]['facts']['flag68'] == 1 and 'Woods 0x604' in e['evidence'] and 'no new forge' in e['evidence']
    assert [(k['facts']['x'], k['facts']['z']) for k in e['checks'][-2:]] == [(4895, -512), (3615, -512)] and e['checks'][-1]['pass'] < e['card']['at']


def test_pcplay62_street3_engine_by_inputs():
    # m7-pcplay62: pcplay61's line to 21000, then the engine alone: 640 -> 160 at life 36 (engine), and a branch from 24600 that takes
    # the engine to 0 at life 4 (engine0, not destroyed); the street is not cleared, so no card
    doc, _ = rc.load()
    ms = {e['id']: e for e in doc['milestones']}
    en, e0 = ms['card-lake-earned-mb-street3-engine'], ms['card-lake-earned-mb-street3-engine0']
    for e, f, n, fr in ((en, 'engine', 3471, 27000), (e0, 'engine0', 3211, 25500)):
        assert e['start'] == 'card-lake-earned-mb-street3' and e['cd_timing'] == 'cpu' and 'card' not in e and e['frames'] == fr
        assert e['press_file'] == f'config/pc_play_seg_lake_earned_mb_street3_{f}.press' and len(e['_presses']) == n
        assert all((k['facts']['stage'], k['facts']['area'], k['facts']['wsel'], k['facts']['zenny_raw']) == (29, 2, 8, 303) for k in e['checks'])
        assert 'Woods 0x604' in e['evidence'] and 'no new forge' in e['evidence']
    assert [(k['pass'], k['facts']['hp']) for k in en['checks']][-6:] == [(21000, 36), (22800, 36), (24000, 36), (25200, 36), (26400, 36), (26990, 36)]
    assert [(k['pass'], k['facts']['hp']) for k in e0['checks']][-2:] == [(25200, 4), (25490, 4)]


def test_pcplay61_street3_train_by_inputs_both_cars_destroyed():
    # m7-pcplay61: street 3's train from the street-3 card's Continue (buster, the Active Buster's one load, no damage cut):
    # both cars destroyed, the engine left at 440; the street is not cleared, so no card
    doc, _ = rc.load()
    tr = {e['id']: e for e in doc['milestones']}['card-lake-earned-mb-street3-train']
    assert tr['start'] == 'card-lake-earned-mb-street3' and tr['cd_timing'] == 'cpu' and 'card' not in tr
    assert tr['press_file'] == 'config/pc_play_seg_lake_earned_mb_street3_train.press' and len(tr['_presses']) == 2588
    assert all((k['facts']['stage'], k['facts']['area'], k['facts']['wsel'], k['facts']['zenny_raw']) == (29, 2, 8, 303) for k in tr['checks'])
    assert [(k['pass'], k['facts']['hp'], k['facts']['sp_energy']) for k in tr['checks']] == [
        (6000, 96, 32), (9000, 96, 16), (12000, 48, 2), (14400, 56, 0), (17400, 36, 0), (19200, 36, 0), (21590, 36, 0)]


def test_segroute99_power_raiser_omega_legs_to_the_machine_buster_door():
    # m7-segroute99: Sniper Unit and Turbo Charger sold, Power Raiser Ω (0x505) bought and equipped (attack 5), the Main Gate to the
    # Machine Buster's door by inputs; life 96 of 96, no canteen (no Life Gauge, no Energy Canteen); no new forge
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    card = by_id['card-lake-earned-mb-maingate-entry-blaster']
    assert {k: v for k, v in card.items() if k != '_presses'} == {'id': 'card-lake-earned-mb-maingate-entry-blaster', 'milestone': 'seg_lake_earned_mb_maingate_entry_blaster', 'start': 'card-lake-earned-mb-street3-out', 'cd_timing': 'cpu', 'frames': 14180, 'evidence': 'docs/pc-playthrough-segroute99.md (m7-segroute99): m7-pcplay64 maingate-entry presses with the Junk Shop menu replaced: Sniper Unit and Turbo Charger sold (240z), Power Raiser Ω 0x505 bought (3,400z; 20z left), no Life Gauge or Energy Canteen; Ω equipped in the START menu at the entry (attack 5); no new forge', 'press_file': 'config/pc_play_seg_lake_earned_mb_maingate_entry_blaster.press', 'input_sha256': '763a7c6032893be6942c9a1dace96a20c49b2f630914048fc07696b7b1f81984', 'card': {'generate': True, 'at': 14150, 'files': 1, 'chain': 'copy'}, 'checks': [{'pass': 10740, 'facts': {'stage': 4, 'win': 23, 'area': 0, 'x': -3586, 'y': -1, 'z': 2977, 'yaw': 3072, 'hp': 96, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 2, 'buster_attack': 2, 'buster_energy': 0, 'buster_range': 0, 'part0': 0, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 0, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute99 PC replay: out of the Junk Shop to the Market, 20z, life 96 of 96, no canteen, slot 0 empty after the sale'}, {'pass': 13530, 'facts': {'stage': 26, 'win': 45, 'area': 9, 'x': -768, 'y': -1345, 'z': 20992, 'yaw': 0, 'hp': 96, 'gmode': 1, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 2, 'buster_attack': 2, 'buster_energy': 0, 'buster_range': 0, 'part0': 0, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 0, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute99 PC replay: the Main Gate entry (area 9), as lane6s maingate-entry'}, {'pass': 14140, 'facts': {'stage': 26, 'win': 45, 'area': 9, 'x': -768, 'y': -1345, 'z': 20960, 'yaw': 0, 'hp': 96, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 2, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute99 PC replay: Power Raiser Ω equipped in slot 0 beside Power Raiser α: attack 5'}]}
    for check in card['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = by_id['card-lake-earned-mb-maingate-door-blaster']
    assert {k: v for k, v in card.items() if k != '_presses'} == {'id': 'card-lake-earned-mb-maingate-door-blaster', 'milestone': 'seg_lake_earned_mb_maingate_door_blaster', 'start': 'card-lake-earned-mb-maingate-entry-blaster', 'cd_timing': 'cpu', 'frames': 29896, 'evidence': 'docs/pc-playthrough-segroute99.md (m7-segroute99): pcplay65 Main Gate presses to area 1, its guard HUNT and the segroute84 a2p6 area-2 route re-searched live for the Power Raiser Ω buster; the Machine Buster door at 29861, life 96 of 96, 320z, attack 5, no canteen; no new forge', 'press_file': 'config/pc_play_seg_lake_earned_mb_maingate_door_blaster.press', 'input_sha256': '5d1267b2e04e5b875eb071849ab0e2084a17ab0337100708e1a1f3880ba046c7', 'card': {'generate': True, 'at': 29866, 'files': 1, 'chain': 'copy'}, 'checks': [{'pass': 19300, 'facts': {'stage': 26, 'win': 45, 'area': 1, 'x': 0, 'y': -1, 'z': 2048, 'yaw': 2048, 'hp': 96, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 2, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute99 PC replay: area 1 after the key shutters, life 96'}, {'pass': 23110, 'facts': {'stage': 26, 'win': 45, 'area': 2, 'x': 5888, 'y': -1, 'z': -4480, 'yaw': 2048, 'hp': 72, 'gmode': 2, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 27, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute99 PC replay: area 2 after the guard (gone at 21042), life 72, 270z'}, {'pass': 29864, 'facts': {'stage': 26, 'win': 45, 'area': 2, 'x': 477, 'y': -193, 'z': -817, 'yaw': 3052, 'hp': 96, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 32, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute99 PC replay: the Machine Buster door intro object, life 96 of 96, 320z, attack 5'}]}
    for check in card['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_segroute100_zenny_life_gauge_canteen_legs_to_the_machine_buster_door():
    # m7-segroute100: the Main Gate's area-9 and area-8 foes for 2,250z, back to the Junk Shop for the Life Gauge and an Energy
    # Canteen, back to the Main Gate and segroute99's door presses unchanged: life 112 of 112, canteen 3 of 3, attack 5; no new forge
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    card = by_id['card-lake-earned-mb-maingate-omega-gauge']
    assert {k: v for k, v in card.items() if k != '_presses'} == {'id': 'card-lake-earned-mb-maingate-omega-gauge', 'milestone': 'seg_lake_earned_mb_maingate_omega_gauge', 'start': 'card-lake-earned-mb-maingate-entry-blaster', 'cd_timing': 'cpu', 'frames': 18980, 'evidence': 'docs/pc-playthrough-segroute100.md (m7-segroute100): the Main Gate area-9 and area-8 foes HUNTed live for their Zenny (2,270z), back to the Junk Shop for the Life Gauge (1,000z) and an Energy Canteen (650z), and back to the Main Gate entry: life 112 of 112, canteen 3 of 3, 620z, attack 5', 'press_file': 'config/pc_play_seg_lake_earned_mb_maingate_omega_gauge.press', 'input_sha256': '0787680d1e58c4152acefb7904216d7ea6420a7596018634374950bf4a5302f3', 'card': {'generate': True, 'at': 18950, 'files': 1, 'chain': 'copy'}, 'checks': [{'pass': 7900, 'facts': {'stage': 26, 'win': 45, 'area': 8, 'x': 244, 'y': -1253, 'z': 12321, 'yaw': 1461, 'hp': 56, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 227, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute100 PC replay: area 8 after its foe, 2,270z, life 56 of 96'}, {'pass': 15900, 'facts': {'stage': 4, 'win': 23, 'area': 1, 'x': -64, 'y': -1, 'z': 416, 'yaw': 0, 'hp': 56, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 227, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 96, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 0, 'canteen': 0, 'canteen_max': 0}, 'evidence': 'm7-segroute100 PC replay: the Junk Shop, 2,270z, no canteen'}, {'pass': 16740, 'facts': {'stage': 4, 'win': 23, 'area': 0, 'x': -3657, 'y': -1, 'z': 4044, 'yaw': 3072, 'hp': 112, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 62, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 112, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 0, 'canteen': 3, 'canteen_max': 3}, 'evidence': 'm7-segroute100 PC replay: out of the Junk Shop to the Market after the Life Gauge and the Energy Canteen: life 112 of 112, canteen 3 of 3, 620z'}, {'pass': 18940, 'facts': {'stage': 26, 'win': 45, 'area': 9, 'x': -768, 'y': -1345, 'z': 20992, 'yaw': 0, 'hp': 112, 'gmode': 1, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 62, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 112, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 0, 'canteen': 3, 'canteen_max': 3}, 'evidence': 'm7-segroute100 PC replay: the Main Gate entry (area 9), life 112 of 112, canteen 3 of 3'}]}
    assert len(card['_presses']) == 11053
    for check in card['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)
    card = by_id['card-lake-earned-mb-maingate-door-omega']
    assert {k: v for k, v in card.items() if k != '_presses'} == {'id': 'card-lake-earned-mb-maingate-door-omega', 'milestone': 'seg_lake_earned_mb_maingate_door_omega', 'start': 'card-lake-earned-mb-maingate-omega-gauge', 'cd_timing': 'cpu', 'frames': 29896, 'evidence': 'docs/pc-playthrough-segroute100.md (m7-segroute100): segroute99s door presses unchanged from the omega-gauge card (its Continue loads the same entry): the Machine Buster door with life 112 of 112, canteen 3 of 3, 920z, attack 5', 'press_file': 'config/pc_play_seg_lake_earned_mb_maingate_door_omega.press', 'input_sha256': '5d1267b2e04e5b875eb071849ab0e2084a17ab0337100708e1a1f3880ba046c7', 'card': {'generate': True, 'at': 29866, 'files': 1, 'chain': 'copy'}, 'checks': [{'pass': 19300, 'facts': {'stage': 26, 'win': 45, 'area': 1, 'x': 0, 'y': -1, 'z': 2048, 'yaw': 2048, 'hp': 112, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 62, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 112, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 3, 'canteen_max': 3}, 'evidence': 'm7-segroute100 PC replay: area 1 after the key shutters, life 112 of 112'}, {'pass': 23110, 'facts': {'stage': 26, 'win': 45, 'area': 2, 'x': 5888, 'y': -1, 'z': -4480, 'yaw': 2048, 'hp': 88, 'gmode': 2, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 87, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 112, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 3, 'canteen_max': 3}, 'evidence': 'm7-segroute100 PC replay: area 2 after the guard, life 88, 870z'}, {'pass': 29864, 'facts': {'stage': 26, 'win': 45, 'area': 2, 'x': 477, 'y': -193, 'z': -817, 'yaw': 3052, 'hp': 112, 'gmode': 3, 'chapter': 10, 'pending_chapter': 10, 'zenny_raw': 92, 'buster_attack': 5, 'buster_energy': 0, 'buster_range': 0, 'part0': 6, 'part1': 11, 'part2': 0, 'wsel': 8, 'hp_max': 112, 'flag523': 1, 'flag537': 1, 'flag538': 1, 'flag539': 1, 'sp_energy': 32, 'canteen': 3, 'canteen_max': 3}, 'evidence': 'm7-segroute100 PC replay: the Machine Buster door intro object, life 112 of 112, canteen 3 of 3, 920z, attack 5'}]}
    assert len(card['_presses']) == 9099
    for check in card['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_segroute110_machine_buster_to_the_title_in_one_run():
    # m7-segroute110: from the door card, decomp's Machine Buster win and chapter 11 to the title in one run, with no card between
    # (retires m7-segroute108's win card, saved at 54590 at life 56 of 112, and its ending leg): the game loads stage 27 again at 56490
    # and sets life 56 -> 112 with no input; m7-segroute108's stage-27 presses moved by +51550; no card, no forge
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    assert 'seg_lake_earned_mb_maingate_ending' not in by_id
    assert not (rc.ROOT / 'config/pc_play_seg_lake_earned_mb_maingate_ending.press').exists()
    e = by_id['seg_lake_earned_mb_maingate_through']
    assert (e['start'], e['cd_timing'], e['frames'], e['press_file'], 'card' in e) == (
        'card-lake-earned-mb-maingate-door', 'cpu', 77400, 'config/pc_play_seg_lake_earned_mb_maingate_through.press', False)
    assert e['input_sha256'] == 'eb2893d51861e70f49fe136b988b012d29b4714855565942e9486a29e0fba3ac'
    assert len(e['_presses']) == 16777
    won = by_id['seg_lake_earned_mb_maingate_mb_won']
    assert e['_presses'][:16759] == won['_presses']
    assert e['checks'][:3] == won['checks']
    assert [(c['pass'], c['facts']['stage'], c['facts']['area'], c['facts']['hp'], c['facts']['chapter'], c['facts']['zenny_raw'],
             c['facts']['buster_attack']) for c in e['checks'][3:]] == [
        (56480, 27, 1, 56, 11, 298, 3), (56500, 27, 1, 112, 11, 298, 3), (56970, 27, 1, 112, 11, 298, 3), (58190, 30, 3, 112, 11, 298, 3),
        (72230, 21, 1, 112, 11, 298, 3), (77300, 1, 0, 80, 0, 0, 0)]
    ids = [m['id'] for m in doc['milestones']]
    assert ids.index('card-lake-earned-mb-maingate-door') < ids.index('seg_lake_earned_mb_maingate_through')
    for check in e['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)



def test_segroute105_machine_buster_to_the_title_in_one_run():
    # m7-segroute105: from the door-omega card, the Machine Buster win and chapter 11 to the title in one run, with no card between
    # (retires m7-segroute104's win card, saved at life 56 of 112, and its ending leg): the game loads stage 27 again at 51330 and sets
    # life 56 -> 112 with no input; m7-segroute104's stage-27 presses moved by +46390; no card, no forge
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    assert 'seg_lake_earned_mb_maingate_omega_ending' not in by_id
    e = by_id['seg_lake_earned_mb_maingate_omega_through']
    assert (e['start'], e['cd_timing'], e['frames'], e['press_file'], 'card' in e) == (
        'card-lake-earned-mb-maingate-door-omega', 'cpu', 72200, 'config/pc_play_seg_lake_earned_mb_maingate_omega_through.press', False)
    assert e['input_sha256'] == '9e9b346307bc081120264f6a4ec9a6cae2864fdb387aa3c1e6a9ea15f9d1b560'
    assert len(e['_presses']) == 14168
    won = by_id['seg_lake_earned_mb_maingate_omega_mb_won']
    assert e['_presses'][:14150] == won['_presses']
    assert e['checks'][:5] == won['checks']
    assert [(c['pass'], c['facts']['stage'], c['facts']['area'], c['facts']['hp'], c['facts']['chapter']) for c in e['checks'][5:]] == [
        (51320, 27, 1, 56, 11), (51340, 27, 1, 112, 11), (51810, 27, 1, 112, 11), (53030, 30, 3, 112, 11), (67070, 21, 1, 112, 11),
        (72140, 1, 0, 80, 0)]
    ids = [m['id'] for m in doc['milestones']]
    assert ids.index('card-lake-earned-mb-maingate-door-omega') < ids.index('seg_lake_earned_mb_maingate_omega_through')
    for check in e['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_segroute102_machine_buster_won_at_attack_5():
    # m7-segroute102: from the door-omega card, both Machine Buster phases won with Power Raiser Omega kept (attack 5), then the
    # scenes to stage 27 area 1 and chapter 11; life 64 after phase 1 (the canteen used), 56 after phase 2; no card, no forge
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    e = by_id['seg_lake_earned_mb_maingate_omega_mb_won']
    assert (e['start'], e['cd_timing'], e['frames'], e['press_file']) == (
        'card-lake-earned-mb-maingate-door-omega', 'cpu', 49400, 'config/pc_play_seg_lake_earned_mb_maingate_omega_mb_won.press')
    # m7-segroute104 gave the leg a card at 49390; m7-segroute105 retired it (the through leg plays on with no card)
    assert 'card' not in e
    assert e['input_sha256'] == '330e44d166bb227e27bfdd94d4466b17346b024aa71522264b4349aac7b63556'
    assert len(e['_presses']) == 14150
    assert [(c['pass'], c['facts']['stage'], c['facts']['area'], c['facts']['hp'], c['facts']['canteen'], c['facts']['buster_attack'],
             c['facts']['part0'], c['facts']['chapter']) for c in e['checks']] == [
        (9666, 26, 15, 112, 3, 5, 6, 10), (20192, 26, 15, 64, 0, 5, 6, 10), (22360, 26, 15, 64, 0, 5, 6, 10),
        (40440, 26, 15, 56, 0, 5, 6, 10), (49200, 27, 1, 56, 0, 5, 6, 11)]
    ids = [m['id'] for m in doc['milestones']]
    assert ids.index('card-lake-earned-mb-maingate-door-omega') < ids.index('seg_lake_earned_mb_maingate_omega_mb_won')
    for check in e['checks']:
        for key in check['facts']:
            changed = dict(check['facts'])
            changed[key] += 1
            line = 'S pass=' + str(check['pass']) + ' ' + ' '.join(f'{k}={v}' for k, v in changed.items())
            assert key in rc.wrong_fact([check], line)


def test_segroute109_release_chain_new_game_to_the_title_has_no_forge():
    # m7-segroute109: the earned chain is the release chain. Walk `start` from decomp's last leg back to New Game: no link forges
    # (no card key release_check applies as a --save-* override or a story_card edit), the walk is a chain (no cycle) of 38
    # entries (39 until m7-segroute110 ran the win and the ending in one leg), and the last leg ends at the title (stage 1, chapter 0, no card)
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    forge = {'set_flags', 'clear_flags', 'stage', 'entry', 'pos', 'car', 'chapter', 'equipment', 'player_bytes'}
    chain, cur = [], 'seg_lake_earned_mb_maingate_through'
    while cur != 'new_game':
        assert cur in by_id and cur not in chain
        chain.append(cur)
        cur = by_id[cur].get('start', 'new_game')
    assert len(chain) == 38
    assert chain[-1] == 'card-attack' and chain[1] == 'card-lake-earned-mb-maingate-door'
    for eid in chain:
        e = by_id[eid]
        assert not forge & set(e.get('card') or {}), eid
        assert not forge & set(e), eid
    end = by_id[chain[0]]
    assert 'card' not in end
    last = end['checks'][-1]['facts']
    assert (last['stage'], last['chapter']) == (1, 0)
    ids = [m['id'] for m in doc['milestones']]
    assert all(ids.index(by_id[eid]['start']) < ids.index(eid) for eid in chain if by_id[eid].get('start', 'new_game') != 'new_game')


def retained_root(tmp_path, rows, entries=None):
    manifest(tmp_path, entries)
    for f in ('config/pc_play_old.press', 'config/pc_play_gone.press'):
        (tmp_path / f).write_text('pass:2 START\n')
    (tmp_path / 'config/release_retained.yaml').write_text(yaml.safe_dump(dict(version=1, retained=rows)))
    return tmp_path / 'config/release_milestones.yaml'


def old_row(**kw):
    return {'file': 'config/pc_play_old.press', 'class': 'superseded', 'covered_by': 'first', 'last_used': '06cd42fd6',
            'reason': 'a newer entry replays the leg', **kw}


def test_retained_press_files_do_not_warn(tmp_path):
    # m7-relcover2: a listed file (superseded or orphan, with a reason) gives no warning; an unlisted one still warns
    rows = [old_row()]
    doc, warnings = rc.load(retained_root(tmp_path, rows), tmp_path)
    assert doc['_retained'] == ['config/pc_play_old.press']
    assert warnings == ['route config/pc_play_gone.press has no milestone']
    rows.append({'file': 'config/pc_play_gone.press', 'class': 'orphan', 'last_used': 'abcdef1', 'reason': 'nothing uses it'})
    assert rc.load(retained_root(tmp_path, rows), tmp_path)[1] == []


@pytest.mark.parametrize('row, why', [
    (old_row(file='config/pc_play_missing.press'), 'does not exist'),
    (old_row(reason=' '), 'a reason'),
    (old_row(**{'class': 'dead'}), 'a reason'),
    (old_row(covered_by='nosuch'), 'covering entry'),
    ({k: v for k, v in old_row(**{'class': 'superseded'}).items() if k != 'covered_by'}, 'covering entry'),
    (old_row(**{'class': 'orphan'}), 'covering entry'),
    (old_row(last_used=6115), 'a commit'),
])
def test_retained_rows_are_checked(tmp_path, row, why):
    with pytest.raises(ValueError, match=why):
        rc.load(retained_root(tmp_path, [row]), tmp_path)


def test_retained_file_an_entry_plays_is_rejected(tmp_path):
    e = {**entry(), 'press_file': 'config/pc_play_old.press'}
    e.pop('presses')
    with pytest.raises(ValueError, match='replayed by a release entry'):
        rc.load(retained_root(tmp_path, [old_row()], [e]), tmp_path)
    with pytest.raises(ValueError, match='duplicate'):
        rc.load(retained_root(tmp_path, [old_row(), old_row()]), tmp_path)


def test_real_retained_list_names_real_commits():
    rows = yaml.safe_load((ROOT / rc.RETAINED).read_text())['retained']
    assert len(rows) == 34 and sum(r['class'] == 'orphan' for r in rows) == 1
    for r in rows:
        assert subprocess.run(['git', 'cat-file', '-e', r['last_used'] + '^{commit}'], cwd=ROOT).returncode == 0, r['file']
    # m7-relcover2fix (review finding 3): the S65 forest row names the entry whose press file 453be203f replaced
    doc, _ = rc.load()
    by_id = {e['id']: e for e in doc['milestones']}
    s65 = next(r for r in rows if r['file'] == 'config/pc_play_forest_entrance_s65.press')
    cover = by_id[s65['covered_by']]
    assert (s65['covered_by'], s65['last_used'], cover['start']) == ('card-earned-forest-604-survey', '453be203f', 'card-earned-woods-license')
    assert cover['press_file'] == 'config/pc_play_seg_forest_earned_entrance.press'


def test_custom_manifest_skips_the_retained_census(tmp_path):
    # m7-relcover2fix (review finding 1): RETAINED belongs to the canonical manifest; a --config with other entries (here one
    # that replays a retained file on purpose, and one that lacks the retained row's covering entry) loads with no census
    root = tmp_path / 'repo'
    root.mkdir()
    retained_root(root, [old_row()])
    replay = {**entry(), 'id': 'diag', 'press_file': 'config/pc_play_old.press'}
    replay.pop('presses')
    for entries in ([replay], [{**entry(), 'id': 'other'}]):
        custom = tmp_path / 'custom.yaml'
        custom.write_text(yaml.safe_dump(dict(version=1, milestones=entries)))
        doc, warnings = rc.load(custom, root)
        assert (doc['_canonical'], doc['_retained'], warnings) == (False, [], [])
        assert 'canonical' not in yaml.safe_load(rf.farm_config_text(doc))
    # the canonical manifest keeps every cross-check
    with pytest.raises(ValueError, match='replayed by a release entry'):
        rc.load(retained_root(root, [old_row()], [replay]), root)
    with pytest.raises(ValueError, match='covering entry'):
        rc.load(retained_root(root, [old_row()], [{**entry(), 'id': 'other'}]), root)


def test_farm_copy_of_the_canonical_manifest_keeps_the_census(tmp_path):
    # m7-relcover2fix: the farm side loads release-config.yaml, not CONFIG; the serialized copy carries canonical: true
    doc, _ = rc.load(retained_root(tmp_path, [old_row()]), tmp_path)
    text = rf.farm_config_text(doc)
    assert yaml.safe_load(text)['canonical'] is True
    farm = tmp_path / 'release-config.yaml'
    farm.write_text(text)
    doc2, warnings = rc.load(farm, tmp_path)
    assert doc2['_canonical'] and doc2['_retained'] == ['config/pc_play_old.press']
    assert warnings == ['route config/pc_play_gone.press has no milestone']
    (tmp_path / 'config/pc_play_old.press').unlink()
    with pytest.raises(ValueError, match='does not exist'):
        rc.load(farm, tmp_path)
    farm.write_text(text.replace('canonical: true', 'canonical: false'))
    with pytest.raises(ValueError, match='canonical: only true'):
        rc.load(farm, tmp_path)


def test_museum_earned_replays_the_legacy_inputs_from_an_unmodified_save():
    from forge_census import chain, forged

    doc, _ = rc.load()
    by_id = {entry['id']: entry for entry in doc['milestones']}
    parent = by_id['card-forest-entrance-unforged']
    route = by_id['museum-open-earned']
    lineage = chain(doc['milestones'], route['id'])
    assert len(lineage) == 6 and lineage[0]['start'] == 'new_game'
    assert all(not forged(entry) for entry in lineage)
    assert route['start'] == parent['id']
    assert parent['card'] == {'generate': True, 'at': 50684, 'files': 1, 'chain': 'copy'}
    assert len(parent['_presses']) == 5363
    assert parent['_presses'] == by_id['card-forest-entrance']['_presses']
    assert len(route['_presses']) == 2270
    assert route['_presses'] == by_id['museum-open']['_presses']

    facts = {check['pass']: check['facts'] for check in route['checks']}
    keys = ('stage', 'area', 'hp', 'flag36', 'flag37', 'flag549', 'flag7e4')
    assert {p: tuple(row.get(key) for key in keys) for p, row in facts.items()} == {
        8000: (8, 0, 96, 0, 0, 0, 1),
        9200: (8, 0, 96, 1, 0, 0, 1),
        18000: (4, 3, 88, 0, 0, 1, None),
        24800: (8, 0, 72, 0, 0, 1, 1),
        27400: (8, 0, 72, 0, 1, 0, 0),
        29500: (28, 0, 72, None, None, None, None),
        31380: (28, 1, 72, None, 1, 0, None),
    }
    assert route['frames'] == max(facts)
    assert facts[route['frames']]['hp_max'] == 96


@pytest.mark.parametrize('entry_id', ['card-forest-entrance-unforged', 'museum-open-earned'])
def test_museum_earned_rejects_wrong_or_missing_checkpoint_facts(entry_id):
    doc, _ = rc.load()
    milestone = next(entry for entry in doc['milestones'] if entry['id'] == entry_id)
    for check in milestone['checks']:
        p = check['pass']
        facts = check['facts']
        state = {key: value for key, value in facts.items() if key not in rc.MUSEUM_FLAGS}
        flags = {key: facts.get(key, 0) for key in rc.MUSEUM_FLAGS}

        def state_log(row):
            return f'S pass={p} ' + ' '.join(f'{key}={value}' for key, value in row.items())

        def flag_log(at, row):
            return f'pc_game: museum flags pass={at} ' + ' '.join(f'{key}={value}' for key, value in row.items())

        good = state_log(state)
        trace = flag_log(p, flags)
        assert rc.wrong_fact([check], good, trace) is None
        for key, value in state.items():
            for row in ({**state, key: value + 1}, {k: v for k, v in state.items() if k != key}):
                assert f'{key}=' in rc.wrong_fact([check], state_log(row), trace)
        for key in facts.keys() & flags.keys():
            wrong = flag_log(p - 1, {**flags, key: 1 - flags[key]})
            future = flag_log(p + 1, flags)
            assert f'{key}=' in rc.wrong_fact([check], good, wrong + '\n' + future)
            assert rc.wrong_fact([check], good, wrong + '\n' + trace) is None
            assert f'{key}=' in rc.wrong_fact([{'pass': p, 'facts': {key: flags[key]}}], good, future)


# m7-cdcharge1: the stage set-up charge (the default since m7-cdcharge5). config/release_charged.yaml replaces only with the charge, by id, in place,
# idempotently; an id the manifest lacks, or a repeated one, is a setup error; the replaced default routes stay counted by the census.
def charged_overlay(tmp_path, entries):
    (tmp_path / 'config/release_charged.yaml').write_text(yaml.safe_dump(dict(version=1, milestones=entries)))


def test_charged_overlay_replaces_only_when_asked(tmp_path):
    second = {**entry(), 'id': 'second', 'presses': ['pass:3 START']}
    p = manifest(tmp_path, [entry(), second])
    charged = {**second, 'presses': ['pass:4 START'], 'evidence': 'charged route'}
    charged_overlay(tmp_path, [charged])
    doc, _ = rc.load(p, tmp_path)
    assert doc['_charged'] is None and doc['milestones'][1]['evidence'] == 'documented route'
    doc, _ = rc.load(p, tmp_path, charged=True)
    assert doc['_charged'] == ['second'] and [e['id'] for e in doc['milestones']] == ['first', 'second']
    assert doc['milestones'][1]['evidence'] == 'charged route' and doc['milestones'][1]['_presses'][0]['spec'] == 'pass:4'
    copy = tmp_path / 'config/farm-copy.yaml'
    copy.write_text(rf.farm_config_text(doc))
    again, _ = rc.load(copy, tmp_path, charged=True)
    assert [{k: v for k, v in e.items() if not k.startswith('_')} for e in again['milestones']] == \
        [{k: v for k, v in e.items() if not k.startswith('_')} for e in doc['milestones']]


@pytest.mark.parametrize('bad', [[{**entry(), 'id': 'unknown'}], [entry(), entry()]])
def test_charged_overlay_rejects_unknown_or_repeated_ids(tmp_path, bad):
    p = manifest(tmp_path)
    charged_overlay(tmp_path, bad)
    with pytest.raises(ValueError, match='release_charged.yaml'):
        rc.load(p, tmp_path, charged=True)


def test_charged_overlay_on_a_given_config_applies_only_its_ids(tmp_path, capsys, monkeypatch):
    # m7-relproc1 F1: a one-entry --config (docs/release-audit-1.0.md step 4) loads with the charge on: the overlay entries whose ids
    # it has replace them, the others are skipped and named; the release manifest stays strict (the parametrized test above)
    second = {**entry(), 'id': 'second', 'presses': ['pass:3 START']}
    manifest(tmp_path, [entry(), second])
    one = tmp_path / 'config/one.yaml'
    one.write_text(yaml.safe_dump(dict(version=1, milestones=[second])))
    charged_overlay(tmp_path, [{**entry(), 'id': 'unknown'}, {**second, 'presses': ['pass:4 START'], 'evidence': 'charged route'}])
    with pytest.raises(ValueError, match="'unknown' is not a manifest id"):
        rc.load(tmp_path / rc.CONFIG, tmp_path, charged=True)
    doc, _ = rc.load(one, tmp_path, charged=True)
    assert doc['_charged'] == ['second'] and doc['milestones'][0]['evidence'] == 'charged route'
    charged_overlay(tmp_path, [{**entry(), 'id': 'unknown'}])
    doc, _ = rc.load(one, tmp_path, charged=True)
    assert doc['_charged'] == [] and doc['milestones'][0]['evidence'] == 'documented route'
    charged_overlay(tmp_path, [second, second])   # a repeated charged id still stops, strict or not
    with pytest.raises(ValueError, match='repeats'):
        rc.load(one, tmp_path, charged=True)
    # main names the applied ids (the stop after load keeps the replay out of the test)
    charged_overlay(tmp_path, [{**second, 'evidence': 'charged route'}])
    monkeypatch.setattr(rc, 'ROOT', tmp_path)
    monkeypatch.setattr(rc, 'build', lambda: (_ for _ in ()).throw(ValueError('stop')))
    assert rc.main(['--config', str(one)]) == 2
    assert 'release-check: NOTE config/release_charged.yaml: 1 charged entry applied to this --config (second)' in capsys.readouterr().out


def test_charged_overlay_keeps_replaced_routes_in_the_census(tmp_path):
    e = {**entry(), 'press_file': 'config/pc_play_base.press'}
    del e['presses']
    p = manifest(tmp_path, [e])
    (tmp_path / 'config/pc_play_base.press').write_text('pass:2 START,1\n')
    (tmp_path / 'config/release_inputs/charged').mkdir(parents=True)
    (tmp_path / 'config/release_inputs/charged/base.press').write_text('pass:3 START,1\n')
    charged_overlay(tmp_path, [{**e, 'press_file': 'config/release_inputs/charged/base.press'}])
    assert tmp_path / rc.CONFIG == p   # the census runs for the canonical manifest only
    doc, warnings = rc.load(p, tmp_path, charged=True)
    assert warnings == [] and doc['milestones'][0]['_presses'][0]['spec'] == 'pass:3'


def test_stage_setup_charge_reaches_every_replay_and_the_farm_job(tmp_path):
    a = args(ROOT / 'build/pc/pc_game')
    e = entry()
    e['_presses'] = []
    # m7-cdcharge5: on by default (an options object without the field included); both states reach pc_game explicitly
    cmd = rc.command(e, a, tmp_path, {})
    assert '--stage-setup-charge' in cmd and '--no-stage-setup-charge' not in cmd
    text = rf.script(a, '--chd')
    assert '--stage-setup-charge' in text and '--no-stage-setup-charge' not in text
    assert subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0
    a.stage_setup_charge = False
    cmd = rc.command(e, a, tmp_path, {})
    assert '--no-stage-setup-charge' in cmd and '--stage-setup-charge' not in cmd
    text = rf.script(a, '--chd')
    assert '--no-stage-setup-charge' in text and subprocess.run(['bash', '-n'], input=text, text=True).returncode == 0


def test_stage_setup_charge_is_the_default_and_the_opt_out_reads_the_manifest_alone(monkeypatch):
    # m7-cdcharge5: release_check with no flag merges config/release_charged.yaml; --no-stage-setup-charge does not
    seen = []

    def load(path, root, charged=False):
        seen.append(charged)
        raise ValueError('stop')

    monkeypatch.setattr(rc, 'load', load)
    assert rc.main([]) == 2 and rc.main(['--stage-setup-charge']) == 2 and rc.main(['--no-stage-setup-charge']) == 2
    assert seen == [True, True, False]


def test_stage_setup_charge_needs_a_game_that_has_it(monkeypatch):
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(stdout='', stderr='--cd-timing off|cpu'))
    with pytest.raises(ValueError, match='lacks --stage-setup-charge'):
        rc.check_timing_option(Path('pc_game'))
    with pytest.raises(ValueError, match='lacks --stage-setup-charge'):
        rc.check_timing_option(Path('pc_game'), charged=True)
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(stdout='', stderr='--cd-timing off|cpu] [--stage-setup-charge]'))
    rc.check_timing_option(Path('pc_game'), charged=True)
    with pytest.raises(ValueError, match='lacks --no-stage-setup-charge'):   # m7-cdcharge5: the opt-out needs a flipped game
        rc.check_timing_option(Path('pc_game'), charged=False)
    monkeypatch.setattr(rc.subprocess, 'run', lambda *a, **k: Namespace(
        stdout='', stderr='--cd-timing off|cpu] [--stage-setup-charge | --no-stage-setup-charge]'))
    rc.check_timing_option(Path('pc_game'))
    rc.check_timing_option(Path('pc_game'), charged=False)
