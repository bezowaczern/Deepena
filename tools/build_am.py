"""Generate the standalone CC BY-SA station directory from two public pages."""
from html.parser import HTMLParser
import json
from pathlib import Path
import re
import sys
import urllib.request

PAGES = ['List_of_longwave_radio_broadcasters', 'List_of_European_medium_wave_transmitters']


class Active(HTMLParser):
    """Expand vertical spans from the first (active stations) table only."""
    def __init__(self):
        super().__init__()
        self.rows, self.pending = [], {}
        self.table = self.finished = self.skip = False
        self.cell = None

    def handle_starttag(self, tag, attrs):
        at = dict(attrs)
        if self.finished:
            return
        if tag == 'table' and 'wikitable' in at.get('class', ''):
            self.table = True
        if not self.table:
            return
        if tag == 'tr':
            self.row = {}
            for i, (n, v) in list(self.pending.items()):
                self.row[i] = v
                if n == 1:
                    del self.pending[i]
                else:
                    self.pending[i] = n-1, v
        if tag in ('td', 'th'):
            self.cell = ''
            self.span = int(at.get('rowspan', 1))
        if tag in ('sup', 'style'):
            self.skip = True
        if tag == 'br' and self.cell is not None:
            self.cell += ' / '

    def handle_data(self, data):
        if self.cell is not None and not self.skip:
            self.cell += data

    def handle_endtag(self, tag):
        if not self.table:
            return
        if tag in ('sup', 'style'):
            self.skip = False
        if tag in ('td', 'th') and self.cell is not None:
            i = 0
            while i in self.row:
                i += 1
            v = ' '.join(self.cell.split())
            self.row[i] = v
            if self.span > 1:
                self.pending[i] = self.span-1, v
            self.cell = None
        if tag == 'tr':
            self.rows.append([self.row[i] for i in sorted(self.row)])
        if tag == 'table':
            self.finished, self.table = True, False


def main():
    rows = set()
    links = []
    for i, page in enumerate(PAGES):
        url = 'https://en.wikipedia.org/wiki/' + page
        if len(sys.argv) == 3:
            raw = Path(sys.argv[i+1]).read_text()
        else:
            req = urllib.request.Request(url, headers={'User-Agent':'DeepenaAM/2.0.0 (https://github.com/bezowaczern/Deepena)'})
            with urllib.request.urlopen(req, timeout=30) as f:
                raw = f.read().decode()
        revision = re.search(r'oldid=(\d+)', raw).group(1)
        links.append(url + '?oldid=' + revision)
        parser = Active()
        parser.feed(raw)
        assert 'Programme' in parser.rows[0] if i else 'Station' in parser.rows[0][1]
        for r in parser.rows[1:]:
            if len(r) < 5 or not r[0].isdigit():
                continue
            k = int(r[0])
            name, site, lang = (r[4], r[1], '') if i else (r[1], r[4]+', '+r[3], r[2])
            if name and 140 <= k <= 1799:
                rows.add((k, name, site, lang))
    assert len(rows)>200 and any(k==225 and 'Solec' in site for k,_,site,_ in rows)
    out = ['// Wikipedia contributors, active tables, selected fields, CC BY-SA 4.0.',
           '// https://creativecommons.org/licenses/by-sa/4.0/'] + ['// '+link for link in links]
    for row in sorted(rows):
        out.append('  {'+', '.join(json.dumps(x, ensure_ascii=False) for x in row)+'},')
    Path('src/am_stations.inc').write_text('\n'.join(out)+'\n')
    Path('docs/AM-LICENSE.txt').write_text('Wikipedia contributors. Adapted active transmitter tables (selection, formatting, sorting).\n' +
        '\n'.join(links)+'\nCC BY-SA 4.0 https://creativecommons.org/licenses/by-sa/4.0/\n')
    print(len(rows), 'entries')


if __name__ == '__main__':
    main()
