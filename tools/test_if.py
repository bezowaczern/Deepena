"""Check the quantized coefficients used by the tuner at its nominal IF rate."""
from pathlib import Path
import math,re
src=(Path(__file__).resolve().parents[1]/'src/TEF668X.cpp').read_text()
widths=list(map(int,re.search(r'amWidths\[.*?\] = \{([^}]+)',src)[1].split(',')))
taps=re.findall(r'\{([^{}]+)\}',src.split('amTaps[AM_FILTERS+2][8] = {')[1].split('};')[0])
assert len(widths)==len(taps)==16
assert sorted(widths[:14])==[18,20,24,30,35,40,47,51,60,70,80,100,120,170]
for slot,width in [(12,100),(15,125),(16,150)]:
    assert widths[slot-1]==width
    a=list(map(int,taps[slot-1].split(',')))
    assert len(a)==8
    gain=sum(v*math.cos(2*math.pi*width*50*(i-7.5)/20300) for i,v in enumerate(a))/sum(a)
    db=20*math.log10(abs(gain))
    assert -3.2<db<-2.8
    print(f'{width/10:g} kHz: {db:.2f} dB at +/-{width*50} Hz')
