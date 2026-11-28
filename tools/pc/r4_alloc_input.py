#!/usr/bin/env python3
"""Scratch-only allocator observations. No production objects or allocation changes.

Build with --build DIR after make pc. Enable with MML_R4_EON_TRACE=1.
Selected scalar inputs only; generated source and captures stay ignored.
"""
import argparse
import re
from pathlib import Path
import r4_eon_history as history

HOOK = r'''        if (hist_enabled() && pc_clock_vblanks() >= 12900 && pc_clock_vblanks() <= 13200) {
            hist_prefix("request");
            fprintf(stderr, "channel=%d program=%u tone=%d key=%d priority=%u\n", ch, t->channel[ch].program, i, key, tone.priority);
            for (int c=0; c<limit; ++c) {
                PcSpuVoiceState st = pc_spu_voice_state(c);
                hist_prefix("candidate");
                fprintf(stderr, "voice=%d active=%d held=%u pending=%u on=%u off=%u priority=%u env=%u phase=%d endx=%d serial=%u on_tick=%u off_tick=%u same_tick=%d note=%d\n",
                    c, notes[c].active, (held>>c)&1, (pc_snd_spu_pending()>>c)&1,
                    (seq_on>>c)&1, (seq_off>>c)&1, notes[c].tone.priority, st.envx, st.phase, st.endx,
                    notes[c].serial, notes[c].on_tick, notes[c].off_tick,
                    notes[c].on_tick == sound_tick, notes[c].note);
            }
        }
'''
ANCHOR = '        v = pick(limit, tone.priority);'


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--build', type=Path, required=True)
    args = ap.parse_args()
    # Reuse the private-object linker; override only its source transformer.
    history.instrument = instrument
    try:
        history.build(args.build)
    finally:
        history.instrument = _original_history_instrument


_original_history_instrument = history.instrument
# Keep the original helper transformation independent of the build override.
def instrument(source):
    if source.count(ANCHOR) != 1:
        raise ValueError('allocator anchor changed')
    return _original_history_instrument(source.replace(ANCHOR, HOOK + ANCHOR))

def validate_redux(text):
    from redux_libsnd import SetupError
    requests = re.findall(r'^alloc-request: id=(\d+) ', text, re.M)
    results = re.findall(r'^alloc-result: id=(\d+) .*voice=(\d+)\s*$', text, re.M)
    if not requests or requests != [r[0] for r in results] or len(set(requests)) != len(requests):
        raise SetupError('allocator requests/results missing or inconsistent')
    for ident in requests:
        voices = re.findall(rf'^alloc-candidate: id={ident} .*voice=(\d+) ', text, re.M)
        if list(map(int, voices)) != list(range(15)):
            raise SetupError('allocator candidate set incomplete')


if __name__ == '__main__':
    main()
