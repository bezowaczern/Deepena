// Exercise the embedded JS directly, with no external packages.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const vm = require('node:vm');
const html = fs.readFileSync('src/control_page.h','utf8');
const elements = {};
for(const [,id] of html.matchAll(/id="(\w+)"/g)) {
  elements[id] = {dataset:{},style:{},replaceChildren(...list){this.children=list},
    focus(){this.focused=true},select(){this.selected=true},
    setAttribute(k,v){this[k]=v}};
}
const state = {hz:14074000,band:5,shortcuts:[[7074,'40 m']],bands:[[5,'SW'],[1,'FM']],mode:'USB',
  modes:[[0,'AM'],[1,'USB']],widths:['1.5','2.1','2.7'],width:2,
  ptyRegion:0,volume:-4,mute:0,vfo:0,signal:250,step:'100 Hz',steps:['Auto','10 Hz','100 Hz'],stepIndex:2,iqCan:1,water:0,station:'<test>',detail:'CQ',token:'abc'};
let last, poll, status=200;
const context = {TextEncoder,TextDecoder,confirm:()=>true,prompt:()=>"Test",AbortController, URLSearchParams, setTimeout, clearTimeout,
  setInterval:cb=>poll=cb, Option:function(name,value){return {name,value}},
  document:{createElement:()=>({style:{},replaceChildren(...list){this.children=list}}),getElementById:id=>elements[id], querySelectorAll:()=>Object.values(elements)},
  fetch:async(path,opts)=>{
    last={path,opts};
    return {ok:status===200,status,json:async()=>state};
  }};
