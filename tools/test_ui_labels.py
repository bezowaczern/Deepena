"""Measure labels with the exact advance values used by the DP-666 renderer."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]/'src'
font=(root/'smooth_fonts.h').read_text().split('bodyGlyph[] = {')[1].split('};')[0]
advance=[int(x) for x in re.findall(r'\{\d+,\d+,\d+,(\d+),',font)]
def width(label):
    return sum(advance[ord(c)-32] for c in label)
source=(root/'console_impl.h').read_text()
labels=source.split('static String label(int i) {')[1].split('static String updateError')[0]
pairs=re.findall(r'\btr\("([^"]+)","([^"]+)"\)',labels)
assert len(pairs)>45
for en,pl in pairs:
    for s in (en,pl):
        assert width(s)<=152,(s,width(s))
for s in ('EMISJA','PASMO','SPOTY','FILTR','Dostrój','Powrót','Zakres','Skanuj'):
    assert width(s)<=68,(s,width(s))
for s in ('23:59:59 UTC','23:59:59 LOC','Auto (311 kHz)','9+90  100 dBuV'):
    assert width(s)<=120,(s,width(s))
for c in 'ąćęłńóśźżĄĆĘŁŃÓŚŹŻ':
    assert width(c)>0
print(len(pairs),'pairs of labels, home controls and Polish glyphs OK')
