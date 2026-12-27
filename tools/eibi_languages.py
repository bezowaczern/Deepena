"""Generate src/eibi_languages.inc from http://eibispace.de/dx/README.TXT."""
import json, re, sys, unicodedata
source = open(sys.argv[1], encoding='latin1').read().split('I) Language codes.')[-1].split('II) Country codes.')[0]
print('// EiBi language names, Eike Bierwirth. See tools/eibi_languages.py and docs/Deepena.md.')
for line in source.splitlines():
    match = re.match(r'^   ([A-Za-z0-9-]{1,5})\s+(.+)',line)
    if not match or match[1] in ('On','For'):
        continue
    code, name = match.groups()
    name = re.split(r':|\(|\[| / |,|;',name)[0].strip()
    name = unicodedata.normalize('NFKD',name).encode('ascii','ignore').decode()
    if name:
        print('  {'+json.dumps(code)+', '+json.dumps(name)+'},')
