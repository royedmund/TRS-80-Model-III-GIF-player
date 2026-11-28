#!/usr/bin/env python3
"""Build a local slideshow source tree from George Phillips's original archive.
Original code is not distributed by this package. Python 3.9+.
"""
import argparse, hashlib, zipfile, shutil
from pathlib import Path
SHA = 'a5da16be840e0bc634cb871901332b7bad32bf827358b6ae39968b2e5e4e3305'

def once(s, old, new):
    if s.count(old) != 1:
        raise ValueError('Patch anchor not unique: '+repr(old[:80]))
    return s.replace(old,new,1)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive',type=Path)
    p.add_argument('--out',type=Path,default=Path('local-build'))
    p.add_argument('--seconds',type=int,default=20)
    p.add_argument('--hz',type=int,choices=[25,30],default=25)
    a=p.parse_args()
    if not 1<=a.seconds<=45: p.error('seconds must be 1–45 (Nano watchdog is 50 seconds)')
    if hashlib.sha256(a.archive.read_bytes()).hexdigest()!=SHA: p.error('unexpected upstream archive SHA-256')
    if a.out.exists(): p.error('output already exists')
    with zipfile.ZipFile(a.archive) as z:
        for entry in z.infolist():
            if not (a.out/entry.filename).resolve().is_relative_to(a.out.resolve()): p.error('unsafe path')
        if z.testzip(): p.error('bad ZIP CRC')
        z.extractall(a.out)
    root=a.out/'src/gif'
    s=(root/'gif.z').read_text()
    # Keep DOS conditional paths, replace all DOS I/O with our native-FAT driver.
    s=once(s,'include\tos_dos.inc','include\tslideshow.inc')
    s=once(s,'\tinclude ../beamlib/checkgfx.inc','')
    # New entry saves the DOS stack, retains the decoder dictionary layout.
    begin=s.index('start:\n\tld\tsp,stack'); end=s.index('opt_done:\n',begin)
    s=s[:begin]+'''start:
\tld (slide_savedsp),sp
\tld sp,stack
\tdi
\txor a
\tld (slide_error),a
\tld hl,$ffff
\tld de,($4411) ; not used: LDOS uses full 48K baseline below
\tld (top0),a ; overwritten as word below
\tld hl,0
\tld (top0),hl
\tld hl,$5200
\tld (mem2),hl
\tcall no_prev_init
\tcall slide_init
\tjp slide_next
opt_done:
'''+s[end+len('opt_done:\n'):]
    # Remove original command parser and jump directly to the named file.
    s=once(s,'opt_done:\n\tdec\thl\n\tld\ta,(hl)\n\tor\ta\n\tjr\tz,usage\n\tcall\tos_open','opt_done:\n\tcall\tos_open')
    # Remove hardware detection / non-Model-III drivers. Keep standard semigraphics only.
    begin=s.index('; Decide if we\'re Model I, III or 4'); end=s.index('decided:',begin)
    s=s[:begin]+'''\tcall slide_validate
\tld a,3
\tld (model),a
\tcall setup_char_m1
'''+s[end:]
    s=once(s,'\tld\t(code_bits),a','\tcp 2\n\tjp c,slide_fail\n\tcp 9\n\tjp nc,slide_fail\n\tld\t(code_bits),a')
    s=once(s,'process_line:\n','process_line:\n\tcall slide_count_line\n')
    # On decoder-reported error, abort rather than continue with uncertain state.
    s=once(s,'\tjp\tos_exit\n\nlzw_code_orig:','\tjp\tslide_fail\n\nlzw_code_orig:')
    s=once(s,'\tjp\tos_exit\n\nline_init:','\tjp\tslide_fail\n\nline_init:')
    begin=s.index('m3gfx_start:'); end=s.index('dynmem1:',begin)
    # Shared line/mix helpers actually live in the upstream hires driver.
    h=(root/'hires.inc').read_text()
    common=h[h.index('update_linevar:'):h.index('; Combine pairs of lines')]+h[h.index('update_mix_linevar:'):h.index('dither_hires:')]+h[h.index('mix_pair:'):h.index('; Only need 3 patch locations.')]
    (root/'slide_common.inc').write_text(common)
    s=s[:begin]+'\tinclude slide_common.inc\n'+s[end:]
    # LDOS resident memory must not be allocated below load address.
    # Reserve all high RAM as upstream does; requires a plain 48K LDOS boot.
    s=s.replace('\tld hl,$ffff\n\tld de,($4411) ; not used: LDOS uses full 48K baseline below\n\tld (top0),a ; overwritten as word below\n','')
    s=once(s,'start:\n\tld (slide_savedsp),sp','start:\n\tld hl,($4411)\n\tld de,dynmem0+3200\n\tor a\n\tsbc hl,de\n\tjp c,$4030\n\tld (slide_savedsp),sp')
    s=once(s,'\tld hl,0\n\tld (top0),hl','\tld hl,($4411)\n\tinc hl\n\tld (top0),hl')
    s=once(s,'dynmem1:\n','dynmem1:\n\tassert dynmem1 < stack-128\n')
    (root/'GIFSHOW.z').write_text(s)
    g=(root/'chargfx.inc').read_text()
    # Replace manual key handling, leaving the original viewport renderer.
    g=once(g,'keylp:\tld\thl,(row_x)','keylp:\tjp slide_hold\n\tld\thl,(row_x)')
    # Clear screen before first final redraw; decoding may have wrapped
    # progressive rows, and smaller images should have a black border.
    g=once(g,'display_char:\n','display_char:\n\tld hl,$3c00\n\tld de,$3c01\n\tld bc,1023\n\tld (hl),$80\n\tldir\n')
    (root/'chargfx.inc').write_text(g)
    i=Path(__file__).with_name('slideshow.inc').read_text()
    i=once(i,'slide_hz equ 25',f'slide_hz equ {a.hz}')
    i=once(i,'slide_seconds equ 20',f'slide_seconds equ {a.seconds}')
    (root/'slideshow.inc').write_text(i)
    print(f'Prepared {root / "GIFSHOW.z"}; cd {root} and run zmac --zmac GIFSHOW.z')
if __name__=='__main__': main()
