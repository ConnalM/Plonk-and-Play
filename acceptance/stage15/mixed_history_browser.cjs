// Compile the actual pure Browser serializers without ESP HTTP/Arduino headers.
const fs=require('node:fs'),assert=require('node:assert/strict'),cp=require('node:child_process');
const {chromium}=require('playwright');
const source=fs.readFileSync('firmware/include/pp/browser_interface.h','utf8');
function method(start){
 const i=source.indexOf('  static '+start),j=source.indexOf('\n  }',i);
 assert(i>=0&&j>i,start);
 return source.slice(i,j+4);
}
const code=`
#define PP_MIXED_BROWSER_TEST
#include "run_history_test.cpp"
#include "pp/run_history_view.h"
#include <cstdarg>
struct Browser {
${['bool appendJson(','bool appendJsonString(','const char* setupMode(','const char* finishBehaviour(',
   'Time finishDurationUs(','bool serializeResults(','bool serializeDetails(','bool serializeHistory('].map(method).join('\n')}
};
int main(){
 WritableStore storage;
 seedHistory(storage);
 {
  SlotHistoryStore slots(storage);
  uint8_t b[512]; size_t n=0; uint32_t seq=0;
  assert(slots.loadSequence(2,b,sizeof b,n,seq));
  b[4]=2; reseal(b,n);
  assert(slots.append(b,n,seq) && seq==6);
  b[4]=1;
  assert(slots.append(b,n,seq) && seq==7);
 }
 SlotHistoryStore slots(storage);
 VersionedHistoryStore store(slots);
 const unsigned before=storage.writes;
 char json[16384]; size_t n=0;
 assert(Browser::serializeHistory(&store,json,sizeof json,n));
 puts(json);
 RunHistoryView run;
 for(unsigned i=1;i<=8;++i) {
   const bool ok=run.load(&store,i);
   assert(ok==(i>=2 && i<=5));
   if(ok) puts(run.json);
   else assert(!run.size);
 }
 RaceEngineModule::CompletedRaceResult lap{};
 uint32_t seq=0;
 assert(store.loadSequence(1,reinterpret_cast<uint8_t*>(&lap),sizeof lap,n,seq) && seq==1);
 assert(Browser::serializeResults(lap,json,sizeof json,n)); puts(json);
 assert(Browser::serializeDetails(lap,json,sizeof json,n)); puts(json);
 RaceEngineModule::clearResult(lap);
 assert(storage.writes==before);
}`;
const dir=fs.mkdtempSync(require('node:os').tmpdir()+'/mixed-history-');
let data;
try{
 cp.execFileSync('g++',['-std=c++17','-Wall','-Wextra','-Werror','-Wformat-security','-Wno-misleading-indentation',
  '-Ifirmware/include','-Iacceptance/stage15','-x','c++','-','-o',dir+'/fixture'],{input:code,stdio:['pipe','inherit','inherit']});
 data=cp.execFileSync(dir+'/fixture',{encoding:'utf8'}).trim().split('\n').map(line=>JSON.parse(line));
}finally{fs.rmSync(dir,{recursive:true,force:true})}
const [history,...rows]=data;
assert.deepEqual(history.entries.map(x=>x.sequence),[5,4,3,2,1]);
assert.equal(history.unreadableEntries,2);
assert.equal(rows[5].entries[0].records[0].lapTime,8000000);
for(const x of rows.slice(0,4)){
 assert(!('fastestLap' in x)&&!('laps' in x.entries[0]));
 assert.deepEqual(x,history.entries.find(y=>y.sequence===x.sequence));
}
const html=fs.readFileSync('firmware/include/pp/normal_browser_page.inc','utf8').match(/R"PPHTML\(([\s\S]*)\)PPHTML";\s*$/)[1];
(async()=>{
 const browser=await chromium.launch({headless:true});
 try{
  const page=await browser.newPage(),requests=[],errors=[];
  page.setDefaultTimeout(6000);
  page.on('pageerror',e=>errors.push(e.message));
  await page.route('**/*',route=>{
   const req=route.request(),url=new URL(req.url()),path=url.pathname;
   const json=json=>route.fulfill({json});
   if(path==='/')return route.fulfill({body:html,contentType:'text/html'});
   if(path==='/events')return route.fulfill({body:'event: heartbeat\ndata: {}\n\n',contentType:'text/event-stream'});
   if(path==='/state')return json({lifecycle:'READY',sessionMode:'NONE',entries:[]});
   if(path==='/proposal')return json({mode:'LAP_RACE',proposalRevision:1,entries:[]});
   if(path==='/context')return json({isMaster:false,hasMaster:true});
   if(path==='/history')return json(history);
   if(path==='/results'||path==='/details'){
    const seq=Number(url.searchParams.get('sequence'));
    requests.push(path+url.search);
    return json(seq===1?rows[path==='/results'?4:5]:rows.find(x=>x.sequence===seq));
   }
   if(path.startsWith('/request/'))errors.push(path);
   return json({});
  });
  await page.goto('http://pp.test/');
  await page.waitForFunction(()=>S&&P);
  await page.evaluate(()=>{V='history';render()});
  await page.waitForSelector('#historyMode');
  assert.match(await page.locator('body').innerText(),/Some History could not be read/);
  for(const [mode,ids] of [['ALL',[5,4,3,2,1]],['DRAG',[5,4]],['TIMED_STAGE',[3,2]],['LAP_RACE',[1]]]){
   await page.selectOption('#historyMode',mode);
   assert.deepEqual(await page.locator('.historyItem').evaluateAll(bs=>bs.map(b=>Number(b.dataset.sequence))),ids);
  }
  for(const [id,summary,detail] of [[4,'Red light','Reaction -0.080 s'],[2,'Adjusted 35.000 s','Split 2 · 16.000 s'],[3,'DNF','Attempt 2'],[1,'Fastest Lap','Lap 1']]){
   await page.selectOption('#historyMode','ALL');
   await page.click('[data-sequence="'+id+'"]');
   await page.waitForSelector(id===1?'#details':'#runToggle');
   assert.ok((await page.locator('body').innerText()).includes(summary));
   await page.click(id===1?'#details':'#runToggle');
   await page.getByText(detail,{exact:false}).first().waitFor();
   assert.equal(requests.at(-1),'/details?sequence='+id);
   if(id!==1)assert.doesNotMatch(await page.locator('body').innerText(),/Fastest Lap|No valid laps/);
   await page.click('#history');
  }
  // A late details response must not overwrite a newer selected result.
  await page.waitForSelector('#historyMode');
  let release;
  const pending=new Promise(resolve=>{release=resolve});
  await page.route('**/details?sequence=5',async route=>{
   await pending;
   await route.fulfill({json:rows[3]});
  });
  await page.click('[data-sequence="5"]');
  const started=page.waitForRequest('**/details?sequence=5');
  await page.click('#runToggle');
  await started;
  await page.evaluate(()=>{selectedHistorySequence=2;V='results';render()});
  await page.getByText('Adjusted 35.000 s').waitFor();
  const finished=page.waitForResponse('**/details?sequence=5');
  release();
  await (await finished).finished();
  await page.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve()))));
  assert.match(await page.locator('#runFacts').innerText(),/Adjusted 35.000 s/);
  assert.deepEqual(errors,[]);
  console.log('Mixed History restart, rejection, filters, result and linked details PASS');
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
