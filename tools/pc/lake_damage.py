#!/usr/bin/env python3
"""Observe Lake damage on the native PC executable, never on an emulator.

Writes generated GDB instructions and observations beneath build/pc/. No game
memory, cards, or generated observations belong in git. Event p is frame_calls
at the function entry; the corresponding Jev top has pass p+1.
"""
from __future__ import annotations
import argparse
from collections import Counter
import json
import os
from pathlib import Path
import subprocess
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
import jev_play
import jev_pcrun


def summarize(rows, start, end):
    rows = [r for r in rows if start <= r['p'] <= end]
    states = [r for r in rows if r['event'] == 'state']
    counts = Counter()
    outgoing = Counter()
    for r in rows:
        if r['event'] == 'boat_hit' and r['boat'][0] > 0 and r['pause'] == 0:
            words = [int(v, 16) for v in r['rec']['hitwords'][::2]]
            damage = max((w & 0xffffff for w in words if w & 0x1c000000), default=0)
            if damage:
                counts[damage] += 1
        if r['event'] == 'part_hit':
            for part in r['parts']:
                word = int(part['hit'], 16)
                if part['hp'] > 0 and word & 0x38000000 and word & 0xffffff:
                    outgoing[word & 0xffffff] += 1
    return dict(first=states[0] if states else None, last=states[-1] if states else None,
                boat_damage_counts=dict(sorted(counts.items())),
                boat_nominal_damage=sum(k*v for k,v in counts.items()),
                part_damage_counts=dict(sorted(outgoing.items())),
                part_nominal_damage=sum(k*v for k,v in outgoing.items()),
                boat_hp_lost=(states[0]['boat'][0] - states[-1]['boat'][0]) if states else None,
                part_hp_lost=[a-b for a,b in zip(states[0]['parts'], states[-1]['parts'])] if states else None)


