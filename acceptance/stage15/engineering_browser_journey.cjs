// Browser-only witness. Controller snapshots and HTTP responses are fixtures.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const html=require('node:fs').readFileSync('firmware/include/pp/normal_browser_page.inc','utf8').match(/R"PPHTML\(([\s\S]*)\)PPHTML";\s*$/)[1];
(async()=>{
 const browser=await chromium.launch({headless:true});
 try {
  const page=await browser.newPage();
  page.setDefaultTimeout(4500);
  page.on('dialog',d=>d.accept());
  const errors=[],posts=[];
  page.on('pageerror',e=>errors.push(e.message));
  const modes=['LAP_RACE','TIMED_STAGE','DRAG'];
  const p={proposalRevision:1,mode:modes[0],lapTarget:5,durationMinutes:1,startable:true,
   entries:[{lane:1,mugId:1}],supportedModes:modes.map(mode=>({mode,available:true}))};
  const ready=()=>({lifecycle:'READY',sessionMode:'NONE',entries:[],finishDisplay:{active:false},run:{staging:2}});
  let state=ready(),isMaster=true;
  await page.route('**/*',route=>{
   const req=route.request(),path=new URL(req.url()).pathname;
   const json=(json,status=200)=>route.fulfill({json,status});
   if(path==='/')return route.fulfill({body:html,contentType:'text/html'});
   if(path==='/events')return route.fulfill({body:'event: heartbeat\ndata: {}\n\n',contentType:'text/event-stream'});
   if(path==='/proposal')return json(p);
   if(path==='/state')return json(state);
   if(path==='/context')return json({hasMaster:true,isMaster,role:'Race Director'});
   if(path==='/request-result')return json({result:'ACCEPTED'});
   if(path==='/request/setup'){
    const {mode,lapTarget,durationMinutes}=req.postDataJSON();
    Object.assign(p,{mode,lapTarget,durationMinutes});p.proposalRevision++;
   }
   if(path==='/request/start'){
    Object.assign(state,{lifecycle:'RACING',sessionMode:p.mode,simulatedSession:true,lapTarget:p.lapTarget,
     entries:[{lane:1,mugId:p.entries[0].mugId}],
     run:{launched:1,elapsedUs:1000000,reactionUs:120000,penaltyUs:0,lastSplitUs:0,splits:0}});
   }
   if(path==='/request/end-race/confirm'){state=ready();p.proposalRevision++;p.startable=false;
    for(const option of p.supportedModes)Object.assign(option,{available:option.mode==='LAP_RACE',gate:'ARM_REQUIRED'});}
   if(path.startsWith('/request/')){posts.push(path);return json({accepted:true},202)}
   return json({});
  });
  await page.goto('http://pp.test/');
  await page.click('#change');
  for(const mode of modes.slice(1)){
   if(mode==='DRAG'){
    // An external ARM and stage clearance are controller facts, never Browser commands.
    assert.ok(await page.isDisabled('[data-m="DRAG"]'));
    assert.match(await page.locator('[data-m="DRAG"]').innerText(),/Await external simulator ARM/);
    const drag=p.supportedModes.find(x=>x.mode==='DRAG');
    drag.gate='MAPPING_REQUIRED';
    await page.evaluate(()=>window.poll('reconnect'));
    assert.match(await page.locator('[data-m="DRAG"]').innerText(),/Sensor 1 start and Sensor 2 finish/);
    assert.ok(await page.isDisabled('[data-m="DRAG"]'));
    p.proposalRevision++;p.startable=true;
    for(const option of p.supportedModes)Object.assign(option,{available:true,gate:'AVAILABLE'});
    await page.evaluate(()=>window.poll('reconnect'));
   }
   // A control transfer need not change the proposal revision.
   isMaster=false;
   await page.evaluate(()=>window.poll('reconnect'));
   assert.ok(await page.isDisabled('[data-m="'+mode+'"]'));
   isMaster=true;
   await page.evaluate(()=>window.poll('reconnect'));
   assert.ok(await page.isEnabled('[data-m="'+mode+'"]'));
   await page.click('[data-m="'+mode+'"]');
   await page.waitForFunction(m=>P.mode===m&&!setupRunning,mode);
   await page.click('#back');
   await page.getByRole('heading',{name:mode==='DRAG'?'DRAG':'RALLY · LOOP',exact:true}).waitFor();
   assert.doesNotMatch(await page.locator('body').innerText(),/0 LAPS/);
   await page.click('#change');
   assert.equal(await page.locator('.entries').count(),0);
   assert.equal(await page.locator('#runRacer').innerText(),'MUG 1');
   assert.doesNotMatch(await page.locator('body').innerText(),/MUG MUG/);
   if(mode==='DRAG'){
    state.run.staging=1;p.startable=false;
    await page.evaluate(()=>window.poll('reconnect'));
    await page.locator('#stageTree [aria-label="STAGE lit"]').waitFor();
    assert.ok(await page.isDisabled('#start'));
    state.run.staging=2;p.startable=false;p.readinessContext={code:'CAPABILITY_UNAVAILABLE'};
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await page.locator('#stageCue').innerText(),'Check required sensors');
    assert.ok(await page.isDisabled('#start'));
    p.startable=true;p.readinessContext={code:'READY'};
    await page.evaluate(()=>window.poll('reconnect'));
    await page.locator('#stageTree [aria-label="STAGE unlit"]').waitFor();
   }
   await page.click('#start');
   await page.getByText(mode==='DRAG'?'RUN':'RUNNING',{exact:true}).waitFor();
   assert.equal(await page.locator(mode==="DRAG"?".treeLine":".lights .lamp").count(),mode==="DRAG"?7:5);
   if(mode==='TIMED_STAGE'){
    // Snapshot after reconnect, partway through the second split hold.
    state.lapTarget=3;
    Object.assign(state.run,{elapsedUs:5100000,splits:2,splitUs:[2000000,1750000],lastSplitUs:1750000,splitHeld:1});
    const clock=page.locator('.frozenTimed_Stage .clock');
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await clock.innerText(),'00:01.75');
    await page.getByText('LATEST SPLIT',{exact:true}).waitFor();
    Object.assign(state.run,{elapsedUs:6750000,splitHeld:0});
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await clock.innerText(),'00:06');
    assert.equal(await page.locator('tbody tr').count(),2);
   }
   if(mode==='DRAG'){
    // Reconstruct an early launch from the controller after reconnect.
    Object.assign(state.run,{red:1,light:6,reactionUs:-80000});
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await page.locator('.frozenDrag h1').innerText(),'RED LIGHT · RUN');
    assert.equal(await page.locator('.dragTime .metric').first().innerText(),'-0.08 s');
   }
   // A next-setup proposal must never relabel an existing attempt.
   p.entries[0].mugId=2;p.proposalRevision++;
   await page.evaluate(()=>window.poll('reconnect'));
   assert.equal(await page.locator('#runRacer').innerText(),'MUG 1');
   state.lifecycle='FINISHED';
   Object.assign(state.run,{sealed:1,elapsedUs:7000000,adjustedUs:7000000});
   await page.evaluate(()=>window.poll('reconnect'));
   if(mode==='TIMED_STAGE'){
    Object.assign(state.run,{rawUs:7000000,splits:3,splitUs:[2000000,1750000,3250000],lastSplitUs:3250000});
    await page.evaluate(()=>window.poll('reconnect'));
    assert.deepEqual(await page.locator('tbody td').allTextContents(),['1','00:02.00','—','2','00:01.75','—','3','00:03.25','—']);
    await page.click('#reviewRun');
    await page.evaluate(()=>window.poll('reconnect'));
    await page.getByText(/Raw 00:07/).waitFor();
   }else{
    await page.click('#trapFacts summary');
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await page.locator('.frozenDrag h1').innerText(),'RED LIGHT');
    assert.equal(await page.locator('.dragTime .metric').first().innerText(),'-0.08 s');
    assert.ok(await page.locator('#trapFacts').evaluate(el=>el.open));
   }
   await page.getByText('New setup',{exact:true}).waitFor();
   assert.equal(await page.locator('#runRacer').innerText(),'MUG 1');
   const result=await page.locator('body').innerText();
   assert.match(result,/SIMULATED/);
   assert.match(result,mode==='DRAG'?/ELAPSED TIME .*ET.*\s+7\.00 s/:/Adjusted 00:07\.00/);
   p.entries[0].mugId=1;p.proposalRevision++;
   await page.click(mode==='DRAG'?'#againRun':'#leaveRun');
   await page.locator('#fields').waitFor();
   if(mode==='DRAG'){
    await page.locator('#repeatCue').waitFor();
    assert.equal(await page.locator('#stageCue').innerText(),'Await external simulator ARM');
    p.supportedModes.find(x=>x.mode==='DRAG').gate='RACER_REQUIRED';
    await page.evaluate(()=>window.poll('reconnect'));
    assert.match(await page.locator('#repeatCue').innerText(),/Assign a racer to lane 1/);
    assert.doesNotMatch(await page.locator('body').innerText(),/Retained setup .*ARM/);
    await page.click('#back');
    assert.ok(await page.isDisabled('#start'));
   }
   assert.ok(await page.isDisabled('#start'));
   assert.doesNotMatch(await page.locator('body').innerText(),/7\.00 s|00:07\.00/);
  }
  assert.deepEqual(posts,Array(2).fill(['/request/setup','/request/start','/request/end-race','/request/end-race/confirm']).flat());
  assert.deepEqual(errors,[]);
  console.log('Embedded simulated Rally and Drag Browser journeys PASS');
 } finally {await browser.close()}
})().catch(err=>{console.error(err);process.exitCode=1});
