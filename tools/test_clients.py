"""Offline XDR integration. Usage: python3 tools/test_clients.py GTK_ROOT FM_ROOT [capture]
Requires GLib, pkg-config, Node, C/C++ and FM's @barteqcz/rdsparser.
Runs upstream parsers from trusted local checkouts, with no GUI or transmitter lookup.
"""
from pathlib import Path
import tempfile,subprocess as sp,sys,shlex
gtk,fm=map(Path,sys.argv[1:3])
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    sp.run(['c++','-std=c++11','-fsanitize=address,undefined','tools/test_xdr.cpp','-o',root/'frames'],check=True)
    data=sp.check_output([root/'frames'])
    captures=[data]+[Path(f).read_bytes() for f in sys.argv[3:]]
    tuner=(gtk/'src/tuner.c').read_text()
    parser=tuner[tuner.index('static gboolean\ntuner_parse('):tuner.index('static void\ntuner_restart(')]
    (root/'parse.c').write_text(r'''
#include <glib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
typedef struct {gfloat value;gboolean stereo;} tuner_signal_t;
typedef void tuner_scan_t;
#define tuner_scan_parse(x) NULL
static int ready,freq,pi,groups,stereo;
static void capture(const char *event,gpointer data){
  if(!strcmp(event,"tuner_ready")) ready=1;
  if(!strcmp(event,"tuner_freq")) freq=GPOINTER_TO_INT(data);
  if(!strcmp(event,"tuner_pi")) pi=GPOINTER_TO_UINT(data)&65535;
  if(!strcmp(event,"tuner_signal")){
    tuner_signal_t *s=data;
    stereo=s->stereo;
    g_free(data);
  }
  if(!strcmp(event,"tuner_rds_legacy")||!strcmp(event,"tuner_rds_new")){
    groups++;g_free(data);
  }
}
#define g_idle_add_full(priority,fn,data,notify) capture(#fn,data)
'''+'\n'.join(l for l in (gtk/'src/tuner.h').read_text().splitlines() if l.startswith('#define SIGNAL_'))+'\n'+parser+r'''
int main(){
  char line[512];
  while(fgets(line,sizeof line,stdin)){
    line[strcspn(line,"\r\n")]=0;
    if(line[0])assert(tuner_parse(line[0],line+1));
  }
  printf("XDR-GTK ready=%d %d kHz PI=%04X groups=%d stereo=%d\n",ready,freq,pi,groups,stereo);
  assert(ready && freq==88000 && pi==0x34dd && groups && stereo==SIGNAL_STEREO);
}
''')
    flags=shlex.split(sp.check_output(['pkg-config','--cflags','--libs','glib-2.0'],text=True))
    sp.run(['cc',root/'parse.c','-o',root/'gtk',*flags],check=True)
    for payload in captures:
        sp.run([root/'gtk'],input=payload,check=True)
        sp.run(['node','-e',r'''
const fs=require('fs'),assert=require('node:assert/strict');
const load=require('module').createRequire(process.argv[1]);
for(const [file,exports] of Object.entries({
  './server_config':{serverConfig:{webserver:{rdsTimeout:0},xdrd:{wirelessConnection:true}}},
  './tx_search':{fetchTx:async()=>null}
})) require.cache[load.resolve(file)]={loaded:true,exports};
const {handleData,dataToSend:s}=load('./datahandler');
const ws={clients:[]};
for(const line of fs.readFileSync(0,'utf8').split(/\r?\n/))if(line)handleData(ws,line,ws);
console.log('FM-DX',s.freq,s.pi,s.st,s.sig,s.ps);
assert.equal(s.freq,'88.000');assert.equal(s.pi,'34DD');assert.equal(s.st,true);
assert(Number.isFinite(s.sig)&&s.rds);
process.exit(0);
''',str((fm/'server/index.js').resolve())],input=payload,check=True)
