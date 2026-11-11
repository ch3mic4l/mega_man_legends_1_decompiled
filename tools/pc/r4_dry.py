#!/usr/bin/env python3
"""Inspect a single dry window using the already declared global audio alignment.

Voice records are 24 x (envelope, interpolated raw, dry L, dry R), little-endian
s32, before the main gain. Pair notes by full programmed identity, never voice
number alone. No lag search, local alignment or gain fit is performed.
"""
import argparse
from array import array
import hashlib
import math
from pathlib import Path
import re
import sys

import r4_attrib as attrib

RATE = attrib.RATE
STRIDE = 96
OFF = re.compile(r'(?:native|spu)-off: sample=(\d+) voice=(\d+)')


def read_voices(path, frames):
    data = array('i')
    data.frombytes(path.read_bytes())
    if data.itemsize != 4 or len(data) != frames * STRIDE:
        raise ValueError(f'{path}: need 384 bytes per component frame')
    if sys.byteorder != 'little':
        data.byteswap()
    return data


def trace(data, start, count, voice, field):
    return data[start*STRIDE+voice*4+field:(start+count)*STRIDE:STRIDE]


def kon_aligned(data, start, count, voice, field, delta):
    """Use only the measured key offset: reference sample = global sample - delta."""
    start -= delta
    if start < 0 or start + count > len(data) // STRIDE:
        raise ValueError('KON-aligned window outside voice sidecar')
    return trace(data, start, count, voice, field)


def correlation(a, b):
    denom = math.sqrt(sum(x*x for x in a)*sum(x*x for x in b))
    return sum(x*y for x,y in zip(a,b))/denom if denom else 0.0


def dry_sum(data, parts, start, count):
    for i in range(start, start+count):
        for channel in range(2):
            if sum(data[i*STRIDE+v*4+2+channel] for v in range(24)) != parts[i*8+channel*4]:
                raise ValueError(f'voice dry sum differs from parts at {i}, {channel}')


def check_contributors(data, start, count, selected, label):
    """Reject omitted R contributors even when their samples cancel in the sum."""
    missing = [v for v in range(24) if v not in selected and
               any(trace(data, start, count, v, 3))]
    if missing:
        raise ValueError(f'{label}: non-zero dry R voices omitted from selected notes: {missing}')


def events(text):
    return [tuple(map(int,m.groups())) for m in attrib.KEY.finditer(text)]


def off_after(text, key, end):
    return [int(s) for s,v in OFF.findall(text) if int(v)==key[1] and key[0]<=int(s)<end]


