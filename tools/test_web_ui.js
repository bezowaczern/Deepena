// Run from the project root with playwright-core and an installed Chromium browser.
// All routes, including map requests, are intercepted locally.
const {chromium}=require('playwright-core'),fs=require('fs'),assert=require('node:assert/strict');
const md5=s=>require('crypto').createHash('md5').update(s).digest('hex');
const read=(file,tag='HTML')=>fs.readFileSync('src/'+file+'.h','utf8').split('R"'+tag+'(')[1].split(')'+tag+'"')[0];
const state={hz:14074000,band:5,shortcuts:[[7074,'40 m']],bands:[[5,'SW'],[1,'FM']],mode:'USB',
  modes:[[0,'AM'],[1,'USB']],widths:['1.5','2.1','2.7'],width:2,localCT:1,dst:3,
  utc:'12:00:00',local:'13:00:00',ptyRegion:0,volume:-4,mute:0,vfo:0,signal:250,step:'100 Hz',
  station:'<test>',detail:'CQ',token:'abc',stations:[[1,'1  SW  14.07400  USB  DEEPENA', 'DEEPENA']]};
(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM,headless:true});
  try {
    for(const saved of [null,'pl','en']){
      const lang=saved||'en';
      const page=await browser.newPage();
      const errors=[];
      page.on('pageerror',e=>errors.push(String(e)));
      let logged=false;
      if(saved)await page.context().addCookies([{url:'http://receiver.test',name:'dpLang',value:lang}]);
      await page.route('**/*',route=>{
        const req=route.request(),url=new URL(req.url());
        if(url.hostname!=='receiver.test')return route.abort();
        if(url.pathname==='/digest.js')return route.fulfill({contentType:'application/javascript',body:read('browser_md5','JS')});
        if(url.pathname==='/challenge')return route.fulfill({status:401,headers:{'WWW-Authenticate':'Digest realm="Deepena", qop="auth", nonce="123abc", opaque="789def"'}});
        if(url.pathname==='/session'){
          const h=req.headers().authorization,cn=/cnonce="([^"]+)"/.exec(h)[1];
          const response=md5(md5('deepena:Deepena:01234567')+':123abc:00000001:'+cn+':auth:'+md5('POST:/session'));
          logged=h.includes('response="'+response+'"')&&!req.postData();
          return route.fulfill({status:logged?200:403,body:''});
        }
        if(url.pathname==='/api/iq'){
          const body=new URLSearchParams(req.postData());
          assert.equal(req.method(),'POST');
          assert.equal(body.get('token'),state.token);
          if(body.get('fast')==='1')return route.fulfill({status:502,body:'FA81 marker'});
          return route.fulfill({headers:{'X-IQ':'V205 / 2000 S/s'},body:'dial_hz,t_us,amplitude_u16,phase_u16,i_est,q_est\n'+'14074000,0,10,0,10,0\n'.repeat(256)});
        }
        if(url.pathname==='/api/state')return route.fulfill({json:state});
        if(url.pathname!=='/')return route.fulfill({status:404});
        return route.fulfill({contentType:'text/html; charset=utf-8',body:read(logged?(lang==='pl'?'control_page':'control_en'):'login_page')});
      });
      page.setDefaultTimeout(5000);
      await page.setViewportSize({width:320,height:680});
      await page.goto('http://receiver.test/');
      assert.equal(await page.locator('html').getAttribute('lang'),lang);
      assert.equal(await page.locator('#submit').textContent(),lang==='en'?'Sign in →':'Zaloguj się →');
      assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
      if(process.env.PREVIEW) {
        await page.setViewportSize({width:800,height:720});
        await page.screenshot({path:process.env.PREVIEW+'-'+lang+'.png',fullPage:true});
      }
      await page.fill('#secret','wrong');
      await page.click('#submit');
      await page.waitForFunction(()=>!document.querySelector('#submit').disabled);
      assert(!logged);
      await page.fill('#secret','01234567');
      await page.click('#submit');
      await page.waitForSelector('#dial');
      await page.waitForFunction(()=>document.querySelector('#dial').textContent==='14.07400');
      assert(logged);
      for(const width of [320,375,540,768,1280]){
        await page.setViewportSize({width,height:800});
        for(const section of ['Memory','Broadcast','Digital','System']){
          await page.click('#go'+section);
          const issues=await page.evaluate(()=>{
            document.querySelectorAll('details').forEach(el=>el.open=true);
            const issues=[...document.querySelectorAll('button,label,summary,header,section,select')].filter(el=>el.clientWidth&&el.scrollWidth>el.clientWidth+1).map(el=>el.id||el.tagName+el.innerText.slice(0,20)+el.scrollWidth+'-'+el.clientWidth);
            if(document.documentElement.scrollWidth>innerWidth)issues.push('body');
            return issues;
          });
          assert.deepEqual(issues,[],lang+' '+width+' '+section+' '+issues.join(','));
        }
      }
      await page.click('#goDigital');
      await page.click('#iqBase');
      await page.waitForSelector('#iqFile');
      assert.equal(await page.textContent('#iqLog'),'V205 / 2000 S/s');
      assert((await page.getAttribute('#iqFile','href')).startsWith('blob:'));
      await page.click('#iqFast');
      await page.waitForFunction(()=>document.querySelector('#iqLog').textContent.includes('FA81 marker'));
      assert(await page.isHidden('#iqFile'));
      assert.deepEqual(errors,[]);
      console.log(saved||'default (en)','login + 20 layouts OK');
      await page.close();
    }
  }finally{await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
