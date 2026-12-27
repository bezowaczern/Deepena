// Run the embedded client without a browser or a connected receiver.
const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const source = fs.readFileSync('src/deepena.cpp', 'utf8').split('<script>')[1].split('</script>')[0];
const elements = { p:{}, output:{}, statusline:{} };
let next, online = true, requests = 0;
const context = {
  document: { getElementById: name => elements[name] },
  fetch: async path => {
    assert.equal(path, '/debug/report');
    requests++;
    return {ok:online, text:async () => 'Deepena test'};
  },
  setTimeout: fn => {next = fn;}
};
(async () => {
  await vm.runInNewContext(source, context);
  assert.equal(elements.output.textContent, 'Deepena test');
  elements.p.onclick();
  await next();
  assert.equal(requests, 1);
  elements.p.onclick();
  online = false;
  await next();
  assert.match(elements.statusline.textContent, /Offline/);
  online = true;
  await next();
  assert.match(elements.statusline.textContent, /Updated/);
  console.log('Dashboard tests passed');
})().catch(err => {console.error(err); process.exitCode = 1});