GDB_SCRIPT = r'''import gdb,struct,json
from pathlib import Path
out=Path(OUT)
f=(out/'damage.jsonl').open('w');last=None

def read(o,n):return bytes(gdb.selected_inferior().read_memory(int(gdb.parse_and_eval('&ps1ram'))+(o&0x1fffff),n))
def actor(addr):
 if not 0x80000000<=addr<0x80200000:return None
 r=read(addr,0xcc)
 return dict(addr=hex(addr),hdr=list(r[:16]),pos=struct.unpack_from('<3h',r,0x14),hitwords=[hex(v) for v in struct.unpack_from('<4I',r,0xbc)])
class Boat(gdb.Breakpoint):
 def stop(self):
  p=int(gdb.parse_and_eval('frame_calls'))
  if p < START_PASS or p > END_PASS:return False
  ptr=int(gdb.parse_and_eval('rec'));base=int(gdb.parse_and_eval('&ps1ram'));addr=0x80000000+(ptr-base)
  r=read(addr,0xcc);w=struct.unpack_from('<4I',r,0xbc)
  if any(v&0xffffff and v&0x1c000000 for v in w[::2]):
   row=dict(event='boat_hit',p=p,boat=struct.unpack('<2h',read(0xc1b6c,4)),rec=actor(addr),sources=[actor(w[1]),actor(w[3])],pause=struct.unpack('<H',read(0xc1c84,2))[0]);f.write(json.dumps(row)+'\n');f.flush()
  return False
class Parts(gdb.Breakpoint):
 def stop(self):
  p=int(gdb.parse_and_eval('frame_calls'))
  if p < START_PASS or p > END_PASS:return False
  ptr=int(gdb.parse_and_eval('rec'));base=int(gdb.parse_and_eval('&ps1ram'));addr=0x80000000+(ptr-base);r=read(addr,0x424)
  parts=[dict(i=i,hp=struct.unpack_from('<h',r,o+0x10)[0],hit=hex(struct.unpack_from('<I',r,o+8)[0])) for i,o in enumerate((0x410,0x390,0x3a4,0x3e8,0x3fc))]
  if any(int(q['hit'],16)&0xffffff for q in parts):f.write(json.dumps(dict(event='part_hit',p=p,parts=parts))+'\n');f.flush()
  return False
def pairdata():
 result=[]
 for index in (int(gdb.parse_and_eval('*pi')),int(gdb.parse_and_eval('*pj'))):
  entry=read(0xa2f48+12*index,12)
  link=struct.unpack_from('<I',entry,8)[0]&0x7fffff
  item=dict(index=index,pos=struct.unpack_from('<3h',entry),link=hex(link),damage=hex(struct.unpack('<I',read(0xa32e0+4*index,4))[0]))
  for base,count,stride in ((0x9f108,16,0x3c0),(0xc3580,4,0x5a4),(0x9cf88,32,0x10c),(0xbfb20,16,0x10c)):
   if base<=link<base+count*stride:
    slot=(link-base)//stride
    item.update(pool=hex(base),slot=slot,offset=hex((link-base)%stride),actor=actor(0x80000000+base+slot*stride))
  result.append(item)
 return result
class Source(gdb.Breakpoint):
 def stop(self):
  p=int(gdb.parse_and_eval('frame_calls'))
  if p < START_PASS or p > END_PASS:return False
  value=struct.unpack('<I',read(0x9d04c,4))[0]
  if value&0xffffff:
   f.write(json.dumps(dict(event='collision_write',p=p,value=hex(value),pairs=pairdata()))+'\n');f.flush()
  return False
watch=None
class State(gdb.Breakpoint):
 def stop(self):
  p=int(gdb.parse_and_eval('frame_calls'))
  if p < START_PASS or p > END_PASS:return False
  global last,watch
  if SOURCE_TRACE and watch is None:
   watch=Source('*(unsigned int*)((char*)&ps1ram+0x9d04c)',gdb.BP_WATCHPOINT,wp_class=gdb.WP_WRITE)
  b=struct.unpack('<2h',read(0xc1b6c,4));r=read(0xc3580,0x424);ps=[struct.unpack_from('<h',r,o+0x10)[0] for o in (0x410,0x390,0x3a4,0x3e8,0x3fc)]
  sig=(b,ps)
  if sig!=last:
   f.write(json.dumps(dict(event='state',p=p,boat=b,parts=ps,enemy=actor(0x800c3580)))+'\n');f.flush();last=sig
  return False
Boat('st0b__Stg_aim_state_follow_path');Parts('st0b__St0b_apply_multi_part_damage');State('pc_jev_state_text');gdb.execute('run')
if gdb.selected_inferior().pid == 0:
 (out/'complete').write_text('exited\n')
'''

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--name', required=True)
    ap.add_argument('--press-file', type=Path)
    ap.add_argument('--card', type=Path)
    ap.add_argument('--from-pass', type=int, required=True)
    ap.add_argument('--end-pass', type=int, required=True)
    ap.add_argument('--summarize-only', type=Path)
    ap.add_argument('--timeout', type=int, default=900)
    ap.add_argument('--sources', action='store_true', help='watch native boat hit writes and record collision-pair actor sources')
    args = ap.parse_args(argv)
    if args.from_pass < 0 or args.end_pass < args.from_pass:
        ap.error('invalid pass range')
    if not args.name or any(c not in 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_' for c in args.name):
        ap.error('name must be a simple directory name')
    out = Path('build/pc/lake-damage') / args.name
    out.mkdir(parents=True, exist_ok=True)
    data = args.summarize_only
    if data is None:
        if args.press_file is None or args.card is None:
            ap.error('measurement requires --press-file and --card')
        presses = jev_play.load_script_file(args.press_file, min_hold=1)
        command = jev_pcrun.program_args(out, presses, 'replay', end_pass=args.end_pass,
                    from_pass=args.from_pass, step=1, wait_s=120, card1=args.card, cd_timing='cpu')
        i = command.index('--dump-at')
        del command[i:i+3]
        command += ['--frames', str(args.end_pass), '--trace-state']
        instructions = GDB_SCRIPT.replace('OUT', repr(str(out))).replace('START_PASS', str(args.from_pass)).replace('END_PASS', str(args.end_pass)).replace('SOURCE_TRACE', repr(args.sources))
        script = out / 'read.py'
        script.write_text(instructions)
        (out / 'complete').unlink(missing_ok=True)
        with (out / 'gdb.log').open('w') as log:
            result = subprocess.run(['gdb', '-q', '-batch', '-x', str(script), '--args', 'build/pc/pc_game', *map(str, command)],
                    env={**os.environ, 'SDL_VIDEODRIVER':'dummy', 'SDL_AUDIODRIVER':'dummy'},
                    stdout=log, stderr=subprocess.STDOUT, timeout=args.timeout)
        if result.returncode or not (out / 'complete').exists():
            print('Lake observation stopped before process exit; see '+str(out / 'gdb.log'), file=sys.stderr)
            return result.returncode or 1
        data = out / 'damage.jsonl'
    rows = [json.loads(line) for line in data.read_text().splitlines() if line.strip()]
    result = summarize(rows, args.from_pass, args.end_pass)
    result.update(source=str(data), from_pass=args.from_pass, end_pass=args.end_pass)
    (out / 'summary.json').write_text(json.dumps(result, indent=2)+'\n')
    print(json.dumps(result))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
