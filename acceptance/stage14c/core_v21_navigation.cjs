// Runs the checked-in firmware payload in Chromium with read-only bench fixtures.
const assert = require('node:assert/strict');
const { spawn } = require('node:child_process');
const fs = require('node:fs');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');

const chrome = process.argv[2];
if (!chrome) throw Error('Pass the path to a Chromium executable.');
const inc = fs.readFileSync(path.resolve(__dirname, '../../firmware/include/pp/normal_browser_page.inc'), 'utf8');
const payload = inc.slice(inc.indexOf('R"PPHTML(') + 9, inc.lastIndexOf(')PPHTML"'));
const regression = `
async function verifyNavigation() {
  const check = (condition, message) => { if (!condition) throw Error(message) };
  const wait = async check => {
    for(let attempt=0;attempt<100;attempt++){
      if(check())return;
      await new Promise(resolve=>setTimeout(resolve,25));
    }
    throw Error('Timed out: '+check+'; current heading: '+document.querySelector('main h1')?.textContent);
  };
  const click = id => {
    const button = document.getElementById(id);
    button?.scrollIntoView({block:'nearest',inline:'nearest'});
    check(button?.getBoundingClientRect().width > 0 && !button.disabled, 'Unavailable '+id);
    button.click();
  };
  const title = text => document.querySelector('main h1')?.textContent===text;
  const refresh = async () => {
    await wait(()=>!polling);
    await poll('reconnect');
    await wait(()=>!polling);
  };
  await wait(()=>title('LAP RACE'));
  for(const [id, heading] of [['setupNav','What are we racing?'],['trackNav','Track Setup'],['racersNav','Racers'],['resultsNav','Results']]){
    click(id);
    await wait(()=>title(heading));
    await refresh();
    await wait(()=>title(heading));
  }
  click('history');
  await wait(()=>title('History'));
  check(document.querySelector('main').textContent.includes('History is unavailable'), 'Missing SD state');
  click('backResults');
  await wait(()=>title('Results'));
  click('settingsNav');
  await wait(()=>title('Taster presentation unavailable'));
  click('settingsDiagnostics');
  await wait(()=>title('Diagnostics'));
  click('networkNav');
  await wait(()=>title('Network'));
  for(const id of ['networkScan','networkConnect','networkReconnect','networkForget'])
    check(document.getElementById(id)?.disabled, 'Spectator can use '+id);
  await fetch('/test/owner');
  await refresh();
  await wait(()=>!document.querySelector('#networkScan')?.disabled);
  check(title('Network'), 'Network lost after refresh');
  click('networkScan');
  await wait(()=>document.querySelector('#networkScanFeedback')?.textContent.includes('Scanning'));
  await wait(()=>document.querySelector('#networkScanFeedback')?.textContent.includes('Scan unavailable'));
  check(!document.querySelector('.network-row'), 'Failed scan rendered stale rows');
  check(!document.querySelector('#networkScanFeedback').textContent.includes('6'), 'Failed scan displayed a stale count');
  click('networkScan');
  await wait(()=>document.querySelector('#networkScanFeedback')?.textContent==='1 network found.');
  check(document.querySelector('.network-row b')?.textContent==='Test "guest" <local>', 'Completed scan lost its literal SSID');
  document.querySelector('#networkPassword').focus();
  await fetch('/test/owner-lost');
  await refresh();
  await wait(()=>document.querySelector('#networkScan')?.disabled);
  check(document.querySelector('#networkConnect').disabled, 'Retained owner can change Wi-Fi');
  await fetch('/test/preferences-available');
  click('settingsNav');
  await wait(()=>title('Taster presentation'));
  const label = document.querySelector('#c1Lane1Label');
  check(label?.value==='LANE 1', 'Taster preferences disappeared');
  await refresh();
  check(document.querySelector('#c1Lane1Label')===label, 'Poll replaced the Taster form');
  click('settingsNetwork');
  await wait(()=>title('Network'));
  check(!window.navigationError, window.navigationError);
}
verifyNavigation().then(()=>fetch('/test/result',{method:'POST',body:'PASS'}),e=>fetch('/test/result',{method:'POST',body:String(e)}));
`;

const viewport = process.argv[3] || '390';
let owner = false;
let connected = false;
let preferencesAvailable = false;
let scans = 0;
let scanReads = 0;
let finish;
const result = new Promise(resolve => { finish = resolve; });
const server = http.createServer((req, res) => {
  const json = (body, status = 200) => {
    res.writeHead(status, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify(body));
  };
  switch (req.url) {
    case '/': return res.end(`<!doctype html><iframe src="/payload" style="border:0;width:${Number(viewport)}px;height:850px"></iframe>`);
    case '/payload':
      res.setHeader('Content-Type', 'text/html; charset=utf-8');
      return res.end('<script>addEventListener("error",event=>window.navigationError=event.message)</script>' + payload + '<script>' + regression + '</script>');
    case '/events':
      res.writeHead(200, { 'Content-Type': 'text/event-stream' });
      return res.write('event: heartbeat\ndata: {}\n\n');
    case '/state': return json({ lifecycle: 'READY', entries: [] });
    case '/proposal': return json({ mode: 'LAP_RACE', lapTarget: 10, proposalRevision: 1, entries: [], supportedModes: [], startable: false });
    case '/context': return json({ isMaster: owner, hasMaster: owner, ownerConnected: connected });
    case '/track/setup':
    case '/racers': return json({ proposalRevision: 1 });
    case '/history': return json({}, 503);
    case '/taster/preferences': return preferencesAvailable ? json({ lane1Label: 'LANE 1' }) : json({}, 503);
    case '/network/scan':
      if(!owner||!connected) return json({ accepted: false }, 403);
      scans++;
      scanReads = 0;
      return json({ accepted: true }, 202);
    case '/network/status': {
      let scan = {};
      if(scans) {
        scanReads++;
        if(scanReads===1) scan = { state: 'QUEUED', count: -2, networks: [] };
        else if(scanReads===2) scan = { state: 'RUNNING', count: -2, lastResult: -1, networks: [] };
        else if(scans===1) scan = { state: 'UNAVAILABLE', count: 6, networks: [{ ssid: 'stale' }] };
        else scan = { state: 'COMPLETE', count: 1, networks: [{ ssid: 'Test "guest" <local>', rssi: -50, secure: true }] };
      }
      return json({ ap: { started: true }, sta: { configured: true }, scan });
    }
    case '/test/owner': owner = connected = true; return json({});
    case '/test/owner-lost': connected = false; return json({});
    case '/test/preferences-available': preferencesAvailable = true; return json({});
    case '/test/result': {
      let body = '';
      req.on('data', data => { body += data; });
      req.on('end', () => { res.end(); finish(body); });
      return;
    }
    default: return json({});
  }
});

(async () => {
  await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
  const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'pp-v21-chromium-'));
  const browser = spawn(chrome, ['--headless', '--disable-gpu', '--no-first-run', '--disable-background-networking',
    '--user-data-dir=' + profile, '--window-size=1350,950', 'http://127.0.0.1:' + server.address().port],
    { windowsHide: true, stdio: 'ignore' });
  browser.once('error', error => finish(String(error)));
  const timeout = setTimeout(() => finish('Browser verification timed out'), 18000);
  try {
    assert.equal(await result, 'PASS');
    console.log(`Embedded V21 navigation PASS (${viewport}px)`);
  } finally {
    clearTimeout(timeout);
    browser.kill();
    server.closeAllConnections();
    server.close();
  }
})().catch(error => { console.error(error); process.exitCode = 1; });
