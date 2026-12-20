#!/usr/bin/env python3
"""Crescendo programok beirasa egy GrandOrgue .cmb fajlba.

Hasznalat:
  python crescendo_cmb.py --cmb <fajl.cmb> --spec <spec.json> [--church "Templom neve"]

- Ha a .cmb nem letezik, letrehoz egy minimalis fajlt ([Organ] ChurchName=...),
  ami beepitett (bundled) <odf neve>.cmb-kent hasznalhato az ODF mellett.
- Ha letezik, biztonsagi mentest keszit (.bak-<idobelyeg>), kicsereli a megadott
  crescendo bank(ok) szakaszait, es torli az ODFHash bejegyzest, hogy a modositott
  ODF betoltesekor ne jojjon fel az "eltero ODF" kerdes (a GO mentesnel visszairja).
  A tomoritett (gzip) .cmb-t is kezeli; az eredmenyt tomoritetlenul irja, azt is
  beolvassa a GrandOrgue.

spec.json:
{
  "banks": [
    {"bank": "A", "override": false,
     "stages": [ {"switches": [14, 1]}, {"switches": [18]}, ... ]}
  ]
}
Egy stage elemei: "switches": globalis kapcsolo szamok (ODF [SwitchNNN]),
"stops": [[manual, stop_index_a_manualon], ...], "couplers": [[manual, idx], ...],
"tremulants": [idx, ...]. A lepesek kumulativak: minden lepes tartalmazza az
osszes korabbit, a meg nem szolo elemeket pedig kikapcsolva (negativ szam), igy
a pedal visszafele is mukodik. Az 1. lepes (pedal zarva) mindent kikapcsol, a
2..32. lepesek kozott a stage-ek egyenletesen oszlanak el. "override": false =
hozzaado mod: a kezzel behuzott regisztereket a crescendo nem bantja.
"""
import argparse, datetime, gzip, json, os, re, shutil, sys

STEPS = 32


def read_text(path):
    data = open(path, 'rb').read()
    if data[:2] == b'\x1f\x8b':  # a GrandOrgue tomoritve menti a .cmb-t
        data = gzip.decompress(data)
    if data.startswith(b'\xef\xbb\xbf'):
        return data[3:].decode('utf-8')
    try:
        return data.decode('utf-8')
    except UnicodeDecodeError:
        return data.decode('latin-1')


def split_sections(text):
    """[(name|None, [lines])] sorrendtartoan."""
    sections, cur, lines = [], None, []
    for line in text.splitlines():
        m = re.match(r'^\s*\[([^\]]+)\]\s*$', line)
        if m:
            sections.append((cur, lines))
            cur, lines = m.group(1), [line]
        else:
            lines.append(line)
    sections.append((cur, lines))
    return sections


def step_contents(stages):
    """32 lepes tartalma. Minden lepes felsorolja a crescendo osszes elemet:
    a mar bekapcsoltakat pozitiv, a meg ki nem kapcsoltakat negativ szammal,
    igy visszafele mozgatva a pedal le is veszi oket. 1. lepes: minden ki."""
    keys = ('switches', 'stops', 'couplers', 'tremulants')
    n = len(stages)
    allv = {k: [] for k in keys}
    for st in stages:
        for k in keys:
            for v in st.get(k, []):
                if v not in allv[k]:
                    allv[k].append(v)
    result = []
    for s in range(STEPS):  # 0-bazisu lepes index
        upto = 0 if s == 0 else -(-s * n // (STEPS - 1))  # ceil(s*n/31)
        on = {k: [] for k in keys}
        for st in stages[:upto]:
            for k in keys:
                on[k].extend(st.get(k, []))
        acc = {}
        for k in keys:
            if k in ('stops', 'couplers'):
                acc[k] = [[m, i if [m, i] in on[k] else -i] for m, i in allv[k]]
            else:
                acc[k] = [v if v in on[k] else -v for v in allv[k]]
        result.append(acc)
    return result


def section_lines(name, c):
    c = c or {}
    stops, coup = c.get('stops', []), c.get('couplers', [])
    trem, sw = c.get('tremulants', []), c.get('switches', [])
    out = ['[%s]' % name, 'IsFull=N', 'HasScope=N', 'NumberOfStops=%d' % len(stops)]
    for i, (m, s) in enumerate(stops, 1):
        out += ['StopManual%03d=%d' % (i, m), 'StopNumber%03d=%d' % (i, s)]
    out.append('NumberOfCouplers=%d' % len(coup))
    for i, (m, s) in enumerate(coup, 1):
        out += ['CouplerManual%03d=%d' % (i, m), 'CouplerNumber%03d=%d' % (i, s)]
    out.append('NumberOfTremulants=%d' % len(trem))
    for i, t in enumerate(trem, 1):
        out.append('TremulantNumber%03d=%d' % (i, t))
    out.append('NumberOfSwitches=%d' % len(sw))
    for i, s in enumerate(sw, 1):
        out.append('SwitchNumber%03d=%d' % (i, s))
    out.append('NumberOfDivisionalCouplers=0')
    out.append('')
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--cmb', required=True)
    ap.add_argument('--spec', required=True)
    ap.add_argument('--church', default=None)
    a = ap.parse_args()
    spec = json.load(open(a.spec, encoding='utf-8'))

    if os.path.exists(a.cmb):
        stamp = datetime.datetime.now().strftime('%Y%m%d-%H%M%S')
        shutil.copy2(a.cmb, a.cmb + '.bak-' + stamp)
        sections = split_sections(read_text(a.cmb))
    else:
        if not a.church:
            sys.exit('Uj .cmb-hez kell a --church (az ODF ChurchName erteke)')
        sections = [(None, []), ('Organ', ['[Organ]', 'ChurchName=' + a.church, ''])]

    drop = set()
    new = []
    for b in spec['banks']:
        idx = ord(b['bank'].upper()) - ord('A')  # 0..3
        drop.add('SetterCrescendo%d' % idx)
        new += ['[SetterCrescendo%d]' % idx,
                'OverrideMode=%s' % ('Y' if b.get('override') else 'N'), '']
        for s, c in enumerate(step_contents(b['stages'])):
            name = 'SetterCrescendo%d_%03d' % (idx + 1, s + 1)
            drop.add(name)
            new += section_lines(name, c)

    out = []
    for name, lines in sections:
        if name in drop:
            continue
        if name == 'Organ':
            lines = [l for l in lines if not re.match(r'^\s*ODFHash\s*=', l)]
        out += lines
    while out and out[-1].strip() == '':
        out.pop()
    out += [''] + new
    with open(a.cmb, 'w', encoding='utf-8-sig', newline='\r\n') as f:
        f.write('\n'.join(out))
    print('OK:', a.cmb)


if __name__ == '__main__':
    main()