def analyze(args):
    nsample, rsample, origin = (round(t*RATE) for t in (args.window,args.redux_window,args.native_origin))
    count = 4410
    nd, rd = attrib.parts(args.native_parts), attrib.parts(args.redux_parts)
    nv, rv = read_voices(args.native_voices,len(nd)//8), read_voices(args.redux_voices,len(rd)//8)
    ni, ri = nsample-origin, rsample
    if min(ni,ri)<0 or ni+count>len(nd)//8 or ri+count>len(rd)//8:
        raise ValueError('window outside sidecars')
    dry_sum(nv,nd,ni,count); dry_sum(rv,rd,ri,count)
    nt, rt = args.native_log.read_text(), args.redux_log.read_text()
    nk, rk = events(nt), events(rt)
    # The global anchor is native 228 = Redux 5.170; pair the original whole jingle.
    pairs, missing, extra = attrib.key_pairs(nt,rt,228*RATE,round(5.17*RATE),10*RATE)
    print(f'Window: native {args.window:.3f}..{args.window+.1:.3f} R; Redux {args.redux_window:.3f}..{args.redux_window+.1:.3f} R.')
    print('Fixed global alignment; no phase/lag search or gain fit. Voice dry sums exactly reconstruct components in this window.')
    print(f'Full-identity keys: {len(pairs)} pairs, {len(missing)} missing, {extra} extra.')
    print('| Native/Redux voice | KON samples | Previous KON samples | KOFF samples since KON | ENV mean N/R | ENV max absolute difference | Raw RMS Δ dB / correlation | Dry R RMS N/R dBFS |')
    print('|---|---|---|---|---|---:|---|---|')
    voices_n, voices_r, aligned_r = [], [], []
    selected_n, selected_r = set(), set()
    for n,r,delta in pairs:
        if n[0]>nsample or r[0]>rsample:
            continue
        # Ignore a note superseded on either physical voice before this window.
        if any(k[1]==n[1] and n[0]<k[0]<=nsample for k in nk) or any(k[1]==r[1] and r[0]<k[0]<=rsample for k in rk):
            continue
        en, er = trace(nv,ni,count,n[1],0),trace(rv,ri,count,r[1],0)
        dn, dr = trace(nv,ni,count,n[1],3),trace(rv,ri,count,r[1],3)
        if not any(en) and not any(er) and not any(dn) and not any(dr):
            continue
        xn,xr = trace(nv,ni,count,n[1],1),trace(rv,ri,count,r[1],1)
        prevn=max((k[0] for k in nk if k[1]==n[1] and k[0]<n[0]),default=None)
        prevr=max((k[0] for k in rk if k[1]==r[1] and k[0]<r[0]),default=None)
        print(f'| {n[1]}/{r[1]} | {n[0]}/{r[0]} (global offset {delta:+d}) | {prevn}/{prevr} | '
              f'{off_after(nt,n,nsample+count)}/{off_after(rt,r,rsample+count)} | '
              f'{sum(en)/count:.3f}/{sum(er)/count:.3f} | {max(abs(a-b) for a,b in zip(en,er))} | '
              f'{attrib.number(attrib.level(xn)-attrib.level(xr))} / {correlation(xn,xr):+.6f} | '
              f'{attrib.level(dn):.3f}/{attrib.level(dr):.3f} |')
        print(f'  identity: start={n[2]} pitch={n[3]} adsr1={n[4]} adsr2={n[5]} vl={n[6]} vr={n[7]}')
        ar = kon_aligned(rv,ri,count,r[1],3,delta)
        ax = kon_aligned(rv,ri,count,r[1],1,delta)
        print(f'  KON-aligned (measured offsets, no fit): raw correlation={correlation(xn,ax):+.6f}, '
              f'dry R correlation={correlation(dn,ar):+.6f}, offset={delta:+d} samples.')
        voices_n.append(dn); voices_r.append(dr); aligned_r.append(ar)
        selected_n.add(n[1]); selected_r.add(r[1])
    check_contributors(nv,ni,count,selected_n,'native')
    check_contributors(rv,ri,count,selected_r,'Redux')
    print('Voice-filter check: every non-zero dry R contributor is selected on both sides.')
    for label,data,pos,vs in [('native',nd,ni,voices_n),('Redux',rd,ri,voices_r)]:
        dry = [data[i*8+4] for i in range(pos,pos+count)]
        wet = [data[i*8+5] for i in range(pos,pos+count)]
        energy = sum(x*x for x in dry)/count
        individual = sum(sum(x*x for x in v) for v in vs)/count
        cross = 2*sum(x*y for x,y in zip(dry,wet))/count
        print(f'{label}: dry R={attrib.level(dry):.6f} dBFS; mean-square dry={energy:.6f}, '
              f'sum individual={individual:.6f}, intervoice cross={energy-individual:.6f}, dry/wet cross={cross:.6f}.')
    aligned_sum = [sum(x) for x in zip(*aligned_r)]
    native_sum = [nd[i*8+4] for i in range(ni,ni+count)]
    print(f'KON-aligned (measured offsets, no fit): Redux dry R={attrib.level(aligned_sum):.6f} dBFS; '
          f'mean-square dry={sum(x*x for x in aligned_sum)/count:.6f}; '
          f'native minus Redux={attrib.level(native_sum)-attrib.level(aligned_sum):+.6f} dB.')
    for flag in ('native_voices' ,'redux_voices','native_parts','redux_parts','native_log','redux_log'):
        path=getattr(args,flag)
        with path.open('rb') as file:
            print(f'{flag}: {path} sha256 {hashlib.file_digest(file,"sha256").hexdigest()}')


def main(argv=None):
    ap=argparse.ArgumentParser(description=__doc__)
    for flag in ('native-voices','redux-voices','native-parts','redux-parts','native-log','redux-log'):
        ap.add_argument('--'+flag,type=Path,required=True)
    ap.add_argument('--native-origin',type=float,default=227)
    ap.add_argument('--window',type=float,default=234.3)
    ap.add_argument('--redux-window',type=float,default=11.47)
    args=ap.parse_args(argv)
    try:
        if not all(math.isfinite(x) and x>=0 for x in (args.native_origin,args.window,args.redux_window)):
            raise ValueError('invalid time')
        analyze(args)
    except (ValueError,OSError) as error:
        print(f'r4-dry: {error}',file=sys.stderr)
        return 2
    return 0


if __name__=='__main__':
    raise SystemExit(main())
