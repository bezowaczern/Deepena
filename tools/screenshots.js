// Render the actual embedded pages with local examples. No radio or external assets.
const {chromium}=require('playwright-core'),fs=require('fs');
const html=name=>fs.readFileSync('src/'+name+'.h','utf8').split('R"HTML(')[1].split(')HTML"')[0];
const common={hz:98700000,mode:'FM',band:1,step:'50 kHz',shortcuts:[[7074,'40 m']],bands:[[5,'SW'],[1,'FM/OIRT']],
  modes:[],widths:['Auto (133 kHz)'],width:0,volume:-4,signal:495,nr:0,localCT:0,dst:1,zone:4,
  utc:'18:42:15',local:'19:42:15',clockSource:'RDS',batteryMv:3910,batteryPct:76,batteryAge:8,
  station:'RADIO 98',detail:'Evening Jazz  •  Live from Warsaw',pi:'3ABC',ptyRegion:0,pty:'Jazz Music',ptyShort:'Jazz',ptyCode:24,
  total:824,groups:Array(32).fill(0),sync:true,af:[9430,10120],longPs:'Radio 98 Warsaw',flags:'Stereo TP RT+',ct:'18:42 UTC',peakKHz:67.2,referenceKHz:75,
  stations:[[0,'1  FM  98.70000  RADIO 98','RADIO 98'],[1,'2  SW  14.07400  FT8  20 m','20 m'],[2,'3  SW  7.10000  LSB  40 m','40 m']]};
const ft={...common,hz:14074000,mode:'FT8',band:5,step:'100 Hz',groups:null,signal:215,modes:[[9,'FT8']],widths:['3.0'],
  ftRev:1,ftStatus:'FT8 · 1560 S/s',station:'CQ DL1ABC JO62',detail:'18:42:15   −12 dB   +0.2 s   1240 Hz',spots:[
  ['OK1ABC SP1XYZ RR73','18:41:45   −7 dB   +0.1 s   680 Hz','Poland',2,14074000],
  ['SP1XYZ OK1ABC 73','18:42:00   +3 dB   −0.1 s   680 Hz','Czech Republic',3,14074000],
  ['CQ DL1ABC JO62','18:42:15   −12 dB   +0.2 s   1240 Hz','Germany',1,14074000]]};
(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM});
  try {
    for(const name of ['login','radio','rds','ft8']){
      const page=await browser.newPage({viewport:{width:760,height:700}});
      await page.route('**/*',route=>{
        const url=new URL(route.request().url());
        if(url.hostname!=='radio.test')return route.abort();
        if(url.pathname==='/digest.js')return route.fulfill({contentType:'application/javascript',body:fs.readFileSync('src/browser_md5.h','utf8').split('R"JS(')[1].split(')JS"')[0]});
        if(url.pathname==='/api/state')return route.fulfill({json:name==='ft8'?ft:common});
        return route.fulfill({contentType:'text/html; charset=utf-8',body:html(name==='login'?'login_page':'control_en')});
      });
      await page.goto('http://radio.test/');
      if(name!=='login')await page.waitForFunction(()=>document.querySelector('#status').textContent==='Connected',null,{timeout:3500});
      if(name==='rds')await page.click('#goBroadcast');
      const path='docs/screens/'+name+'.png';
      if(name==='rds'||name==='ft8')await page.locator(name==='rds'?'#rds':'#digitalPanel').screenshot({path});
      else await page.screenshot({path,fullPage:true});
      await page.close();
    }
  }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