const tick=()=>new Promise(resolve=>setImmediate(resolve));
(async()=>{
  vm.runInNewContext(html.split('<script>')[1].split('</script>')[0],context);
  await tick();
  assert.equal(elements.memoryPanel.hidden,false);
  for(const name of ['Digital','Broadcast','System','Memory']){
    elements['go'+name].onclick();
    for(const id of ['memory','digital','broadcast','system'])
      assert.equal(elements[id+'Panel'].hidden,id!==name.toLowerCase());
    assert.equal(elements['go'+name]['aria-pressed'],'true');
  }
  assert.ok(html.indexOf('id="guideUpdate"')<html.indexOf('<details id="guide"'));
  Object.assign(state,{batteryMv:3812,batteryPct:53,batteryStale:1,batteryAge:30});
  context.display(state);
  assert.match(elements.battery.textContent,/^~53% · 3.81 V .*30 s temu/);
  Object.assign(state,{batteryStale:0,batteryRising:1,batteryAge:1});
  context.display(state);
  assert.match(elements.battery.textContent,/^53% .*napięcie rośnie/);
  context.display({...state,mode:'RTTY',decoded:['','CQ','SQ5NO'],iqStats:'680 S/s'});
  assert.equal(elements.toneText.textContent,'CQ\nSQ5NO');
  assert.equal(elements.toneStats.textContent,'680 S/s');
  context.display(state);
  assert(elements.tonePanel.hidden);
  context.display({...state,mode:'WFM',nr:2});
  assert.equal(elements.nr.disabled,true);
  for(const mode of ['USB','LSB','NFM','CW','FT8','PSK31','RTTY','FM']) {
    context.display({...state,mode,nr:9});
    assert.equal(elements.nr.disabled,false);assert.equal(elements.nr.value,9);assert.equal(elements.nr.children.length,10);
  }
  elements.guideLang.value='PL';
  context.display({...state,hz:7100750});
  elements.guideDial.onclick();
  assert.equal(elements.guideFreq.value,'7101');
  assert.equal(elements.guideLang.value,'PL');
  context.display({...state,hz:97000000});
  assert.equal(elements.guideDial.disabled,true);
  elements.guideDial.onclick();
  assert.equal(elements.guideFreq.value,'7101');
  context.display(state);
  const oldFetch=context.fetch;
  let updates=0,loads=0;
  context.fetch=async(path,opts)=>{
    if(path==='/api/schedule'){
      assert.equal(opts.method,'POST');
      assert.equal(opts.body.get('token'),'abc');
      updates++;
      const chunks=['2\n8','5\n100\nO','K\n'];
      return {ok:true,body:{getReader:()=>({read:async()=>chunks.length?
        {done:false,value:new TextEncoder().encode(chunks.shift())}:{done:true}})}};
    }
    if(path==='/api/eibi'){loads++;return {ok:false,status:404}}
    if(path==='/api/languages'||path==='/api/am')return {ok:true,text:async()=>''};
    return oldFetch(path,opts);
  };
  await elements.guideUpdate.onclick();await tick();
  assert.equal(updates,1);assert.equal(loads,1);
  assert.match(elements.guideProgress.textContent,/Zapisano/);
  context.fetch=oldFetch;
  assert.equal(last.path,'/api/state');
  assert.equal(elements.dial.textContent,'14.07400');
  assert.equal(elements.station.textContent,'<test>');
  assert.equal(elements.ptyRegion.disabled,false);
  assert.equal(elements.ptyRegion.value,0);
  assert.equal(elements.width.value,2);
  assert.equal(elements.mode.value,1);
  for(const [id,action,value] of [['up','move',1],['down','move',-1],['mute','mute',1],['step','step',0],['stepList','stepSet',1],['iqWater','iqWater',1],['iqWidth','iqWidth',4],['vfo','vfo',0],['volume','volume',-6],['nr','nr',9],['band','band',1],['mode','mode',0],['width','width',1],['tune','tune',144174],['shortcut','tune',7074]]) {
    if(id==='tune'){elements.khz.value=value;elements.tune.onsubmit({preventDefault(){}})}
    else if(elements[id].onclick)elements[id].onclick();
    else elements[id].onchange({target:{value}});
    await tick();
    assert.equal(last.path,'/api/control');
    assert.equal(last.opts.method,'POST');
    assert.deepEqual(Object.fromEntries(last.opts.body),{action,value:String(value),token:'abc'});
  }
  assert(!elements.rfWater && !elements.rfSpan);
  const key=(key,extra={})=>context.document.onkeydown({key,target:{tagName:'BODY'},preventDefault(){},...extra});
  for(const [k,action,value] of [['ArrowLeft','move',-1],['ArrowRight','move',1],['ArrowUp','volume',-3],
    ['ArrowDown','volume',-5],['s','step',0],['m','mute',1],['v','vfo',0]]) {
    key(k);await tick();
    assert.deepEqual(Object.fromEntries(last.opts.body),{action,value:String(value),token:'abc'});
  }
  key('f');assert.equal(elements.khz.selected,true);
  for(const [k,id] of [['b','band'],['d','mode'],['w','width']]) {
    key(k);assert.equal(elements[id].focused,true);
  }
  key('?');assert.equal(elements.keys.open,true);assert.equal(elements.systemPanel.hidden,false);
  const old=last;
  for(const extra of [{target:{tagName:'INPUT'}},{target:{tagName:'SELECT'}},{target:{isContentEditable:true}},
    {ctrlKey:true},{metaKey:true},{altKey:true},{isComposing:true},{repeat:true}])key('m',extra);
  assert.equal(last,old);
  status=409;
  await elements.down.onclick();
  assert.ok(elements.notice.textContent.length);
  status=200;
  assert.equal(elements.rds.hidden,true);
  Object.assign(state,{mode:'FM',modes:[],busy:1,pi:'00AF',sync:1,total:42,
    ptyRegion:0,pty:'Pop Music',ptyCode:10,ptyn:'Hits',ptyShort:'Pop',af:[9950,10120],
    widths:['Auto (114)','28','32'],width:0,flags:'Stereo TP RT+',referenceKHz:75,peakKHz:62.5,
    rtPlus:'<artist>',ct:'14:30 UTC',programmePin:'15 10:30',aid:'4BD7',longPs:'Radio',
    groups:Array.from({length:32},(_,i)=>i===31?42:0)});
  poll();await tick();
  assert.equal(elements.pi.textContent,'PI 00AF');
  assert.equal(elements.rds.hidden,false);
  assert.equal(elements.ptyShort.textContent,'Pop');
  assert.equal(elements.pty.textContent,'PTY 10 · Pop Music / Hits');
  assert.equal(elements.width.children[0].name,'Auto (114)');
  const meta=()=>Object.fromEntries(elements.meta.children.map(c=>[c.children[0].textContent,c.children[1]]));
  assert.equal(meta()['RT+'],'<artist>');
  assert.equal(meta()['Dewiacja / odniesienie'],'62.5 / 75 kHz');
  assert.equal(meta().CT,'14:30 UTC');
  key('r');assert.equal(elements.rds.open,true);assert.equal(elements.broadcastPanel.hidden,false);
  key(']');assert.equal(elements.afPage.hidden,false);
  assert.deepEqual(elements.af.children.map(c=>c.textContent),['99.50','101.20']);
  key(']');assert.equal(elements.mpxPage.hidden,false);
  assert.equal(elements.groups.hidden,true);
  state.mpx=Array(151).fill(10);
  poll();await tick();
  assert.match(last.path,/mpx=1/);
  assert.match(elements.mpxBars.d,/M182 170V/);
  delete state.mpx;
  poll();await tick();
  for(let i=3;i<=6;i++) {
    key(']');assert.equal(elements.groups.children.length,8);
    assert.equal(elements.groups.children[0].textContent.trim(),(((i-3)*4)+'A').padEnd(4)+'0');
  }
  poll();await tick();key('ArrowUp');assert.equal(last.path,'/api/state');
  assert.equal(elements.ptyRegion.disabled,true);
  assert.equal(elements.groups.children[7].textContent,'15B 42');
  assert.equal(elements.up.disabled,true);
  await elements.up.onclick();
  assert.equal(last.path,'/api/state');
  state.busy=0;
  poll();await tick();
  assert.equal(elements.mode.disabled,true);
  assert.equal(elements.up.disabled,false);
  assert.equal(elements.ptyRegion.disabled,false);
  key(']');assert.equal(elements.overview.hidden,false);
  key('[');assert.equal(elements.page6['aria-pressed'],'true');
  elements.page1.onclick();
  state.ptyRegion=1;
  state.call='KXXX';state.peakKHz=null;
  state.af=[];
  await elements.ptyRegion.onchange({target:{value:'1'}});
  assert.deepEqual(Object.fromEntries(last.opts.body),{action:'ptyRegion',value:'1',token:'abc'});
  assert.equal(elements.af.children.length,0);
  elements.page0.onclick();
  assert.equal(meta()['Znak stacji'],'KXXX');
  assert.equal(meta()['Dewiacja / odniesienie'],'— / 75 kHz');
  delete state.groups;
  poll();await tick();
  assert.equal(elements.rds.hidden,true);
  assert.equal(elements.rds.open,false);
  assert.equal(elements.ptyRegion.value,1);
  Object.assign(state,{memRev:3,stations:[[3,'3 FM 98.10000 ABC','ABC']],utc:'18:20:00',local:'19:20:00',zone:4,dst:1,clockSource:'RDS'});
  poll();await tick();
  assert.equal(elements.clock.textContent,'18:20:00 UTC · 19:20:00 LOC');
  assert.equal(elements.memSelect.value,3);
  assert.equal(elements.memCount.textContent,'1 / 99');
  delete state.stations;
  poll();await tick();
  assert.equal(last.path,'/api/state?rev=3');
  assert.equal(elements.memSelect.value,3);
  elements.memName.value='SQ5NO';
  for(const action of ['memTune','memReplace','memName','memDelete','memAdd']) {
    await elements[action==='memName'?'memNameBtn':action].onclick();
    const body=Object.fromEntries(last.opts.body);
    assert.equal(body.action,action);
    assert.equal(body.rev,'3');
    assert.equal(body.value,action==='memAdd'?'0':'3');
    if(action==='memName')assert.equal(body.name,'Test');
  }
  for(const action of ['zone','dst','localCT']) {
    await elements[action].onchange({target:{value:'1'}});
    assert.equal(last.opts.body.get('action'),action);
  }
  elements.pass1.value='test-only-credential';
  elements.pass2.value='different';
  const before=last;
  await elements.passForm.onsubmit({preventDefault(){}});
  assert.equal(last,before);
  elements.pass2.value=elements.pass1.value;
  await elements.passForm.onsubmit({preventDefault(){}});
  assert.equal(last.path,'/api/control');
  assert.equal(last.opts.body.get('action'),'password');
  assert.equal(elements.pass1.value,'');
  assert.equal(elements.pass2.value,'');
  status=503;
  poll();await tick();
  assert.equal(elements.up.disabled,true);
  Object.assign(state,{ftRev:1,rxGrid:'KO02',rxCall:'',reporter:0,spots:[['CQ TEST AA00','-14 dB','TEST',1,14075000,10,20,'TEST']]});
  elements.map.clientWidth=400;elements.map.clientHeight=320;
  elements.digital.open=true;
  context.ftPanel(state);
  assert.equal(elements.map.children,undefined);
  elements.world.open=true;elements.world.ontoggle();
  assert.ok(elements.map.children.some(x=>x.src?.startsWith('https://tile.openstreetmap.org/')));
  assert.ok(elements.map.children.some(x=>x.textContent==='TEST'));
  assert.equal(elements.spots.children[0].children[0].className,'kind1');
  assert.equal(elements.reporter.checked,false);
  const view=elements.map;
  view.getBoundingClientRect=()=>({left:0,top:0,width:400,height:320});
  view.setPointerCapture=()=>{};
  view.style.setProperty=()=>{};
  view.style.removeProperty=()=>{};
  const pos=()=>vm.runInNewContext('[cx,cy,zoom]',context);
  view.onwheel({clientX:300,clientY:160,deltaY:-1,timeStamp:300,preventDefault(){}});
  assert.equal(pos()[2],2);
  assert.equal(pos()[0],.5+100/1024);
  view.onpointerdown({target:view,button:0,pointerId:1,clientX:200,clientY:160});
  view.onpointerup({type:'pointerup',pointerId:1,clientX:300,clientY:160});
  assert.equal(pos()[0],.5);
  context.ftPanel({...state,rxPos:[50,20],rxGrid:'JO90',ftRev:2,spots:[]});
  assert.equal(elements.spots.children.length,0);
  assert.ok(!view.children.some(x=>x.textContent==='TEST'));
  elements.myGrid.onclick();
  assert.equal(pos()[0],200/360);
  assert.equal(elements.rxGrid.value,'JO90');
  console.log('Control panel tests passed');
})().catch(err=>{console.error(err);process.exitCode=1});
