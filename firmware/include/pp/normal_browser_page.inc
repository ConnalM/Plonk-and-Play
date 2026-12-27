static const char kNormalBrowserHtml[] = R"PPHTML(<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Plonk & Play</title><style>:root{--b:#09111c;--p:#111c2b;--p2:#172437;--l:#2a394d;--t:#f4f6f8;--m:#9eacbd;--y:#ffd400}*{box-sizing:border-box}body{margin:0;background:var(--b);color:var(--t);font:15px system-ui}.s{max-width:1280px;margin:auto;padding:0 22px 30px}.top{height:78px;display:flex;align-items:center;gap:28px;border-bottom:1px solid var(--l)}.logo{font-size:27px;font-weight:950;font-style:italic}.logo b{color:var(--y)}nav{display:flex;gap:22px;flex:1}button{font:inherit}.nav,.link{background:none;border:0;color:var(--m);font-weight:700;cursor:pointer}.status{text-align:right;font-weight:900}.reason{font-size:12px;color:var(--m)}.hero{padding:48px 0 24px}.eye{color:var(--y);font-size:13px;font-weight:900;letter-spacing:.13em}.hero h1{font-size:44px;margin:8px 0}.muted{color:var(--m)}.grid{display:grid;grid-template-columns:1.3fr .7fr;gap:18px}.card{background:var(--p);border:1px solid var(--l);border-radius:12px;padding:20px}.btn{border:1px solid var(--l);background:var(--p2);color:var(--t);border-radius:7px;padding:10px 16px;font-weight:800;cursor:pointer}.primary{background:var(--y);border-color:var(--y);color:#111}.btn:disabled{opacity:.4}.big{width:100%;font-size:24px;padding:18px}.entries{display:grid;gap:8px}.entry{display:grid;grid-template-columns:80px 1fr;gap:12px;background:var(--p2);padding:12px;border-radius:8px}.lane{color:var(--y);font-weight:900}.modes{display:flex;gap:7px;flex-wrap:wrap;margin-bottom:20px}.mode.on{border-color:var(--y);color:var(--y)}.mode.off{opacity:.35}.form{display:flex;gap:14px;align-items:center;margin:13px 0}.form label{min-width:150px;color:var(--m)}input,select{background:#0c1623;border:1px solid var(--l);color:var(--t);padding:10px;border-radius:6px}.race{padding-top:22px}.pod{background:#050a10;border:1px solid #34455a;border-radius:20px 20px 8px 8px;padding:18px;text-align:center}.lamps{display:flex;justify-content:center;gap:13px}.lamp{width:42px;height:42px;border-radius:50%;background:#222;border:4px solid #101010}.red.on{background:#e63c3c;box-shadow:0 0 16px #e63c3c}.green.on{background:#43c768;box-shadow:0 0 16px #43c768}.podstate{font-weight:950;letter-spacing:.14em;margin-top:9px}.clock{font-size:64px;font-weight:950;text-align:center;padding:20px}.bar{display:flex;justify-content:space-between;align-items:center;margin:14px 0}.table{border:1px solid var(--l);border-radius:10px;overflow:hidden}.tr{display:grid;grid-template-columns:80px 1.5fr 1fr 1fr 1fr 1fr;align-items:center;min-height:54px;padding:0 14px;border-top:1px solid var(--l)}.th{color:var(--m);font-size:12px;font-weight:800}.practice .tr{grid-template-columns:1.7fr 1fr 1fr 1fr}.overlay{position:fixed;inset:0;background:#050a10cc;display:grid;place-items:center}.dialog{width:min(440px,90vw);background:var(--p);border:1px solid var(--l);border-radius:14px;padding:28px;text-align:center}.actions{display:flex;justify-content:center;gap:10px;flex-wrap:wrap}.notice{position:fixed;right:20px;bottom:20px;background:var(--p2);border:1px solid var(--l);padding:12px 16px;border-radius:8px}.result{display:grid;grid-template-columns:70px 1.3fr 1fr 1fr 1fr 1fr;gap:8px;padding:14px;border-top:1px solid var(--l)}.lease{position:fixed;left:20px;top:92px;z-index:20;background:var(--p);border:1px solid var(--l);border-radius:8px;padding:10px 14px;display:flex;gap:10px;align-items:center}.hide{display:none!important}.configFields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;margin:12px 0}.checkline{min-width:0;display:flex;align-items:center;gap:8px}.checkline input{width:18px;min-height:18px;accent-color:var(--y)}@media(max-width:800px){nav{display:none}.grid{grid-template-columns:1fr}.tr{font-size:13px}}
.frozenDrag *{box-sizing:border-box}.frozenDrag{margin:0;background:#151a22;color:#f1f5fa;font:16px system-ui,Arial}.frozenDrag button,.frozenDrag input,.frozenDrag select{font:inherit;color:inherit;background:#142337;border:1px solid #43546a;border-radius:7px;padding:11px;min-height:44px}.frozenDrag button{cursor:pointer}.frozenDrag button:disabled{opacity:.45;cursor:default}.frozenDrag button:focus-visible{outline:2px solid #ffcf20}.frozenDrag .review,.frozenDrag header,.frozenDrag nav,.frozenDrag .actions{display:flex;align-items:center;gap:10px;flex-wrap:wrap}.frozenDrag .review{padding:12px;background:#202732}.frozenDrag .review small,.frozenDrag .muted,.frozenDrag label{color:#a8bacd}.frozenDrag .shell{background:#000c19;max-width:1500px;margin:auto;min-height:680px}.frozenDrag .shell[data-size=mobile]{max-width:390px}.frozenDrag .shell[data-size=tablet]{max-width:768px}.frozenDrag header{padding:16px 22px;border-bottom:1px solid #30455d}.frozenDrag header strong{color:#ffcf20;font-size:24px}.frozenDrag nav{flex:1}.frozenDrag nav button{background:none;border:0}.frozenDrag nav .active{color:#ffcf20;border-bottom:2px solid #ffcf20}.frozenDrag .main{padding:22px}.frozenDrag .panel{background:#101f32;border:1px solid #30455d;border-radius:10px;padding:18px;margin-bottom:12px}.frozenDrag .grid{display:grid;grid-template-columns:1fr 1fr;gap:14px}.frozenDrag .fields{display:flex;gap:12px;flex-wrap:wrap;align-items:end}.frozenDrag .fields label{display:grid;gap:6px;flex:1;min-width:min(130px,100%)}.frozenDrag .fields input,.frozenDrag .fields select{width:100%;min-width:0;max-width:100%}.frozenDrag .grid>*{min-width:0}.frozenDrag .primary{background:#ffcf20;color:#101722;font-weight:900;border:0}.frozenDrag .eyebrow{font-size:12px;text-transform:uppercase;letter-spacing:.12em;color:#a8bacd}.frozenDrag h1,.frozenDrag h2,.frozenDrag h3{margin:8px 0 16px}.frozenDrag h1{font-size:clamp(24px,4vw,38px)}.frozenDrag h2{font-size:20px}.frozenDrag button.selected{border-color:#ffcf20;color:#ffcf20}.frozenDrag .clock{font-size:clamp(44px,9vw,90px);font-weight:800;font-variant-numeric:tabular-nums;line-height:1.05;color:#ffcf20}.frozenDrag .status{font-weight:800;color:#ffcf20}.frozenDrag .danger{color:#ff6666}.frozenDrag .green{color:#58e799}.frozenDrag .lights{display:flex;gap:12px;justify-content:center;padding:15px}.frozenDrag .lamp{width:34px;height:34px;display:inline-block;border-radius:50%;background:#334050;border:2px solid #607186}.frozenDrag .lamp.red{background:#d72a36}.frozenDrag .lamp.go{background:#2bd66c}.frozenDrag .bezel{background:#050a10;border:5px solid #303439;border-radius:9px;padding:0;margin:12px auto;max-width:810px}.frozenDrag .aux{width:800px;height:480px;background:#091521;display:flex;flex-direction:column;justify-content:space-between;padding:24px;color:white;overflow:hidden}.frozenDrag .aux .clock{font-size:96px}.frozenDrag .aux h2{font-size:34px}.frozenDrag .auxwrap{overflow:auto}.frozenDrag .aux .lights{padding:0}.frozenDrag .tablewrap{overflow:auto}.frozenDrag table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}.frozenDrag th,.frozenDrag td{text-align:left;padding:12px;border-bottom:1px solid #30455d;white-space:nowrap}.frozenDrag th{font-size:12px;color:#a8bacd;text-transform:uppercase}.frozenDrag td.num,.frozenDrag th.num{text-align:right}.frozenDrag .diagram{width:100%;max-width:360px;height:105px}.frozenDrag .badge{border:1px solid #43546a;padding:5px 9px;border-radius:5px}.frozenDrag .strip{border-top:1px solid #30455d;padding-top:12px;color:#a8bacd}.frozenDrag .shell[data-size=mobile] .grid{grid-template-columns:1fr}.frozenDrag .shell[data-size=mobile] .main{padding:12px}.frozenDrag .shell[data-size=mobile] header{padding:12px}.frozenDrag .shell[data-size=mobile] nav{order:3;flex-basis:100%}@media(max-width:700px){.frozenDrag .grid{grid-template-columns:1fr}.frozenDrag .main{padding:12px}.frozenDrag nav{order:3;flex-basis:100%}}.frozenDrag details{margin-top:12px}.frozenDrag summary{cursor:pointer;color:#ffcf20}.frozenDrag p{line-height:1.45}.frozenDrag .dragLayout{display:grid;grid-template-columns:1fr 1fr;gap:16px}.frozenDrag .treeLine{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:7px auto;max-width:260px}.frozenDrag .bigET{font-size:clamp(42px,9vw,100px);font-weight:800;font-variant-numeric:tabular-nums}.frozenDrag .dragTime{text-align:center}.frozenDrag .dragLayout{grid-template-columns:minmax(0,1fr) minmax(0,1.25fr);align-items:stretch}.frozenDrag .treeLine{max-width:260px}.frozenDrag .treeLine i{width:34px;height:34px;border:2px solid #657383;border-radius:50%;flex-shrink:0}.frozenDrag .treeLine.dormant{opacity:.48}.frozenDrag .dragTime{display:flex;flex-direction:column;justify-content:center;min-width:0}.frozenDrag .bigET{line-height:1.1;font-size:clamp(48px,8vw,100px)}.frozenDrag .dragTime .redHero{color:#ff4850;font-size:clamp(34px,6vw,64px);font-weight:900}.frozenDrag .metric{font-variant-numeric:tabular-nums;font-size:clamp(22px,3vw,36px);font-weight:800}.frozenDrag .track{display:block;width:100%;height:auto}.frozenDrag .track text{font:14px system-ui;fill:white}.frozenDrag .track .sensor{stroke:#ffcf20;stroke-width:4}.frozenDrag .track .road{stroke:#667c91;stroke-width:20}.frozenDrag .aux .dragLayout{display:grid;grid-template-columns:300px minmax(0,1fr);gap:12px;flex:1;min-height:0}.frozenDrag .aux .treeLine{margin:4px 0;max-width:265px;font-size:16px}.frozenDrag .aux .treeLine i{width:28px;height:28px}.frozenDrag .aux .bigET{font-size:76px}.frozenDrag .aux .redHero{font-size:48px}.frozenDrag .aux .metric{font-size:28px}.frozenDrag .aux .panel{padding:10px}.frozenDrag .aux .dragTime p{margin:4px 0}.frozenDrag .aux .dragTime h2{margin:4px 0}.frozenDrag .aux .strip{font-size:15px}.frozenDrag .aux .tree h2{font-size:18px}.frozenDrag .aux .treeLine:first-of-type{font-size:13px}.frozenDrag .aux h2{margin:0 0 6px}.frozenDrag .aux{padding:16px;gap:8px}.frozenDrag .locked{color:#a8bacd}.frozenDrag .review-note{font-size:13px;color:#a8bacd}.frozenDrag .result-actions{justify-content:center}.frozenDrag .field label{display:block}.frozenDrag .fields label{min-width:0}.frozenDrag .shell[data-size=mobile] .dragLayout:not(.aux .dragLayout){grid-template-columns:1fr}@media(max-width:700px){.frozenDrag .dragLayout{grid-template-columns:1fr}.frozenDrag .aux .dragLayout{grid-template-columns:300px minmax(0,1fr)}}.frozenDrag .dragTime.redState .redHero{font-size:clamp(48px,8vw,100px);line-height:1.05;overflow-wrap:normal}.frozenDrag .dragTime.redState .bigET{font-size:clamp(32px,4vw,56px)}.frozenDrag .aux .dragTime.redState .redHero{font-size:52px}.frozenDrag .aux .dragTime.redState .bigET{font-size:42px}.frozenDrag .aux>div:first-child h2{font-size:26px;line-height:1.1}.frozenDrag .aux .panel{margin:0;min-height:0}.frozenDrag .aux .treeLine{margin:3px 0}.frozenDrag .aux .dragTime{gap:3px}.frozenDrag .aux .strip{padding-top:8px}.frozenDrag .aux .bigET{white-space:nowrap}.frozenDrag .aux .dragTime p{line-height:1.2}.frozenDrag .aux .tree h2{margin:0 0 6px}.frozenDrag .review select{max-width:100%}.frozenDrag .review label{min-width:0}.frozenDrag .review-note{overflow-wrap:anywhere}.frozenDrag .treeLine.dormant i{background:#28313b!important}.frozenDrag .redLayout .tree{min-width:0}.frozenDrag .fields input:invalid{border-color:#ff6666}


.frozenTimed_Stage *{box-sizing:border-box}.frozenTimed_Stage{margin:0;background:#151a22;color:#f1f5fa;font:16px system-ui,Arial}.frozenTimed_Stage button,.frozenTimed_Stage input,.frozenTimed_Stage select{font:inherit;color:inherit;background:#142337;border:1px solid #43546a;border-radius:7px;padding:11px;min-height:44px}.frozenTimed_Stage button{cursor:pointer}.frozenTimed_Stage button:disabled{opacity:.45;cursor:default}.frozenTimed_Stage button:focus-visible{outline:2px solid #ffcf20}.frozenTimed_Stage .review,.frozenTimed_Stage header,.frozenTimed_Stage nav,.frozenTimed_Stage .actions{display:flex;align-items:center;gap:10px;flex-wrap:wrap}.frozenTimed_Stage .review{padding:12px;background:#202732}.frozenTimed_Stage .review small,.frozenTimed_Stage .muted,.frozenTimed_Stage label{color:#a8bacd}.frozenTimed_Stage .shell{background:#000c19;max-width:1500px;margin:auto;min-height:680px}.frozenTimed_Stage .shell[data-size=mobile]{max-width:390px}.frozenTimed_Stage .shell[data-size=tablet]{max-width:768px}.frozenTimed_Stage header{padding:16px 22px;border-bottom:1px solid #30455d}.frozenTimed_Stage header strong{color:#ffcf20;font-size:24px}.frozenTimed_Stage nav{flex:1}.frozenTimed_Stage nav button{background:none;border:0}.frozenTimed_Stage nav .active{color:#ffcf20;border-bottom:2px solid #ffcf20}.frozenTimed_Stage .main{padding:22px}.frozenTimed_Stage .panel{background:#101f32;border:1px solid #30455d;border-radius:10px;padding:18px;margin-bottom:12px}.frozenTimed_Stage .grid{display:grid;grid-template-columns:1fr 1fr;gap:14px}.frozenTimed_Stage .fields{display:flex;gap:12px;flex-wrap:wrap;align-items:end}.frozenTimed_Stage .fields label{display:grid;gap:6px;flex:1;min-width:min(130px,100%)}.frozenTimed_Stage .fields input,.frozenTimed_Stage .fields select{width:100%;min-width:0;max-width:100%}.frozenTimed_Stage .grid>*{min-width:0}.frozenTimed_Stage .primary{background:#ffcf20;color:#101722;font-weight:900;border:0}.frozenTimed_Stage .eyebrow{font-size:12px;text-transform:uppercase;letter-spacing:.12em;color:#a8bacd}.frozenTimed_Stage h1,.frozenTimed_Stage h2,.frozenTimed_Stage h3{margin:8px 0 16px}.frozenTimed_Stage h1{font-size:clamp(24px,4vw,38px)}.frozenTimed_Stage h2{font-size:20px}.frozenTimed_Stage button.selected{border-color:#ffcf20;color:#ffcf20}.frozenTimed_Stage .clock{font-size:clamp(44px,9vw,90px);font-weight:800;font-variant-numeric:tabular-nums;line-height:1.05;color:#ffcf20}.frozenTimed_Stage .status{font-weight:800;color:#ffcf20}.frozenTimed_Stage .danger{color:#ff6666}.frozenTimed_Stage .green{color:#58e799}.frozenTimed_Stage .lights{display:flex;gap:12px;justify-content:center;padding:15px}.frozenTimed_Stage .lamp{width:34px;height:34px;display:inline-block;border-radius:50%;background:#334050;border:2px solid #607186}.frozenTimed_Stage .lamp.red{background:#d72a36}.frozenTimed_Stage .lamp.go{background:#2bd66c}.frozenTimed_Stage .bezel{background:#050a10;border:5px solid #303439;border-radius:9px;padding:0;margin:12px auto;max-width:810px}.frozenTimed_Stage .aux{width:800px;height:480px;background:#091521;display:flex;flex-direction:column;justify-content:space-between;padding:24px;color:white;overflow:hidden}.frozenTimed_Stage .aux .clock{font-size:96px}.frozenTimed_Stage .aux h2{font-size:34px}.frozenTimed_Stage .auxwrap{overflow:auto}.frozenTimed_Stage .aux .lights{padding:0}.frozenTimed_Stage .tablewrap{overflow:auto}.frozenTimed_Stage table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}.frozenTimed_Stage th,.frozenTimed_Stage td{text-align:left;padding:12px;border-bottom:1px solid #30455d;white-space:nowrap}.frozenTimed_Stage th{font-size:12px;color:#a8bacd;text-transform:uppercase}.frozenTimed_Stage td.num,.frozenTimed_Stage th.num{text-align:right}.frozenTimed_Stage .diagram{width:100%;max-width:360px;height:105px}.frozenTimed_Stage .badge{border:1px solid #43546a;padding:5px 9px;border-radius:5px}.frozenTimed_Stage .strip{border-top:1px solid #30455d;padding-top:12px;color:#a8bacd}.frozenTimed_Stage .shell[data-size=mobile] .grid{grid-template-columns:1fr}.frozenTimed_Stage .shell[data-size=mobile] .main{padding:12px}.frozenTimed_Stage .shell[data-size=mobile] header{padding:12px}.frozenTimed_Stage .shell[data-size=mobile] nav{order:3;flex-basis:100%}@media(max-width:700px){.frozenTimed_Stage .grid{grid-template-columns:1fr}.frozenTimed_Stage .main{padding:12px}.frozenTimed_Stage nav{order:3;flex-basis:100%}}.frozenTimed_Stage details{margin-top:12px}.frozenTimed_Stage summary{cursor:pointer;color:#ffcf20}.frozenTimed_Stage p{line-height:1.45}

.devtab{position:fixed;right:0;top:45%;z-index:40;border-radius:7px 0 0 7px;background:var(--y);color:#111;border:0;padding:10px 7px;font-weight:950;cursor:pointer;writing-mode:vertical-rl}.devdrawer{position:fixed;right:0;top:0;bottom:0;width:390px;max-width:95vw;background:#0b1522;border-left:1px solid var(--l);z-index:50;overflow:auto;padding:14px;box-shadow:-12px 0 28px #0008}.devhead{position:sticky;top:0;background:#0b1522;display:flex;align-items:center;gap:10px;padding:6px 0 12px;z-index:2}.devhead b{flex:1}.live{color:var(--y);font-size:12px;letter-spacing:.12em}.devsec{border-top:1px solid var(--l);padding:12px 0}.devsec h3{font-size:12px;letter-spacing:.12em;color:var(--m);margin:0 0 9px}.devkv{display:grid;grid-template-columns:1fr 1.25fr;gap:5px 10px;font-size:13px}.devkv span:nth-child(odd){color:var(--m)}.devlane{background:var(--p);border:1px solid var(--l);border-radius:8px;padding:9px;margin:7px 0;font-size:13px}.devlane b{color:var(--y)}.devfeedback{min-height:18px;color:var(--m);font-size:12px;margin-top:7px}.devmore{font-size:12px;color:var(--m)}body.devopen .s{margin-right:390px}@media(max-width:900px){body.devopen .s{margin-right:auto}.devdrawer{width:min(390px,95vw)}}</style><div class="s"><header class="top" id="head"><div class="logo" id="logo"><b>P</b>&amp;<b>P</b></div><nav><button class="nav" id="setupNav">Race Setup</button><button class="nav" id="resultsNav">Results</button><button class="nav" id="trackNav">Track Setup</button><button class="nav" id="racersNav">Racers</button><button class="nav" id="settingsNav">Settings</button></nav><div><div class="status" id="status">CONNECTING</div><div class="reason" id="reason"></div></div></header><main id="app"></main></div><div id="controlLease" class="lease hide"></div><div id="overlay"></div><div id="notice" class="notice hide"></div><button id="devTab" class="devtab">DEV</button><aside id="devDrawer" class="devdrawer hide" aria-label="Developer diagnostics"><div class="devhead"><b>DEVELOPER · TEST BUILD</b><span class="live">LIVE</span><button class="link" id="devClose">×</button></div><section class="devsec"><h3>P&amp;P STATE</h3><div id="devState" class="devkv"></div></section><section class="devsec"><h3>KEYBOARD RACE · TEST ONLY</h3><p class="devfeedback">Enable this session before START. During racing, press <b>1</b> for Lane 1 and <b>2</b> for Lane 2.</p><div class="actions"><button class="btn primary" id="devArm">ENABLE SIMULATED RACE</button></div><div id="devArmStatus" class="devfeedback">Not armed</div></section><section class="devsec"><h3>SIMULATED PASSAGE</h3><div class="actions"><button class="btn" id="devL1">PASS L1 [1]</button><button class="btn" id="devL2">PASS L2 [2]</button></div><div id="devFixture" class="devfeedback"></div></section><section class="devsec"><h3>LANES</h3><div id="devLanes"></div></section><section class="devsec"><h3>EVENTS / HEALTH</h3><div id="devFact" class="devlane">Latest fact —</div><div id="devHealth" class="devkv"></div><details class="devmore"><summary>MORE</summary><div id="devHealthMore" class="devkv"></div></details></section></aside><script>function overtimeClock(us){const tenths=Math.max(0,Math.floor(Number(us||0)/100000));const totalSeconds=Math.floor(tenths/10);const minutes=Math.floor(totalSeconds/60);const seconds=totalSeconds-minutes*60;return '+'+String(minutes).padStart(2,'0')+':'+String(seconds).padStart(2,'0')+'.'+String(tenths-totalSeconds*10)}let S=null,P=null,C=null,V='home',connectionState='CONNECTING',busy=false,corr=1,polling=false,pollDirty=false,selectedHistorySequence=null,resultData=null,resultDataKey=null,resultDataHistorySequence=null,detailsData=null,detailsDataKey=null,historyData=null,practiceData=null,viewPinned=false,lastLifecycle=null,lastSseNotification=null,activeLatencyTrace=null,displayedLapByEntry={};let racerCatalogueEpoch=0;
let setupRenderedRevision=null,proposalEpoch=null,retiredProposalEpochs=new Set(),setupEpochToken=0;const $=q=>document.querySelector(q),A=$('#app');const sec=u=>u?`${(+u/1e6).toFixed(2)} s`:'—',lapWord=n=>`${Number(n||0)} lap${Number(n||0)===1?'':'s'}`,clock=u=>{let n=Math.max(0,Math.floor(+u/1e6));return`${String(Math.floor(n/60)).padStart(2,'0')}:${String(n%60).padStart(2,'0')}`};const requestTimeoutMs=4000;const viewStorageKey='pp.normal.view';const viewNames=new Set(['home','setup','track','racers','settings','diagnostics','network','results','details','history','practice']);function rememberView(){try{sessionStorage.setItem(viewStorageKey,V)}catch(_){}}function restoreView(){try{const v=sessionStorage.getItem(viewStorageKey);if(viewNames.has(v))V=v}catch(_){}}function markOffline(){connectionState='OFFLINE';if(typeof syncRacerCreationControls==='function')syncRacerCreationControls();const status=$('#status'),reason=$('#reason');if(status)status.textContent='OFFLINE';if(reason)reason.textContent='Controller unavailable · Trying to reconnect';for(const id of ['start','change','networkScan','networkConnect','networkDisconnect','networkForget','developmentToggle','takeControl','allowControl','keepControl']){const control=$('#'+id);if(control)control.disabled=true}const overlay=$('#overlay');if(overlay)overlay.innerHTML='<div class="overlay"><div class="dialog"><h2>Controller unavailable</h2><p class="muted">Trying to reconnect…</p></div></div>'}function markSynchronised(){connectionState='SYNCHRONISED';const overlay=$('#overlay');if(overlay)overlay.innerHTML=''}let diagnosticTraceSequence=1,diagnosticPresentationTraceId=0,diagnosticPresentationCorrelation=0,diagnosticPresentationOperation='',diagnosticPresentationTracePending=false;function diagnosticTraceId(){const v=(Date.now()*65537+diagnosticTraceSequence++)%9007199254740991;return v||1}function diagnosticOperationForPath(path){if(path.includes('restart-race'))return 'RESTART_RACE';if(path.includes('start'))return 'START';if(path.includes('setup'))return 'SETUP';if(path.includes('pause'))return 'PAUSE';if(path.includes('resume'))return 'RESUME';if(path.includes('practice-again'))return 'PRACTICE_AGAIN';if(path.includes('race-again'))return 'RACE_AGAIN';if(path.includes('end-race'))return 'END_RACE';if(path.includes('end-session'))return 'END_SESSION';if(path.includes('skip-finish'))return 'SKIP_FINISH_DISPLAY';return 'UNKNOWN'}function diagnosticAction(operation,correlation,traceId){try{fetch('/diag/browser',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({operation,correlationId:correlation,diagnosticTraceId:traceId}),keepalive:true}).catch(()=>{})}catch(_){}}let diagnosticObservationBusy=false,diagnosticObservationPending=null;function diagnosticObservation(kind,extra={}){const d={kind,operation:extra.operation||(diagnosticPresentationTracePending?diagnosticPresentationOperation:''),diagnosticTraceId:Number(extra.traceId||(diagnosticPresentationTracePending?diagnosticPresentationTraceId:0)||0),correlationId:Number(extra.correlationId||(diagnosticPresentationTracePending?diagnosticPresentationCorrelation:0)||0),revision:Number(extra.revision||0),eventId:Number(extra.eventId||0),detail:Number(extra.detail||0),lifecycle:extra.lifecycle||'',sessionMode:extra.sessionMode||'',phase:extra.phase||''};diagnosticObservationPending=d;if(diagnosticObservationBusy)return;diagnosticObservationBusy=true;(async()=>{while(diagnosticObservationPending){const value=diagnosticObservationPending;diagnosticObservationPending=null;try{await fetch('/diag/browser-observation',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(value)})}catch(_){}}diagnosticObservationBusy=false})()}async function G(p){const controller=new AbortController();const timeout=setTimeout(()=>controller.abort(),requestTimeoutMs);try{let r=await fetch(p,{cache:'no-store',signal:controller.signal});if(r.status===204)return null;if(!r.ok){let e=Error(r.status);e.status=r.status;throw e}return r.json()}finally{clearTimeout(timeout)}}function name(m){return m==='OPEN_PRACTICE'?'OPEN PRACTICE':m==='ENDURANCE'?'ENDURANCE':m==='TIMED_STAGE'?'TIMED STAGE':m==='DRAG'?'DRAG':'LAP RACE'}function fp(x){return x==='COMPLETE_CURRENT_LAP'?1:x==='COMPLETE_FULL_RACE_DISTANCE'?2:0}function pe(){return(P?.entries||[]).map(e=>`<div class="entry"><div class="lane">LANE ${e.lane}</div><b>Racer ${e.mugId??'—'}</b></div>`).join('')}function readyText(){let c=P?.readinessContext?.code;return c==='INVALID_RACE_SETUP'?'Race setup needs attention':c==='CAPABILITY_UNAVAILABLE'?'Mode unavailable':c==='LIFECYCLE_NOT_STARTABLE'?'P&P is not ready to start':''}function controlLeaseResultText(v){return v==='ACCEPTED'?'Control granted':v==='REFUSED'?'Takeover refused':v==='PENDING'?'Takeover requested':v==='ALREADY_PENDING'?'Another takeover is pending':''}
async function takeControl(){try{let r=await fetch('/request/take-control',{method:'POST',headers:{'Content-Type':'application/json'}});let j=await r.json();note(controlLeaseResultText(j.result)||'Control request rejected.');await poll('reconnect');if(j.result==='PENDING'){let attempts=0;const watch=async()=>{if(++attempts>20)return;await poll('reconnect');if(C?.takeoverPending&&C?.takeoverRequestedByThis)setTimeout(watch,1000)};setTimeout(watch,1000)}}catch(_){note('Control request failed.');}}
async function answerTakeover(path){try{await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'}});await poll('reconnect')}catch(_){note('Control response failed.');}}
/* V21 presentation shell: existing controller facts and commands only. */const v21Css='.top{min-height:78px;height:auto;padding:14px 0;gap:22px}.logo{letter-spacing:.04em}.nav{min-height:44px;align-items:center}.nav[aria-current="page"]{color:var(--y);border-bottom:2px solid var(--y)}.card{box-shadow:0 10px 28px #0002}.entry{border-left:4px solid var(--y)}.deferred{border-left:4px solid #657383;background:#0d1826}.deferred h2{margin-top:0}.deferred ul{padding-left:20px}.status{letter-spacing:.07em}@media(max-width:800px){.s{padding:0 14px 24px}.top{flex-wrap:wrap;gap:10px}.top>div:last-child{margin-left:auto}.top nav{display:flex!important;order:3;flex:1 0 100%;gap:2px;overflow-x:auto;padding-bottom:2px}.top nav .nav{white-space:nowrap;min-height:44px;padding:0 10px}.hero{padding:28px 0 16px}.hero h1{font-size:34px}.form{align-items:flex-start;flex-direction:column;gap:6px}.form label{min-width:0}.table,.card{overflow-x:auto;-webkit-overflow-scrolling:touch}.tr,.result{min-width:640px}.clock{font-size:48px}.lease{left:12px;right:12px;top:auto;bottom:12px;justify-content:center}}@media(min-width:801px) and (max-width:1050px){.s{padding:0 18px 26px}.top{gap:12px}.top nav{gap:6px}.top nav .nav{padding:0 5px}.grid{grid-template-columns:1fr 1fr}}@media(prefers-reduced-motion:reduce){*{scroll-behavior:auto!important;transition:none!important}}';const v21Style=document.createElement('style');v21Style.textContent=v21Css;document.head.appendChild(v21Style);const v21Nav=document.querySelector('nav');if(v21Nav)v21Nav.setAttribute('aria-label','Primary navigation');document.querySelectorAll('.nav').forEach(button=>button.setAttribute('aria-current','false'));function refreshNavigation(){const active={setup:'setupNav',results:'resultsNav',track:'trackNav',racers:'racersNav',settings:'settingsNav'}[V];document.querySelectorAll('.nav').forEach(button=>button.setAttribute('aria-current',button.id===active?'page':'false'))}const v21BaseHeader=window.header;window.header=function(){v21BaseHeader();refreshNavigation()};function v21DeferredSettings(){A.innerHTML='<section class="hero"><div class="eye">SETTINGS</div><h1>Browser presentation</h1><p class="muted">P&amp;P remains authoritative for the race and the built-in touchscreen.</p></section><section class="card deferred"><h2>Deferred capabilities</h2><ul><li>Audio preferences and the auxiliary display editor are deferred.</li><li>This two-lane Browser does not claim expanded-lane support.</li><li>Timed Stage and Drag are limited to armed engineering simulations.</li></ul><p class="muted">These controls are intentionally unavailable rather than simulated.</p></section>'}const v21BaseRender=window.render;window.render=function(){if(S&&P&&V==='settings'){header();v21DeferredSettings();return}v21BaseRender();if(V==='setup'){const modes=document.querySelector('.modes');if(modes&&!document.querySelector('#v21DeferredModes'))modes.insertAdjacentHTML('afterend','<p id="v21DeferredModes" class="muted">Loop uses one S/F sensor. Sportsman needs Sensor 1 for start and Sensor 2 for finish. Both require an armed simulation.</p>')}};
function renderControlLease(){const e=$('#controlLease');if(!e||!C)return;let h='';if(C.takeoverPending&&C.isMaster){h='<b>Another device is requesting control.</b><button class="btn primary" id="allowControl">ALLOW</button><button class="btn" id="keepControl">KEEP CONTROL</button>'}else if(C.takeoverPending&&C.takeoverRequestedByThis){h='<span>TAKEOVER REQUESTED</span>'}else if(!C.isMaster){h='<button class="btn" id="takeControl">TAKE CONTROL</button>'}e.innerHTML=h;e.classList.toggle('hide',!h);if($('#takeControl'))$('#takeControl').onclick=takeControl;if($('#allowControl'))$('#allowControl').onclick=()=>answerTakeover('/request/take-control/allow');if($('#keepControl'))$('#keepControl').onclick=()=>answerTakeover('/request/take-control/keep')}function header(){renderControlLease();if(connectionState!=='SYNCHRONISED'){return}let active=S&&(['STARTING','RACING','PAUSED','RESTARTING'].includes(S.lifecycle)||S.finishDisplay?.active);$('#head').classList.toggle('hide',!!active);if(!active){if(S?.lifecycle==='FINISHED'&&!S.finishDisplay?.active&&(V==='results'||S.resultSealed)){$('#status').textContent='RESULTS';$('#reason').textContent='';return}$('#status').textContent=P?.startable?(canControl()?'READY':'RACE DIRECTOR REQUIRED'):'NOT READY';$('#reason').textContent=P?.startable?'':readyText()}}function canControl(){return C?.isMaster}async function makeDirector(){await takeControl();render()}function home(){const blocked=specialMode(P.mode)?runBlock():'';let d=P.mode==='DRAG'?'SPORTSMAN · SIMULATED':P.mode==='TIMED_STAGE'?lapWord(P.lapTarget)+' · SIMULATED':P.mode==='ENDURANCE'?`${P.durationMinutes} MINUTES`:P.mode==='OPEN_PRACTICE'?'OPEN SESSION':`${P.lapTarget} LAPS`;A.innerHTML=`<section class="hero"><div class="eye">${P.startable&&!blocked?'READY TO RACE':'NOT READY'}</div><h1>${P.mode==='TIMED_STAGE'?'RALLY · LOOP':name(P.mode)}</h1><div class="muted">${d}</div></section><div class="grid"><section class="card"><h2>Race Entries</h2><div class="entries">${pe()}</div></section><section class="card">${canControl()?`<button class="btn primary big" id="start">${busy?'STARTING…':'START'}</button>`:'<button class="btn primary big" id="makeDirector">MAKE RACE DIRECTOR</button>'}<button class="link" id="change">Change Race</button><p class="muted">${blocked||(P.startable?'':'FIX · '+readyText())}</p></section></div>`;if($('#start')){$('#start').disabled=!!blocked||busy||setupRunning||!!setupDesired||!P.startable;$('#start').onclick=()=>req('/request/start',{})}if($('#makeDirector'))$('#makeDirector').onclick=makeDirector;$('#change').onclick=()=>{V='setup';render()}}let setupDesired=null,setupRunning=false,setupError='',numericTimers={};
function proposalCandidate(p){return{mode:p?.mode||'LAP_RACE',lapTarget:Number(p?.lapTarget||0),durationMinutes:Number(p?.durationMinutes||1),finishPolicy:fp(p?.finishBehaviour)}}
function candidateEqual(a,b){return !!a&&!!b&&a.mode===b.mode&&Number(a.lapTarget)===Number(b.lapTarget)&&Number(a.durationMinutes)===Number(b.durationMinutes)&&Number(a.finishPolicy)===Number(b.finishPolicy)}
function displayCandidate(){return setupDesired||proposalCandidate(P)}
function proposalFromCandidate(c){return{mode:c.mode,lapTarget:Number(c.lapTarget||0),durationMinutes:Number(c.durationMinutes||1),finishPolicy:Number(c.finishPolicy||0),proposalRevision:Number(P?.proposalRevision||0)}}function refreshSetupStart(){const b=$('#start');if(!b)return;b.disabled=busy||setupRunning||!!setupDesired||!C?.isMaster||!P?.startable;b.textContent=setupRunning||setupDesired?'UPDATING…':P?.mode==='DRAG'?'START TREE':'START';
 if(specialMode(P?.mode)){
  const reason=runBlock();
  if(reason)b.disabled=true;
  if($('#runBlock'))$('#runBlock').textContent=P.mode==='DRAG'||repeatMode===P.mode?'':reason;
 }
 if($('#repeatCue'))$('#repeatCue').hidden=repeatMode!==P?.mode||!modeReason(P.mode)}
function applyProposal(next){
 if(!next)return false;
 const nextEpoch=String(next.controllerEpoch??'');
 const currentEpoch=proposalEpoch===null?null:String(proposalEpoch);
 if(retiredProposalEpochs.has(nextEpoch))return false;
 if(P&&currentEpoch===nextEpoch){
  const nr=Number(next.proposalRevision||0),cr=Number(P.proposalRevision||0);
  if(nr<cr)return false;
 }else if(P&&currentEpoch!==nextEpoch){
  retiredProposalEpochs.add(currentEpoch);
  setupDesired=null;
  setupError='';
  setupRenderedRevision=null;
  setupEpochToken++;
  for(const key of Object.keys(numericTimers||{})){if(numericTimers[key])clearTimeout(numericTimers[key]);numericTimers[key]=null}
 }
 if(P&&JSON.stringify(P.supportedModes)!==JSON.stringify(next.supportedModes))setupRenderedRevision=null;
 P=next;
 proposalEpoch=nextEpoch;
 return true
}
async function freshProposal(){try{const next=await G('/proposal');return applyProposal(next)?next:P}catch(e){return null}}
async function waitSetupResult(id){for(let i=0;i<50;i++){await new Promise(r=>setTimeout(r,100));try{const x=await G('/request-result?correlationId='+id);if(x)return x}catch(e){}}return{result:'REJECTED',reason:'REQUEST_TIMEOUT'}}
async function submitSetupCandidate(candidate,revision){const id=corr++;const traceId=diagnosticTraceId();diagnosticAction('SETUP',id,traceId);let r;try{r=await fetch('/request/setup',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({correlationId:id,diagnosticTraceId:traceId,mode:candidate.mode,lapTarget:Number(candidate.lapTarget||0),durationMinutes:Number(candidate.durationMinutes||0),finishPolicy:Number(candidate.finishPolicy||0),proposalRevision:Number(revision||0)})})}catch(e){return{result:'REJECTED',reason:'REQUEST_FAILED'}}if(r.status!==202)return{result:'REJECTED',reason:'REQUEST_NOT_ACCEPTED'};return waitSetupResult(id)}
async function drainSetup(){if(setupRunning)return;setupRunning=true;setupError='';if(V!=='setup')render();let restoreSetup=false;const epochToken=setupEpochToken;try{while(setupDesired&&epochToken===setupEpochToken){const desired={...setupDesired};const base=await freshProposal();if(epochToken!==setupEpochToken||!base)break;const candidate={...proposalCandidate(base),...desired};const outcome=await submitSetupCandidate(candidate,base.proposalRevision);if(epochToken!==setupEpochToken)break;const accepted=outcome.result==='ACCEPTED';const latest=await freshProposal();if(epochToken!==setupEpochToken)break;if(accepted&&latest&&candidateEqual(proposalCandidate(latest),candidate)){if(setupDesired&&candidateEqual(setupDesired,desired))setupDesired=null;setupError='';if(V==='setup'&&S?.lifecycle==='READY')setupRenderedRevision=Number(latest.proposalRevision||0)}else if(!accepted){if(latest)setupDesired=null;setupError=outcome.reason||'P&P rejected that setup change';if(setupDesired&&candidateEqual(setupDesired,desired))setupDesired=null;restoreSetup=true;note(setupError)}else{if(latest&&setupDesired&&candidateEqual(setupDesired,desired))setupDesired=null;setupError='P&P proposal changed; retrying the current setup';}if(restoreSetup||V!=='setup'||S?.lifecycle!=='READY')render();restoreSetup=false}}finally{setupRunning=false;refreshSetupStart();if(V!=='setup'||S?.lifecycle!=='READY')render()}}function change(patch,defer){const base=displayCandidate();const next={...base,...patch};if(specialMode(next.mode)){next.durationMinutes=1;next.finishPolicy=0;next.lapTarget=next.mode==='DRAG'?0:patch.mode?1:next.lapTarget}else if(patch.mode&&specialMode(base.mode)){next.lapTarget=next.lapTarget||1}if(next.mode==='ENDURANCE'&&next.finishPolicy===2)next.finishPolicy=1;if(candidateEqual(base,next)){if(setupDesired&&!defer&&!setupRunning)drainSetup();return}setupDesired=next;setupError='';if(V==='setup'&&!patch.mode){const b=$('#start');if(b){b.disabled=true;b.textContent='UPDATING…'}}else render();if(!defer)drainSetup()}
let repeatMode='';
function specialMode(mode){return mode==='TIMED_STAGE'||mode==='DRAG'}
function modeReason(m){
 const option=P.supportedModes?.find(x=>x.mode===m);
 if(!option?.available){
  if(option?.gate==='ARM_REQUIRED')return 'Await external simulator ARM';
  if(option?.gate==='RACER_REQUIRED')return 'Assign a racer to lane 1';
  if(option?.gate==='MAPPING_REQUIRED')return m==='DRAG'?'Requires Sensor 1 start and Sensor 2 finish':'Requires a mapped S/F sensor';
  return 'Not available on this controller';
 }
 return '';
}
function runBlock(){
 const reason=modeReason(P.mode);
 if(reason)return reason;
 if(!C?.isMaster)return 'Race Director control required';
 if(P.mode==='DRAG'&&S?.run?.staging!==2)return ['Move forward to stage','Roll back'][S?.run?.staging]||'Awaiting staging';
 if(!P.startable)return P.readinessContext?.code==='CAPABILITY_UNAVAILABLE'?'Check required sensors':readyText()||'Awaiting controller readiness';
 return '';
}
function mb(m,l){
 const reason=specialMode(m)?modeReason(m):P.supportedModes?.some(x=>x.mode===m&&x.available)?'':'Not yet available';
 return `<button class="btn mode ${P.mode===m?'on':''} ${reason?'off':''}" data-m="${m}" ${reason||!C?.isMaster?'disabled':''}>${l}${reason?' · '+reason:''}</button>`;
}
function setup(){const d=displayCandidate();A.innerHTML=`<section class="hero"><div class="eye">RACE SETUP</div><h1>What are we racing?</h1></section><section class="card"><div class="modes">${mb('LAP_RACE','Lap Race')}${mb('OPEN_PRACTICE','Practice')}${mb('ENDURANCE','Endurance')}${mb('TIMED_STAGE','Timed Stage')}${mb('DRAG','Drag')}</div><div id="fields"></div><p id="runBlock" role="status"></p><p id="repeatCue" hidden>Retained setup · Await external simulator ARM and controller readiness.</p>${specialMode(d.mode)?'':'<h2>Race Entries</h2><div class="entries">'+pe()+'</div>'}<div class="actions"><button class="btn" id="back">Back</button><button class="btn primary" id="start">${setupRunning||setupDesired?'UPDATING…':'START'}</button></div>${setupRunning||setupDesired?'<p class="muted">Updating race setup…</p>':''}${setupError?`<p class="muted">${setupError}</p>`:''}</section>`;document.querySelectorAll('[data-m]:not(:disabled)').forEach(b=>b.onclick=()=>change({mode:b.dataset.m}));$('#back').onclick=()=>{V='home';render()};$('#start').disabled=busy||setupRunning||!!setupDesired||!C?.isMaster||!P.startable;$('#start').onclick=()=>req('/request/start',{});fields();refreshSetupStart();setupRenderedRevision=Number(P?.proposalRevision||0)}function numericValue(v,key){const n=Number(v),max=key==='lapTarget'?4294967295:999;return Number.isFinite(n)?Math.max(1,Math.min(max,Math.round(n))):null}
function bindNumeric(id,key){const el=$('#'+id);if(!el)return;let commitTimer=numericTimers[id];const commit=()=>{if(commitTimer){clearTimeout(commitTimer);commitTimer=null;numericTimers[id]=null}const raw=String(el.value??'').trim();if(!raw)return;const n=numericValue(raw,key);if(n===null)return;el.value=String(n);change({[key]:n})};el.oninput=()=>{if(commitTimer)clearTimeout(commitTimer);const raw=String(el.value??'').trim();if(raw){const n=numericValue(raw,key);if(n!==null)change({[key]:n},true)}commitTimer=setTimeout(commit,450);numericTimers[id]=commitTimer};el.onchange=commit;el.onblur=commit;el.onkeydown=e=>{if(e&&e.key==='Enter'){if(e.preventDefault)e.preventDefault();commit()}};el.addEventListener('wheel',e=>{if(!e||!e.deltaY)return;if(e.preventDefault)e.preventDefault();if(e.deltaY<0)el.stepUp();else el.stepDown();el.oninput()},{passive:false})}
// Gina's frozen views. Only the simulated single-entry profiles are exposed.
function runRacer(){
 const entry=typeof P!=='undefined' && P?.entries?.[0];
 const el=$('#runRacer');
 if(el) el.textContent=entry?.name||(entry?.mugId?'MUG '+entry.mugId:'—');
}
function specialFields(d,b){
 const drag=d.mode==='DRAG';
 b.innerHTML=drag?`
 <div class="frozenDrag"><div class="eyebrow">Race setup · SIMULATED</div><h1>Drag</h1>
 <div class="grid"><section class="panel"><h2>Racer</h2><b id="runRacer"></b>
 <h2>Base two-sensor mapping</h2><svg class="track" viewBox="0 0 360 100" role="img" aria-label="Single lane: Sensor 1 start and Sensor 2 finish"><path class="road" d="M20 50 H340"/><path class="sensor" d="M90 26 V75 M300 26 V75"/><rect x="54" y="43" width="24" height="14" rx="3" fill="#58e799"/><text x="58" y="20">START</text><text x="267" y="20">FINISH</text><text x="58" y="92">Sensor 1</text><text x="267" y="92">Sensor 2</text></svg></section>
 <section class="panel"><h2>Drag setup</h2><div class="fields"><label>Start tree<select disabled><option>Sportsman</option></select></label></div>
 </section></div><div class="dragLayout"><div id="stageTree"></div>
 <section class="panel dragTime"><h2 id="stageCue"></h2></section></div></div>`:`
 <div class="frozenTimed_Stage"><div class="eyebrow">Race setup · SIMULATED</div><h1>Timed Stage</h1>
 <div class="panel"><div class="fields"><label>Initial geometry<select disabled><option>Loop</option></select></label>
 <label>Format<select disabled><option>Single Stage</option></select></label>
 <label>Timed laps <input id="loopLaps" type="number" min="1" max="16"></label></div>
 <svg class="diagram" viewBox="0 0 360 105" role="img" aria-label="Circuit, car behind start finish"><path d="M100 23 H285 Q330 23 330 53 Q330 83 285 83 H75 Q30 83 30 53 Q30 23 75 23 H100" fill="none" stroke="#667c91" stroke-width="16"/><path d="M100 13 V93" stroke="#ffcf20" stroke-width="4"/><rect x="65" y="16" width="20" height="14" rx="3" fill="#58e799"/><text x="80" y="102" fill="white" font-size="12">S/F</text></svg><p><b id="runRacer"></b> · One attempt · Warning only · First crossing starts timing</p></div></div>`;
 runRacer();
 if(drag) updateStaging();
 else {
  const laps=$('#loopLaps');laps.value=d.lapTarget;
  laps.disabled=!C?.isMaster;
  laps.onchange=()=>change({lapTarget:Math.max(1,Math.min(16,Math.round(Number(laps.value)||1)))});
 }
}
function updateStaging(){
 const gate=typeof P!=='undefined'&&P?.mode==='DRAG'?modeReason('DRAG'):'';
 const staging=gate?undefined:S?.run?.staging;
 const blocked=staging===2&&typeof P!=='undefined'&&P?.mode==='DRAG'?runBlock():'';
 $('#stageCue').textContent=gate||blocked||['MOVE FORWARD TO STAGE','ROLL BACK','READY'][staging]||'Awaiting staging';
 if($('#stageTree')) $('#stageTree').innerHTML=dragTree({staging});
}
function stageClock(us,precise=true){
 if(!Number.isFinite(us)||us<0)return '—';
 const ticks=precise?Math.round(us/10000):Math.floor(us/10000);
 const pair=n=>String(n).padStart(2,'0');
 return pair(Math.floor(ticks/6000))+':'+pair(Math.floor(ticks/100)%60)+(precise?'.'+pair(ticks%100):'');
}
function stageLights(f){return '<div class="lights" aria-label="Authoritative simulated start signal">'+Array.from({length:5},(_,i)=>'<i class="lamp '+(f.go?'go':i<(f.reds||0)?'red':'')+'"></i>').join('')+'</div>';}
function dragTree(r){
 const lamps=()=>['PRE-STAGE','STAGE','AMBER 1','AMBER 2','AMBER 3','GREEN','RED'].map((label,i)=>({
  label,dormant:i===0,on:i===1&&r.staging===1?'#fff5ad':
   i>=2&&i<=4&&(r.light===4||r.light===i-1)?'#ffb000':
   i===5&&r.light===5&&!r.red?'#45d477':i===6&&(r.red||r.light===6)?'#ff4850':'#28313b'
 }));
 return '<section class="panel tree"><h2>'+'Sportsman'+' Christmas Tree</h2>'+lamps().map(l=>'<div class="treeLine '+(l.dormant?'dormant':'')+'"><span>'+l.label+(l.dormant?' · REU required':'')+'</span><i aria-label="'+l.label+' '+(l.on==='#28313b'?'unlit':'lit')+'" style="background:'+l.on+'"></i></div>').join('')+'</section>'
}
function specialRun(){
 const keepReview=$('#reviewFacts')?.open,keepTrap=$('#trapFacts')?.open;
 const r=S.run,drag=S.sessionMode==='DRAG',seconds=us=>Number.isFinite(us)?(us/1e6).toFixed(2)+' s':'—';
 const held=!drag&&S.lifecycle==='RACING'&&r.launched&&r.splitHeld&&r.splits>0&&
  Number.isFinite(r.lastSplitUs)&&r.lastSplitUs>0&&!r.sealed&&!r.warning&&!r.dnf;
 const title=S.lifecycle==='FAULTED'?'TIMING FAULT':drag?
  (r.red?(r.sealed?'RED LIGHT':'RED LIGHT · RUN'):r.sealed?'RESULT':r.launched?'RUN':r.light===5?'GO':'START SEQUENCE'):
  r.dnf?'DNF':r.warning?'FALSE START':r.sealed?'FINISHED':held?'LATEST SPLIT':r.launched?'RUNNING':S.lifecycle==='STARTING'?'START SEQUENCE':'GO · ARMED';
 const rows=Array.isArray(r.splitUs)?r.splitUs.slice(0,r.splits).map((us,i)=>[i+1,us]):
  r.splits?[[r.splits,r.lastSplitUs]]:[];
 const reaction=r.launched?(r.reactionUs>=0?'+':'')+seconds(r.reactionUs):'—';
 const controls=C?.isMaster?`<div class="actions result-actions">
  ${r.warning?'<button class="primary" id="rearm">CONFIRM CAR POSITION · RESTART COUNTDOWN</button>':''}
  ${r.sealed&&drag?'<button class="primary" id="againRun">RACE AGAIN</button>':''}
  ${r.sealed&&!drag?'<button class="primary" id="reviewRun">RUN REVIEW</button>':''}
  <button id="leaveRun">${r.sealed?'New setup':'End run'}</button></div>`:'';
 const p=S.startPresentation||{};
 A.innerHTML=drag?`<div class="frozenDrag"><div class="main">
  <div class="eyebrow">Drag · <span id="runRacer"></span> · SIMULATED</div><h1>${title}</h1>
  <div class="dragLayout ${r.red?'redLayout':''}">${dragTree(r)}
  <section class="panel dragTime ${r.red?'redState':''} ${r.sealed?'resultState':''}">
  ${r.red?'<div class="redHero">RED LIGHT</div>':''}
  ${!r.launched&&!r.sealed&&r.light!==5?`<h2>${title}</h2><p>Watch the Christmas Tree.</p>`:`
  <div class="eyebrow">ELAPSED TIME (ET)</div><div class="bigET">${r.launched?seconds(r.elapsedUs):'—'}</div>
  <p>REACTION <span class="metric">${reaction}</span></p>`}
  ${r.sealed?'<p>AVG SPEED <span class="metric">—</span></p><p class="locked">TRAP SPEED — REU required</p><details id="trapFacts"><summary>Why is trap speed unavailable?</summary>The REU Drag Sensor Pack adds the extra finish beam required to measure trap speed.</details>':''}</section></div>${controls}</div></div>`:
  `<div class="frozenTimed_Stage"><div class="main"><div class="eyebrow">Rally · Stage 1 of 1 · SIMULATED</div>
  <h1>Loop · <span id="runRacer"></span></h1><div class="grid"><div class="panel">
  <div class="status ${r.warning||r.dnf?'danger':title==='GO · ARMED'?'green':''}">${title}</div>
  <p class="muted">Attempt 1 of 1 · Track S/F</p>${stageLights({go:p.green,reds:p.redLightsLit})}
  <div class="clock">${r.dnf?'—':held?stageClock(r.lastSplitUs):stageClock(r.elapsedUs,!!r.sealed)}</div>
  ${held?'<p>Completed split held. Live clock continues.</p><p class="muted">Hold 3 seconds · exact split retained below</p>':''}
  ${r.warning?'<span class="badge">warning · —</span>':''}<p>Lap ${r.splits} / ${S.lapTarget}</p>
  ${r.sealed&&!r.dnf?`<p>Penalty ${seconds(r.penaltyUs)}</p><h2>Adjusted ${stageClock(r.adjustedUs)}</h2>`:''}
  ${controls}</div><div class="panel"><h2>Stage splits</h2>
  <div class="tablewrap"><table><thead><tr><th>Lap</th><th class="num">Split</th><th class="num">Best</th></tr></thead>
  <tbody>${rows.map(([lap,us])=>`<tr><td>${lap}</td><td class="num">${stageClock(us)}</td><td class="num">—</td></tr>`).join('')}</tbody></table></div>
  <details id="reviewFacts"><summary>Run review</summary>${r.dnf?'DNF':r.sealed?'Raw '+stageClock(r.rawUs)+' · Adjusted '+stageClock(r.adjustedUs):'Await finish'}</details></div></div></div></div>`;
 runRacer();
 if(keepReview&&$('#reviewFacts'))$('#reviewFacts').open=true;
 if(keepTrap&&$('#trapFacts'))$('#trapFacts').open=true;
 if($('#reviewRun'))$('#reviewRun').onclick=()=>{const facts=$('#reviewFacts');facts.open=true;facts.scrollIntoView()};
 if($('#againRun'))$('#againRun').onclick=()=>destruct('/request/end-race','/request/end-race/confirm','Retain setup and return to staging for external ARM',true);
 if($('#rearm'))$('#rearm').onclick=()=>destruct('/request/restart-race','/request/restart-race/confirm','Car repositioned');
 if($('#leaveRun'))$('#leaveRun').onclick=()=>destruct('/request/end-race','/request/end-race/confirm','End run and return to setup');
}
function fields(){const d=displayCandidate();let b=$('#fields');if(specialMode(d.mode))return specialFields(d,b);if(d.mode==='OPEN_PRACTICE')b.innerHTML='<div class="form"><label>Practice type</label><b>OPEN</b></div><p class="muted">No time limit. End the session when finished.</p>';else if(d.mode==='ENDURANCE')b.innerHTML=`<div class="form"><label>Duration</label><input id="duration" type="number" min="1" max="999" step="1" value="${d.durationMinutes}"> minutes</div><div class="form"><label>At zero</label><select id="finish"><option value="0" ${Number(d.finishPolicy)===0?'selected':''}>Stop at zero</option><option value="1" ${Number(d.finishPolicy)===1?'selected':''}>Finish current lap</option></select></div>`;else b.innerHTML=`<div class="form"><label>Race distance</label><input id="laps" type="number" min="1" max="4294967295" step="1" value="${d.lapTarget}"> laps</div><div class="form"><label>Winner finishes</label><select id="finish"><option value="0" ${Number(d.finishPolicy)===0?'selected':''}>All stop when winner finishes</option><option value="1" ${Number(d.finishPolicy)===1?'selected':''}>Others finish current lap</option><option value="2" ${Number(d.finishPolicy)===2?'selected':''}>Others complete total laps</option></select></div>`;bindNumeric('duration','durationMinutes');bindNumeric('laps','lapTarget');if($('#finish'))$('#finish').onchange=()=>change({finishPolicy:+$('#finish').value})}function pod(){let p=S.startPresentation||{},n=5,lit=+p.redLightsLit||0,phase=p.phase||'NONE',green=!!p.green;let rs=Array.from({length:n},(_,i)=>{let c=green?'green on':i<lit?'red on':'';return`<i class="lamp ${c}"></i>`}).join(''),label=S.finishDisplay?.active?'FINISHED':phase==='RESUME_COUNTDOWN'?'RESUMING':phase==='COUNTDOWN'?'STARTING':phase==='GO'?'GO':S.lifecycle;return`<div class="pod"><div class="lamps">${rs}</div><div class="podstate">${label}</div></div>`}function gap(e){if(e.gapKind==='TIME')return`+${(+e.gapTimeUs/1e6).toFixed(2)} s`;if(e.gapKind==='LAPS')return`+${+e.gapLaps} L`;return'—'}function race(){let pr=S.sessionMode==='OPEN_PRACTICE',en=S.sessionMode==='ENDURANCE';const resumeCountdown=S.startPresentation?.phase==='RESUME_COUNTDOWN';const displayDuration=S.lifecycle==='STARTING'&&en&&!resumeCountdown&&Number(S.durationMinutes)>0?Number(S.durationMinutes)*60000000:S.remainingDuration;let rows=(S.entries||[]).map(e=>pr?`<div class="tr"><b>Lane ${e.lane} · Racer ${e.mugId??'—'}</b><div>${e.laps}</div><div>${sec(e.lastLapTime)}</div><div>${sec(e.bestLapTime)}</div></div>`:`<div class="tr"><div>${e.position||'—'}</div><b>Lane ${e.lane} · Racer ${e.mugId??'—'}</b><div>${en?e.laps:`${e.laps} / ${S.lapTarget}`}</div><div>${sec(e.lastLapTime)}</div><div>${sec(e.bestLapTime)}</div><div>${gap(e)}</div></div>`).join('');let th=pr?'<div class="tr th"><div>LANE / RACER</div><div>LAPS</div><div>LAST</div><div>BEST</div></div>':'<div class="tr th"><div>POSITION</div><div>LANE / RACER</div><div>'+(en?'LAPS':'PROGRESS')+'</div><div>LAST</div><div>BEST</div><div>GAP</div></div>';A.innerHTML=`<section class="race ${pr?'practice':''}">${pod()}${en?`<div class="clock">${clock(displayDuration)}</div>`:''}<div class="bar"><b>${pr?'OPEN PRACTICE':en?'ENDURANCE · '+(S.finishBehaviour==='COMPLETE_CURRENT_LAP'?'FINISH CURRENT LAP':'STOP AT ZERO'):'LAP RACE'}</b><div>${S.lifecycle==='RACING'&&!S.finishDisplay?.active?'<button class="btn" id="pause">'+(busy?'PAUSING…':'PAUSE')+'</button>':''}${S.finishDisplay?.active?'<button class="btn primary" id="skip">RESULTS ›</button>':''}</div></div><div class="table">${th}${rows}</div></section>`;if(en&&S.finishBehaviour==='COMPLETE_CURRENT_LAP'&&Number(S.overtime||0)>0){A.insertAdjacentHTML('beforeend','<div class="status">Overtime: '+overtimeClock(S.overtime)+'</div>');}if($('#pause'))$('#pause').onclick=()=>req('/request/pause');if($('#skip'))$('#skip').onclick=()=>req('/request/skip-finish-display')}
function paused(){const practice=S.sessionMode==='OPEN_PRACTICE';race();$('#overlay').innerHTML=`<div class="overlay"><div class="dialog"><h2>RACE PAUSED</h2><div class="actions"><button class="btn primary" id="resume">RESUME</button><button class="btn" id="restart">RESTART</button>${practice?'<button class="btn" id="endPractice">END PRACTICE</button>':'<button class="btn" id="abandon">ABANDON</button>'}</div></div></div>`;$('#resume').onclick=()=>req('/request/resume');$('#restart').onclick=()=>destruct('/request/restart-race','/request/restart-race/confirm','Restart race');if($('#endPractice'))$('#endPractice').onclick=()=>req('/request/end-session');if($('#abandon'))$('#abandon').onclick=()=>destruct('/request/end-race','/request/end-race/confirm','Abandon race')}async function destruct(a,b,l,repeat=false){if(!confirm(`${l}?`))return;if(S.run&&specialMode(S.sessionMode)&&a==='/request/end-race'){repeatMode=repeat?S.sessionMode:'';V='setup'}let id=corr++,traceId=diagnosticTraceId();diagnosticAction(diagnosticOperationForPath(b),id,traceId);let r=await fetch(a,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({correlationId:id,diagnosticTraceId:traceId})});if(!r.ok)return note(`${l} unavailable.`);r=await fetch(b,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({correlationId:id,diagnosticTraceId:traceId})});if(r.status===202)await wait(id)}function resultTimingPending(r){return r?.mode==='LAP_RACE'&&(r.entries||[]).some(e=>Number(e.classifiedLaps||0)>0&&Number(e.bestLap||0)>0&&!(Number(e.finishDurationUs||0)>0))}
function v21DeferredSettings(){A.innerHTML='<section class="hero"><div class="eye">SETTINGS</div><h1>Settings</h1><p class="muted">Browser presentation · P&amp;P remains authoritative for the race and the built-in touchscreen.</p></section><section class="card deferred"><h2>Deferred capabilities</h2><ul><li>Audio preferences and the auxiliary display editor are deferred.</li><li>This two-lane Browser does not claim expanded-lane support.</li><li>Timed Stage and Drag are limited to armed engineering simulations.</li></ul><p class="muted">These controls are intentionally unavailable rather than simulated.</p></section>'}
function renderResults(r){
 if(selectedHistorySequence&&r.run&&specialMode(r.mode))return archivedRun(r,false);
 const endurance=r.mode==='ENDURANCE';
 const behaviour=r.finishBehaviour==='COMPLETE_CURRENT_LAP'?'Finish current lap':r.finishBehaviour==='COMPLETE_FULL_RACE_DISTANCE'?'Complete race distance':'Stop at zero';
 const rows=(r.entries||[]).map(e=>{
  const classified=Number(e.classifiedLaps||0);
  const progress=r.mode==='LAP_RACE'&&Number(r.lapTarget||0)?`${classified} / ${Number(r.lapTarget)}`:`${lapWord(Number(e.laps||0))} · ${classified} classified`;
  const time=e.finishDurationUs?sec(e.finishDurationUs):'—';
  const gap=Number(e.lapsBehind||0)?`+${Number(e.lapsBehind)} ${Number(e.lapsBehind)===1?'lap':'laps'}`:'—';
  return `<div class="result"><b>${e.tied?'=':''}${e.rank}</b><b>${e.name||`MUG ${e.mugId??'—'}`} · Lane ${e.lane}</b><div>${progress}${e.lapPenalty?' · penalty '+e.lapPenalty:''}</div><div>${time}</div><div>${sec(e.bestLap)}</div><div>${gap}</div></div>`;
 }).join('');
 const session=endurance
  ? `<div class="muted">${r.durationMinutes} min · ${behaviour}${r.overtime?` · Overtime ${overtimeClock(r.overtimeUs)}`:''}</div>`
  : `<div class="muted">Fastest Lap · ${sec(r.fastestLap)}</div>`;
 A.innerHTML=`<section class="hero"><div class="eye">RESULTS</div><h1>${name(r.mode)}</h1>${session}</section><section class="card"><div class="result muted"><div>POSITION</div><div>LANE/RACER</div><div>PROGRESS</div><div>TIME</div><div>BEST</div><div>GAP</div></div>${rows}<div class="actions"><button class="btn" id="details">DETAILS</button><button class="btn" id="history">HISTORY</button>${selectedHistorySequence?'':'<button class="btn primary" id="again">RACE AGAIN</button>'}</div><div id="extra"></div></section>`;
 if($('#again'))$('#again').onclick=()=>req('/request/race-again');
 $('#details').onclick=()=>{detailsData=null;detailsDataKey=null;V='details';render()};
 $('#history').onclick=()=>{historyData=null;V='history';render()}
}
function emptyResults(message){
 A.innerHTML='<section class="hero"><div class="eye">RESULTS</div><h1>Results</h1></section><section class="card"><p id="resultsMessage" class="muted"></p><button class="btn" id="history">HISTORY</button></section>';
 $('#resultsMessage').textContent=message;
 $('#history').onclick=()=>{historyData=null;V='history';render()};
}
async function results(){
 let key=selectedHistorySequence||0;
 if(!selectedHistorySequence&&S?.lifecycle==='FINISHED'&&!S?.persistenceFault&&S?.persistencePending){
  A.innerHTML='<section class="hero"><div class="eye">RESULTS</div><h1>Saving result…</h1><div class="muted">Preparing the committed result and lap times.</div></section>';
  return;
 }
 if(resultData&&resultDataKey===key){
  if(!resultTimingPending(resultData)){renderResults(resultData);return}
  resultData=null;resultDataKey=null;resultDataHistorySequence=null;
 }
 let q=selectedHistorySequence?`?sequence=${key}`:'';
 try{
  let r=null;
  for(let attempt=0;attempt<8;attempt++){
   r=await G('/results'+q);
   if(!resultTimingPending(r)||attempt===7)break;
   await new Promise(resolve=>setTimeout(resolve,125));
  }
  if(V!=='results'||key!==(selectedHistorySequence||0))return;
  if(!r?.sealed){resultData=null;resultDataKey=null;return emptyResults('No completed result is available.')}
  resultData=r;resultDataKey=key;resultDataHistorySequence=Number(S?.historySequence||0);renderResults(r)
 }catch(e){if(V==='results'&&key===(selectedHistorySequence||0)){resultData=null;resultDataKey=null;emptyResults(e.status===261?'No completed result is available.':'Results are unavailable.')}}
}
function simpleView(title,body){if(title==='Settings'){return settingsPage()}A.innerHTML=`<section class="hero"><div class="eye">${title.toUpperCase()}</div><h1>${title}</h1></section><section class="card"><p class="muted">${body}</p></section>`}
 let networkRefreshTimer=0,networkRefreshDeadline=0,networkConnectPendingUntil=0,networkScanPendingUntil=0,networkDraftSsid='',networkDraftPassword='',networkDraftActive=false,networkObservedControl=null,networkStatusRequest=0;
 function networkFormEditing(){const active=document.activeElement;return !!active&&(active.id==='networkSsid'||active.id==='networkPassword')}
 function scheduleNetworkRefresh(scanRunning,staConnecting,force){
   if(force)networkRefreshDeadline=Date.now()+15000;
  if(networkRefreshTimer){clearTimeout(networkRefreshTimer);networkRefreshTimer=0}
   if(scanRunning||staConnecting||Date.now()<networkRefreshDeadline){
    networkRefreshTimer=setTimeout(()=>{networkRefreshTimer=0;if($('#networkScan'))networkPage()},500)
  }
}
let networkMutationInFlight=false;
async function sendNetworkMutation(path,options={method:'POST'}){
  if(networkMutationInFlight||!C?.isMaster||!C?.ownerConnected)return null;
  networkMutationInFlight=true;
  for(const id of ['networkConnect','networkReconnect','networkDisconnect','networkForget','networkScan']){
    const button=$('#'+id);if(button)button.disabled=true;
  }
  try{return await fetch(path,options)}
  catch(e){note('Network request unavailable.');return null}
  finally{networkMutationInFlight=false;if(V==='network')void networkPage(true)}
}
async function networkPage(force=false){
  V='network';rememberView();viewPinned=true;
  const request=++networkStatusRequest;
  const existingSsid=$('#networkSsid'),existingPassword=$('#networkPassword');
  if(existingSsid){networkDraftSsid=existingSsid.value;networkDraftPassword=existingPassword?.value||'';networkDraftActive=true}
  let n;
  try{n=await G('/network/status')}catch(e){n=null}
  if(V!=='network'||request!==networkStatusRequest)return;
  const v=n||{},ap=v.ap||{},sta=v.sta||{},mdns=v.mdns||{},scan=v.scan||{};
  const complete=scan.state==='COMPLETE'&&Array.isArray(scan.networks)&&scan.count===scan.networks.length;
  const networks=complete?scan.networks:[];
  if(scan.state==='COMPLETE'||scan.state==='UNAVAILABLE')networkScanPendingUntil=0;
  const scanPending=Date.now()<networkScanPendingUntil,scanBusy=scan.state==='QUEUED'||scan.state==='RUNNING'||scanPending;
  // The display role is not enough for a radio-changing request: this exact
  // Browser must also have the live SSE-backed Race Director lease.
  const control=!!C?.isMaster&&!!C?.ownerConnected;
  const canMutate=control&&!networkMutationInFlight&&sta.state!=='CONNECTING';
  if(networkObservedControl!==control){networkObservedControl=control;diagnosticObservation('network_control_state',{detail:control?1:0});}
  const scanFeedback=scanBusy?'Scanning for available networks…':complete?`${networks.length} network${networks.length===1?'':'s'} found.`:scan.state==='UNAVAILABLE'||scan.state==='COMPLETE'?'Scan unavailable. Try again.':'Press SCAN to search.';
  const connectPending=Date.now()<networkConnectPendingUntil&&!sta.connected&&(!sta.lastFailure||sta.lastFailure==='NONE');
   const staState=connectPending?'CONNECTING':(sta.state|| (sta.connected?'CONNECTED':'DISCONNECTED'));
  if(!force&&networkFormEditing()&&$('#networkAuthority')?.dataset.connected===String(control)){scheduleNetworkRefresh(scanBusy,sta.state==='CONNECTING'||connectPending,false);return}
  const reconnectButton=sta.configured&&!sta.connected?`<button class="btn primary" id="networkReconnect" ${canMutate?'':'disabled'}>RECONNECT</button>`:'';
  const disconnectButton=sta.connected?`<button class="btn" id="networkDisconnect" ${canMutate?'':'disabled'}>DISCONNECT</button>`:'';
  const configureLabel=sta.connected?'CHANGE NETWORK':'CONNECT';
  A.innerHTML=`<section class="hero"><div class="eye">ADVANCED · DIAGNOSTICS · NETWORK</div><h1>Network</h1><p class="muted">The direct P&amp;P access point remains available while a house connection is attempted.</p></section><section class="card"><h3>P&amp;P AP</h3><p class="muted" id="networkApSummary"></p><h3>External Wi-Fi</h3><p class="muted" id="networkStaSummary"></p><p class="muted" id="networkMdnsSummary"></p><div class="form"><label for="networkSsid">SSID</label><input id="networkSsid" autocomplete="off" value=""></div><div class="form"><label for="networkPassword">Password for ${configureLabel.toLowerCase()}</label><input id="networkPassword" type="password" autocomplete="new-password" value=""></div><div class="actions">${reconnectButton}<button class="btn${sta.connected?'':' primary'}" id="networkConnect" ${canMutate?'':'disabled'}>${configureLabel}</button>${disconnectButton}<button class="btn" id="networkForget" ${canMutate?'':'disabled'}>FORGET NETWORK</button></div><p class="muted" id="networkAuthority"></p><p class="muted">Bench-only setup: the direct AP is open and credentials use local HTTP. Use a protected, isolated guest or test network; production provisioning remains separately reviewed.</p><h3>Available networks</h3><button class="btn" id="networkScan" ${(canMutate&&!scanBusy)?'':'disabled'}>${scanBusy?'SCANNING…':'SCAN'}</button><p id="networkScanFeedback" class="muted">${scanFeedback}</p><div id="networkResults"></div><div class="actions"><button class="btn" id="networkBack">BACK</button></div></section>`;
  const ssidInput=$('#networkSsid'),passwordInput=$('#networkPassword');
  $('#networkApSummary').textContent=(ap.started?'Available':'Unavailable')+' · '+(ap.ssid||'Plonk-and-Play')+' · '+(ap.ip||'—')+' · '+Number(ap.clients||0)+' clients';
  $('#networkStaSummary').textContent=(sta.configured?'Remembered network: '+(sta.ssid||'configured'):'No network configured')+' · '+staState+(sta.ip&&sta.connected?' · '+sta.ip:'');
  $('#networkMdnsSummary').textContent=(mdns.started?'mDNS: '+(mdns.host||'available'):'mDNS unavailable')+(sta.reconnectSuppressed?' · reconnect suppressed until Connect or reboot':'');
  $('#networkAuthority').textContent=control?'Control lease: this Browser':'Mutating network settings requires this Browser’s connected Race Director lease.';
  $('#networkAuthority').dataset.connected=String(control);
  const results=$('#networkResults');
  if(!networks.length){results.innerHTML='<p class="muted">No scan results.</p>'}
  else networks.forEach((x,i)=>{const row=document.createElement('div');row.className='devlane network-row';row.setAttribute('role','button');row.tabIndex=0;row.dataset.networkIndex=String(i);const title=document.createElement('b'),detail=document.createElement('div');title.textContent=x.ssid||'(hidden)';detail.className='muted';detail.textContent=String(x.rssi)+' dBm · '+(x.secure?'secured':'open');row.append(title,detail);results.appendChild(row)});
  ssidInput.value=sta.ssid||'';
  if(networkDraftActive){ssidInput.value=networkDraftSsid;passwordInput.value=networkDraftPassword}
  ssidInput.oninput=()=>{networkDraftActive=true;networkDraftSsid=ssidInput.value};
  passwordInput.oninput=()=>{networkDraftActive=true;networkDraftPassword=passwordInput.value};
  $('#networkBack').onclick=()=>diagnosticsPage();
  $('#networkScan').onclick=async()=>{let r;try{r=await sendNetworkMutation('/network/scan',{method:'POST'})}catch(e){networkScanPendingUntil=0;note('Scan unavailable.');await networkPage(true);return}if(!r)return;let outcome={};try{outcome=await r.json()}catch(e){}if(!r.ok||outcome.accepted===false){networkScanPendingUntil=0;note('Scan request rejected.');await networkPage(true);return}networkScanPendingUntil=Date.now()+15000;note('Scanning for available networks…');await networkPage(true);scheduleNetworkRefresh(true,sta.state==='CONNECTING',true)};
  document.querySelectorAll('.network-row').forEach(row=>{const choose=()=>{const ssid=networks[Number(row.dataset.networkIndex)]?.ssid||'';networkDraftActive=true;networkDraftSsid=ssid;ssidInput.value=ssid;passwordInput.focus();note(ssid?`Selected ${ssid}. Enter the password and press CONNECT.`:'Hidden network selected. Enter the SSID and password.');};row.onclick=choose;row.onkeydown=e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();choose()}}});
   const submitNetworkConnect=async(e)=>{if(e)e.preventDefault();const button=$('#networkConnect');diagnosticObservation('network_reconfigure_click',{detail:button&&!button.disabled?1:0});if(!button||button.disabled)return;const ssid=ssidInput.value;const password=passwordInput.value;if(!ssid){note('Enter or select an SSID.');return}networkDraftActive=true;networkDraftSsid=ssid;networkDraftPassword='';button.disabled=true;const r=await sendNetworkMutation('/network/connect',{method:'POST',headers:{'Content-Type':'application/json','Accept':'application/json'},body:JSON.stringify({ssid:ssid,password:password})});passwordInput.value='';if(!r)return;let outcome={};try{outcome=await r.json()}catch(e){}if(r.ok&&outcome.accepted!==false){networkConnectPendingUntil=Date.now()+15000;note('Connecting…')}else{networkConnectPendingUntil=0;note(outcome.detail?`Connection request rejected: ${outcome.detail}`:'Connection request rejected.')}await networkPage(true);if(r.ok&&outcome.accepted!==false)scheduleNetworkRefresh(false,true,true)};
  $('#networkConnect').onclick=submitNetworkConnect;
  const submitNetworkReconnect=async()=>{const button=$('#networkReconnect');if(!button||button.disabled)return;button.disabled=true;const r=await sendNetworkMutation('/network/reconnect',{method:'POST'});if(!r)return;if(r.ok){networkConnectPendingUntil=Date.now()+15000;note('Reconnecting using the remembered network…')}else{networkConnectPendingUntil=0;note('Reconnect request rejected.')}await networkPage(true);if(r.ok)scheduleNetworkRefresh(false,true,true)};
  if($('#networkReconnect'))$('#networkReconnect').onclick=submitNetworkReconnect;
  $('#networkPassword').onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();submitNetworkConnect(e)}};
  if($('#networkDisconnect'))$('#networkDisconnect').onclick=async()=>{const r=await sendNetworkMutation('/network/disconnect',{method:'POST'});if(!r)return;note(r.ok?'Disconnected.':'Disconnect rejected.');await networkPage(true)};
  $('#networkForget').onclick=async()=>{if(!confirm('Forget the remembered external network?'))return;const r=await sendNetworkMutation('/network/forget',{method:'POST'});if(!r)return;if(r.ok){networkDraftSsid='';networkDraftPassword='';networkDraftActive=false;ssidInput.value='';passwordInput.value=''}note(r.ok?'Network forgotten.':'Forget request rejected.');await networkPage(true)};
  scheduleNetworkRefresh(scanBusy,sta.state==='CONNECTING'||connectPending);
}
async function diagnosticsPage(){V='diagnostics';rememberView();viewPinned=true;let s;try{s=await G('/diag/status')}catch(e){s=null}if(V!=='diagnostics')return;const capability=s?.exportCapability||'UNAVAILABLE';const canControl=!!C?.hasMaster;const devLifecycle=Number(s?.developmentLifecycle||0);const active=devLifecycle===1||devLifecycle===2||devLifecycle===3;A.innerHTML=`<section class="hero"><div class="eye">ADVANCED · DIAGNOSTICS</div><h1>Diagnostics</h1></section><section class="card"><div class="status">${capability}</div><p class="muted">P&amp;P creates one support artifact from the available diagnostic evidence.</p><button class="btn primary" id="downloadDiagnostics" ${capability==='UNAVAILABLE'?'disabled':''}>DOWNLOAD DIAGNOSTICS</button><button class="btn" id="networkNav">NETWORK</button><h3>System Health</h3><p class="muted">${s?`Stored records: ${s.retainedRecords||0} · Storage: ${s.storageHealth}`:'Status unavailable'}</p><h3>Normal Diagnostics</h3><p class="muted">Always on · bounded · observation only</p>${canControl?`<h3>Development Diagnostics</h3><p class="muted">${active?'ACTIVE':'OFF'} · controlling SMUG only</p><button class="btn" id="developmentToggle">${active?'STOP':'START'} DEVELOPMENT LOGGING</button>`:''}</section>`;$('#networkNav').onclick=()=>networkPage();const download=$('#downloadDiagnostics');if(download)download.onclick=()=>{window.location.href='/diag/download'};const toggle=$('#developmentToggle');if(toggle)toggle.onclick=async()=>{const path=active?'/diag/session/stop':'/diag/session/start';await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({})});diagnosticsPage()}}async function practice(){if(practiceData){let r=practiceData;let rows=(r.entries||[]).map(e=>`<div class="result"><b>Racer ${e.mugId??'—'}</b><div>Lane ${e.lane}</div><div>${lapWord(e.laps)}</div><div>${sec(e.bestLap)}</div><div></div></div>`).join('');A.innerHTML=`<section class="hero"><div class="eye">PRACTICE SUMMARY</div><h1>Open Practice</h1><div class="muted">Session Fastest · ${sec(r.sessionFastestLap)}</div></section><section class="card">${rows}<div class="actions"><button class="btn primary" id="again">PRACTICE AGAIN</button><button class="btn" id="homePractice">HOME</button></div></section>`;$('#again').onclick=()=>req('/request/practice-again');$('#homePractice').onclick=()=>{practiceData=null;viewPinned=true;V='home';render()};return}try{let r=await G('/practice-summary');if(!r?.available){practiceData=null;V='home';return home()}practiceData=r;return practice()}catch(e){practiceData=null;V='home';return home()}}
async function details(){let key=selectedHistorySequence||0;if(detailsData&&detailsDataKey===key){return renderDetails(detailsData)}let q=selectedHistorySequence?`?sequence=${selectedHistorySequence}`:'';try{let d=await G('/details'+q);if(V!=='details'||key!==(selectedHistorySequence||0))return;detailsData=d;detailsDataKey=key;renderDetails(d)}catch(e){if(V!=='details'||key!==(selectedHistorySequence||0))return;detailsData=null;detailsDataKey=null;if(V==='details'){V='home';note('Details are unavailable.');home()}}}
function renderDetails(d){if(selectedHistorySequence&&d.run&&specialMode(d.mode))return archivedRun(d,true);A.innerHTML=`<section class="hero"><div class="eye">DETAILS</div><h1>Completed Session</h1></section><section class="card">${(d.entries||[]).map(e=>`<p><b>${e.name||`MUG ${e.mugId??'-'}`} · Lane ${e.lane}</b> · ${(e.records||[]).map(x=>'Lap '+x.lapNumber+' '+sec(x.lapTime)).join(' · ')||'No valid laps'}</p>`).join('')}<div class="actions"><button class="btn" id="backResults">RESULTS</button><button class="btn" id="history">HISTORY</button></div></section>`;$('#backResults').onclick=()=>{V='results';render()};$('#history').onclick=()=>{historyData=null;V='history';render()}}
async function history(){
 if(historyData)return renderHistory(historyData);
 try{const h=await G('/history');if(V!=='history')return;historyData=h;renderHistory(h)}
 catch(e){if(V!=='history')return;A.innerHTML='<section class="hero"><h1>History</h1><p class="muted">History is unavailable.</p><button class="btn" id="backResults">RESULTS</button></section>';$('#backResults').onclick=()=>{V='results';render()}}
}
let historyFilter='ALL';
const historyModes={ALL:'All',LAP_RACE:'Lap',ENDURANCE:'Endurance',TIMED_STAGE:'Rally · Loop',DRAG:'Drag · Sportsman'};
function historyTime(us){return Number.isFinite(us)?(us/1000000).toFixed(2)+' s':'—'}
function historySummary(x){
 if(x.mode==='TIMED_STAGE')return x.run.dnf?'DNF':'Adjusted '+stageClock(x.run.adjustedUs);
 if(x.mode==='DRAG')return (x.run.red?'Red light · ':'')+'ET '+historyTime(x.run.elapsedUs);
 return x.mode==='ENDURANCE'?x.durationMinutes+' min':lapWord(x.lapTarget);
}
function archivedRun(x,detail){
 if(x.sequence!==selectedHistorySequence)return emptyResults('Selected result unavailable.');
 const r=x.run,loop=x.mode==='TIMED_STAGE';
 A.innerHTML=`<div class="${loop?'frozenTimed_Stage':'frozenDrag'}"><div class="main">
  <div class="eyebrow">${detail?'DETAILS':'RESULTS'} · ${Number(x.sequence)}</div>
  <h1>${loop?'Run review':'Drag results'}</h1><section class="panel" id="runFacts"></section>
  <div class="actions"><button id="history">HISTORY</button><button id="runToggle"></button></div>
 </div></div>`;
 const facts=$('#runFacts');
 function add(parent,tag,label,cls=''){
  const el=document.createElement(tag);el.className=cls;el.textContent=label;parent.append(el);return el;
 }
 function table(labels,rows){
  const grid=add(add(facts,'div','','tablewrap'),'table','');
  const head=add(add(grid,'thead',''),'tr','');
  labels.forEach(label=>add(head,'th',label));
  const body=add(grid,'tbody','');
  for(const values of rows){
   const row=add(body,'tr','');
   values.forEach(value=>add(row,'td',value));
  }
 }
 const racer=x.entries[0].name;
 if(loop){
  add(facts,'h2',racer+' · Loop');
  add(facts,'p','Stage '+r.stage+' · Attempt '+r.attempt);
  if(r.dnf)add(facts,'div','DNF','status danger');
  else{
   const fields=add(facts,'div','','fields');
   add(add(fields,'div','Raw time'),'div',stageClock(r.rawUs),'clock');
   add(add(fields,'div','Penalty'),'h2',historyTime(r.penaltyUs));
   add(add(fields,'div','Adjusted time'),'h2',stageClock(r.adjustedUs));
   if(detail)table(['Lap','Split','Best'],r.splitsUs.map((us,i)=>[i+1,stageClock(us),'—']));
  }
 }else{
  table(['Run','MUG','Status','Reaction','ET','Avg speed'],[[x.sequence,racer,
   r.red?'RED LIGHT':'FINISHED',(r.reactionUs>=0?'+':'')+historyTime(r.reactionUs),historyTime(r.elapsedUs),'—']]);
  if(detail)add(facts,'p','Sportsman · Trap speed — REU required','locked');
 }
 $('#history').onclick=()=>{historyData=null;V='history';render()};
 $('#runToggle').textContent=detail?'RESULTS':'DETAILS';
 $('#runToggle').onclick=()=>{V=detail?'results':'details';render()};
}
function renderHistory(h){
 const unavailable=h.degraded||h.unreadableEntries>0;
 const rows=h.entries||[];
 const modes=Object.keys(historyModes).filter(m=>m==='ALL'||rows.some(x=>x.mode===m));
 if(!modes.includes(historyFilter))historyFilter='ALL';
 A.innerHTML='<section class="hero"><div class="eye">HISTORY</div><h1>Completed Sessions</h1></section><section class="card"><label>Mode <select id="historyMode"></select></label>'+
  (unavailable?'<p>Some History could not be read.</p>':'')+
  '<div id="historyRows"></div><div class="actions"><button class="btn" id="backResults">RESULTS</button></div></section>';
 const filter=$('#historyMode');
 for(const m of modes)filter.add(new Option(historyModes[m],m));
 filter.value=historyFilter;filter.onchange=()=>{historyFilter=filter.value;renderHistory(h)};
 for(const x of rows){
  if(historyFilter!=='ALL'&&historyFilter!==x.mode)continue;
  const b=document.createElement('button');b.className='btn historyItem';b.dataset.sequence=x.sequence;
  const racers=(x.entries||[]).map(e=>(e.name||'MUG '+e.mugId)+' / Lane '+e.lane);
  b.textContent=['Race '+x.sequence,specialMode(x.mode)?historyModes[x.mode]:name(x.mode),historySummary(x),...racers].join(' · ');
  b.onclick=()=>{selectedHistorySequence=Number(x.sequence);resultData=null;resultDataKey=null;detailsData=null;detailsDataKey=null;V='results';render()};
  $('#historyRows').append(b);
 }
 if(!rows.length)$('#historyRows').textContent=unavailable?'No readable completed races.':'No completed races.';
 $('#backResults').onclick=()=>{selectedHistorySequence=null;resultData=null;resultDataKey=null;V='results';render()}
}
function note(t){let n=$('#notice');n.textContent=t;n.classList.remove('hide');setTimeout(()=>n.classList.add('hide'),3000)}async function req(path,extra={},setup=false){let id=corr++,traceId=diagnosticTraceId();diagnosticAction(diagnosticOperationForPath(path),id,traceId);diagnosticPresentationTraceId=traceId;diagnosticPresentationCorrelation=id;diagnosticPresentationOperation=diagnosticOperationForPath(path);diagnosticPresentationTracePending=true;if((path==='/request/start'&&(setupRunning||setupDesired))||busy)return;busy=true;render();let body={correlationId:id,diagnosticTraceId:traceId,...extra};try{let r=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});if(r.status!==202)throw Error();await wait(id)}catch(e){busy=false;note('That action could not be completed.');await poll()}}async function wait(id){for(let i=0;i<50;i++){await new Promise(r=>setTimeout(r,100));let x=await G('/request-result?correlationId='+id);if(x){busy=false;if(x.result!=='ACCEPTED')note(x.reason||'P&P rejected that action.');await poll();return}}busy=false;note('P&P has not confirmed that action.');await poll()}function reportDisplayedLaps(v){if(!v||!Array.isArray(v.entries))return;for(const e of v.entries){const key=String(e.raceEntryId||e.lane);const lap=Number(e.laps||0);const previous=displayedLapByEntry[key];if(previous===undefined){displayedLapByEntry[key]=lap;continue}if(lap<=previous)continue;displayedLapByEntry[key]=lap;for(let n=previous+1;n<=lap;n++){const s=lastSseNotification&&Number(lastSseNotification.lapEntry)===Number(e.raceEntryId)&&Number(lastSseNotification.lap)===n?lastSseNotification:{};const t=activeLatencyTrace&&Number(activeLatencyTrace.entry)===Number(e.raceEntryId)&&Number(activeLatencyTrace.lap)===n?activeLatencyTrace:{};if(t&&t.renderStartedMs===undefined)t.renderStartedMs=performance.now();if(t)t.domUpdatedMs=performance.now();try{fetch('/diag/lap-displayed',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({lane:e.lane,entry:e.raceEntryId,lap:n,revision:Number(s.revision||revision||0),eventId:Number(s.eventId||0),serverUs:Number(t.serverUs||s.serverUs||0),sseReceivedMs:Number(t.sseReceivedMs||0),refreshStartedMs:Number(t.refreshStartedMs||0),stateStartMs:Number(t.stateStartMs||0),stateEndMs:Number(t.stateEndMs||0),proposalStartMs:Number(t.proposalStartMs||0),proposalEndMs:Number(t.proposalEndMs||0),contextStartMs:Number(t.contextStartMs||0),contextEndMs:Number(t.contextEndMs||0),appliedMs:Number(t.appliedMs||0),renderStartedMs:Number(t.renderStartedMs||0),domUpdatedMs:Number(t.domUpdatedMs||0)}),keepalive:true}).catch(()=>{})}catch(_){}activeLatencyTrace=null}}}function render(){if(!S||!P)return;$('#overlay').innerHTML='';header();if(S.lifecycle!=='READY'&&S.run&&specialMode(S.sessionMode))return specialRun();if(S.finishDisplay?.active){race();reportDisplayedLaps(S);return}if(S.lifecycle==='PAUSED')return paused();if(['STARTING','RACING','RESTARTING'].includes(S.lifecycle)){race();reportDisplayedLaps(S);return}if(V==='practice')return practice();if(V==='diagnostics')return diagnosticsPage();if(V==='network')return networkPage();if(V==='details')return details();if(V==='history')return history();if(V==='results')return results();if(V==='setup')return setup();if(V==='track')return simpleView('Track Setup','Track setup is available from P&P configuration.');if(V==='racers')return simpleView('Racers','Racer management is available from P&P configuration.');if(V==='settings')return settingsPage();home()}async function readTimedState(trace,observation={}){const sent=performance.now();if(trace)trace.stateStartMs=sent;diagnosticObservation('state_fetch_started',observation);try{const value=await G('/state');diagnosticObservation('state_received',{...observation,lifecycle:value?.lifecycle||'',sessionMode:value?.sessionMode||''});return{value,sent,received:performance.now()}}finally{if(trace)trace.stateEndMs=performance.now()}}async function tracedGet(path,label,trace){const started=performance.now();if(trace)trace[label+'StartMs']=started;try{return await G(path)}finally{if(trace)trace[label+'EndMs']=performance.now()}}async function poll(trigger='bootstrap',notification=null){if(polling){pollDirty=true;return}const sseRefresh=trigger==='sse';const startedAt=performance.now();const trace=sseRefresh?activeLatencyTrace:null;const observation={traceId:Number(diagnosticPresentationTracePending?diagnosticPresentationTraceId:0),correlationId:Number(diagnosticPresentationTracePending?diagnosticPresentationCorrelation:0),revision:Number(notification?.revision||0),eventId:Number(notification?.eventId||0),reconstruction:trigger==='bootstrap'||trigger==='reconnect'||trigger==='recovery'};if(trace)trace.refreshStartedMs=startedAt;if(sseRefresh)console.log('[SSE] refresh_started revision='+(notification?.revision??'?')+' server_us='+(notification?.serverUs??'?')+' browser_ms='+startedAt.toFixed(1));polling=true;try{const activeBefore=!!(S&&(['STARTING','RACING','PAUSED','RESTARTING'].includes(S.lifecycle)||S.finishDisplay?.active));let timedS,nextP,nextC;if(activeBefore){timedS=await readTimedState(trace,observation)}else{timedS=await readTimedState(trace,observation);nextP=await tracedGet('/proposal','proposal',trace);nextC=await tracedGet('/context','context',trace)}const nextS=timedS.value;const activeAfter=!!(nextS&&(['STARTING','RACING','PAUSED','RESTARTING'].includes(nextS.lifecycle)||nextS.finishDisplay?.active));if(activeBefore&&!activeAfter){nextP=await tracedGet('/proposal','proposal',trace);nextC=await tracedGet('/context','context',trace)}if(nextS?.lifecycle==='READY'&&S?.lifecycle!=='READY'&&S?.run&&specialMode(S.sessionMode)){
  V='setup';setupRenderedRevision=null;viewPinned=false;
 }
 S=nextS;if(!selectedHistorySequence&&resultData&&resultDataKey===0&&Number(S?.historySequence||0)>Number(resultDataHistorySequence||0)){resultData=null;resultDataKey=null;resultDataHistorySequence=null}markSynchronised();diagnosticObservation('state_applied',{...observation,lifecycle:S?.lifecycle||'',sessionMode:S?.sessionMode||''});if(observation.reconstruction)diagnosticObservation('reconstruction',{...observation,lifecycle:S?.lifecycle||'',sessionMode:S?.sessionMode||''});if(nextP){applyProposal(nextP)}if(nextC){C=nextC}if(trace)trace.appliedMs=performance.now();const previous=lastLifecycle;if(previous!==null&&previous!==S.lifecycle&&S.lifecycle!=='FINISHED')viewPinned=false;if(previous===null||previous!==S.lifecycle){if(S.lifecycle==='FINISHED')viewPinned=false;lastLifecycle=S.lifecycle}if(!selectedHistorySequence&&S.lifecycle!=='FINISHED'&&!S.resultSealed){resultData=null;resultDataKey=null;detailsData=null;detailsDataKey=null;if(V==='details')V='results'}if(V==='practice'&&S.lifecycle==='READY'&&!S.practiceSummaryAvailable){practiceData=null;V='home'}if(!viewPinned&&S.practiceSummaryAvailable&&!selectedHistorySequence&&V!=='details'&&V!=='history')V='practice';else if(!viewPinned&&S.lifecycle==='FINISHED'&&!S.finishDisplay?.active&&!selectedHistorySequence&&!['details','history'].includes(V))V='results';const setupView=V==='setup'&&S.lifecycle==='READY';const proposalRevision=Number(P?.proposalRevision||0);const setupRevisionChanged=proposalRevision!==Number(setupRenderedRevision||0);const preserveSetup=setupView&&(setupRunning||setupDesired||!setupRevisionChanged);if(preserveSetup){header();if($('#stageCue'))updateStaging();refreshSetupStart();if(typeof syncRacerCreationControls==='function')syncRacerCreationControls()}else{if(trace)trace.renderStartedMs=performance.now();render();diagnosticObservation('rendered',{...observation,lifecycle:S?.lifecycle||'',sessionMode:S?.sessionMode||'',phase:S?.startPresentation?.phase||'NONE'});diagnosticPresentationTracePending=false}if(setupDesired&&!setupRunning)drainSetup();if(sseRefresh)console.log('[SSE] refresh_rendered revision='+(notification?.revision??'?')+' server_us='+(nextS?.systemTime??'?')+' browser_ms='+performance.now().toFixed(1))}catch(e){markOffline()}finally{polling=false;if(pollDirty){pollDirty=false;setTimeout(()=>poll('dirty'),0)}}}let eventStream=null;let eventStreamWatchdog=null;let eventStreamLivenessTimer=null;let eventStreamLastActivityMs=0;const eventStreamLivenessTimeoutMs=25000;function eventStreamIsOpen(){return !!eventStream&&typeof EventSource!=='undefined'&&eventStream.readyState===EventSource.OPEN}function retireEventStream(){const stream=eventStream;if(eventStreamWatchdog){clearTimeout(eventStreamWatchdog);eventStreamWatchdog=null}if(eventStreamLivenessTimer){clearTimeout(eventStreamLivenessTimer);eventStreamLivenessTimer=null}eventStream=null;eventStreamLastActivityMs=0;if(stream){try{stream.close()}catch(_){}}}function noteEventStreamActivity(stream){if(eventStream!==stream)return;eventStreamLastActivityMs=performance.now();if(eventStreamLivenessTimer)clearTimeout(eventStreamLivenessTimer);eventStreamLivenessTimer=setTimeout(()=>{if(eventStream!==stream||!eventStreamIsOpen())return;const age=performance.now()-eventStreamLastActivityMs;if(age<eventStreamLivenessTimeoutMs){noteEventStreamActivity(stream);return}markOffline();console.log('[SSE] liveness_timeout age_ms='+Math.round(age));retireEventStream();setTimeout(openEventStream,2000)},eventStreamLivenessTimeoutMs)}function openEventStream(){if(typeof EventSource==='undefined'){console.log('[SSE] unavailable');return}if(eventStreamIsOpen()||eventStream?.readyState===EventSource.CONNECTING)return;retireEventStream();try{console.log('[SSE] constructing /events');const stream=new EventSource('/events');eventStream=stream;eventStreamWatchdog=setTimeout(()=>{if(eventStream===stream&&!eventStreamIsOpen()){console.log('[SSE] connect_timeout readyState='+stream.readyState);retireEventStream();poll('recovery');setTimeout(openEventStream,2000)}},5000);stream.onopen=()=>{if(eventStream!==stream)return;if(eventStreamWatchdog){clearTimeout(eventStreamWatchdog);eventStreamWatchdog=null}noteEventStreamActivity(stream);console.log('[SSE] open readyState='+stream.readyState);poll('reconnect')};stream.onmessage=e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream);let n=null;try{n=JSON.parse(e.data||'{}')}catch(_){}lastSseNotification=n;const receivedMs=performance.now();if(n?.lapEntry&&n?.lap){activeLatencyTrace={entry:Number(n.lapEntry),lap:Number(n.lap),eventId:Number(n.eventId||0),revision:Number(n.revision||0),serverUs:Number(n.serverUs||0),sseReceivedMs:receivedMs}}console.log('[SSE] received revision='+(n?.revision??'?')+' server_us='+(n?.serverUs??'?')+' browser_ms='+receivedMs.toFixed(1));diagnosticObservation('notification',{revision:Number(n?.revision||0),eventId:Number(n?.eventId||0)});if(typeof window.poll==='function')window.poll('sse',n);else poll('sse',n)};stream.addEventListener('heartbeat',e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream)});stream.addEventListener('control',e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream);poll('reconnect')});stream.addEventListener('presentation',e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream);try{const v=JSON.parse(e.data||'{}');if(!S||S.lifecycle!==v.l||S.sessionMode!==v.m||S.run||specialMode(P?.mode)){poll('reconnect');return}S.remainingDuration=Number(v.r||0);S.overtime=Number(v.o||0);S.startPresentation=S.startPresentation||{};S.startPresentation.phase=v.p||'NONE';S.startPresentation.redLightsLit=Number(v.n||0);S.startPresentation.redLightCount=Number(v.c||0);S.startPresentation.green=!!v.g;S.startPresentation.active=S.startPresentation.phase!=='NONE';diagnosticObservation('notification',{phase:'PRESENTATION'});render();diagnosticObservation('rendered',{lifecycle:S.lifecycle,sessionMode:S.sessionMode,phase:S.startPresentation.phase});diagnosticPresentationTracePending=false}catch(_){} });stream.onerror=()=>{if(eventStream!==stream)return;console.log('[SSE] error readyState='+stream.readyState);poll('recovery');if(stream.readyState===EventSource.CLOSED){retireEventStream();setTimeout(openEventStream,2000)}}}catch(e){console.log('[SSE] construct_error '+e);retireEventStream();setTimeout(openEventStream,2000)}}$('#logo').onclick=()=>{viewPinned=true;V='home';render()};$('#setupNav').onclick=()=>{viewPinned=true;V='setup';render()};$('#resultsNav').onclick=()=>{viewPinned=true;selectedHistorySequence=null;resultData=null;resultDataKey=null;V='results';render()};$('#trackNav').onclick=()=>{viewPinned=true;V='track';render()};$('#racersNav').onclick=()=>{viewPinned=true;V='racers';render()};$('#settingsNav').onclick=()=>{viewPinned=true;V='settings';render()};function bootstrapDiagnostic(step){try{fetch('/diag/bootstrap?step='+encodeURIComponent(step),{cache:'no-store',keepalive:true}).catch(()=>{})}catch(_){} }bootstrapDiagnostic('script');restoreView();poll();bootstrapDiagnostic('eventsource');openEventStream();setInterval(()=>{if(!eventStreamIsOpen()){if(eventStream&&eventStream.readyState!==EventSource.CONNECTING)retireEventStream();openEventStream();poll('recovery')}},15000);let retryStoragePending=false;const baseDiagnosticsPage=diagnosticsPage;async function retryStorage(){if(retryStoragePending)return;const health=Number(document.querySelector('[data-storage-health]')?.dataset.storageHealth||0);const eligible=(health===2||health===3)&&C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle);if(!eligible){note('Retry storage is not available in the current state.');return}retryStoragePending=true;const button=$('#retryStorage');if(button){button.disabled=true;button.textContent='REQUESTING…'}try{const response=await fetch('/request/retry-storage',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});let body={};try{body=await response.json()}catch(_){}if(response.status===202&&body.accepted===true)note('Storage recovery requested; awaiting authoritative health.');else note(body.reason||'Retry storage request was rejected.')}catch(_){note('Retry storage request failed.')}finally{retryStoragePending=false;await diagnosticsPage()}}diagnosticsPage=async function(){await baseDiagnosticsPage();let status=null;try{status=await G('/diag/status')}catch(_){}const physical=String(status?.physicalStorage||'UNKNOWN');const physicalUnavailable=physical!=='HEALTHY'&&physical!=='MOUNTED';const history=String(status?.historyHealth||'UNKNOWN');const historyDegraded=history==='CORRUPT'||history==='UNSUPPORTED'||history==='DEGRADED';const card=document.querySelector('.card');if(!card||(!physicalUnavailable&&!historyDegraded))return;const host=document.createElement('div');host.dataset.storageHealth=String(status?.storageHealth||0);host.innerHTML=physicalUnavailable?'<h3>Storage Recovery</h3><p class="muted">Storage is unavailable. Recovery is available to the controlling Race Director when the race is settled.</p><button class="btn primary" id="retryStorage">RETRY STORAGE</button>':'<h3>History Integrity</h3><p class="muted">History is degraded or corrupt. Valid records remain available; Retry storage does not repair History integrity.</p>';card.appendChild(host);const button=host.querySelector('#retryStorage');if(!button)return;const eligible=C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle)&&!retryStoragePending;button.disabled=!eligible||retryStoragePending;if(!eligible)button.title='Only the controlling Race Director may retry storage while READY or FINISHED';if(retryStoragePending)button.textContent='REQUESTING…';button.onclick=retryStorage};let racerSetupData=null,racerSetupLoading=false;
let racerNameDraft='',racerCreateStatus='';
async function loadRacerSetup(){if(racerSetupLoading)return;racerSetupLoading=true;try{racerSetupData=await G('/racers')}catch(_){racerSetupData={error:true}}finally{racerSetupLoading=false;if(V==='racers'||V==='setup')render()}}
function racerEscape(value){return String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}
function racerOptions(selected,other){if(!racerSetupData||!Array.isArray(racerSetupData.racers))return '<option>Racers unavailable</option>';const ordinary=racerSetupData.racers.map(r=>{const id=Number(r.id||0),duplicate=id===other&&id!==selected;return `<option value="${id}" ${id===selected?'selected':''} ${duplicate?'disabled':''}>${racerEscape(r.name||`MUG ${id}`)}${duplicate?' · assigned to other lane':''}</option>`}).join('');const remembered=(racerSetupData.assignments||[]).find(a=>Number(a.mugId)===Number(selected));if(remembered&&!remembered.selectable)return `<option value="${selected}" selected disabled>${racerEscape(remembered.name||`MUG ${selected}`)} · reconcile</option>${ordinary}`;return ordinary}
async function submitRacerSelection(){const canEdit=!!(C?.isMaster===true&&S?.lifecycle==='READY');if(!canEdit){note('Racers can be assigned by the controlling Race Director while P&P is READY.');return}const lane1=Number($('#racerLane1')?.value||0),lane2=Number($('#racerLane2')?.value||0);if(!lane1||!lane2||lane1===lane2){note('Choose two different racers.');return}const id=corr++,traceId=diagnosticTraceId();diagnosticAction('SETUP',id,traceId);try{const r=await fetch('/request/setup',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({correlationId:id,diagnosticTraceId:traceId,mode:P?.mode||'LAP_RACE',lapTarget:Number(P?.lapTarget||1),durationMinutes:Number(P?.durationMinutes||0),finishPolicy:fp(P?.finishBehaviour),proposalRevision:Number(P?.proposalRevision||0),racerAssignmentMask:3,lane1MugId:lane1,lane2MugId:lane2})});if(r.status!==202){note('P&P rejected the racer assignment.');return}await wait(id);racerSetupData=null;await poll('reconnect')}catch(_){note('Racer assignment could not be completed.')}}
function mayEditRacers(){return connectionState==='SYNCHRONISED'&&C?.isMaster===true&&S?.lifecycle==='READY'}
function syncRacerCreationControls(){
  const canEdit=mayEditRacers();
  const apply=$('#applyRacers'),field=$('#newMugName'),button=$('#createMug'),status=$('#mugCreateStatus');
  if(apply)apply.disabled=!canEdit;
  if(field)field.disabled=!canEdit||racerCreationBusy;
  if(button){button.disabled=!canEdit||racerCreationBusy;button.textContent=racerCreationBusy?'Saving…':'Create named MUG'}
  if(status)status.textContent=racerCreateStatus;
}
async function createNamedMug(){
  if(racerCreationBusy)return;
  if(!mayEditRacers()){
    racerCreateStatus='Only the controlling Race Director can create a MUG while P&P is READY.';
    syncRacerCreationControls();return;
  }
  const name=$('#newMugName')?.value??racerNameDraft;
  racerNameDraft=name;
  if(!name.trim()){racerCreateStatus='Enter a MUG name from 1 to 40 characters.';syncRacerCreationControls();return}
  racerCreationBusy=true;racerCreateStatus='Saving MUG…';syncRacerCreationControls();
  const controller=new AbortController();
  const timer=setTimeout(()=>controller.abort(),requestTimeoutMs);
  try{
    const response=await fetch('/request/mug/create',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name}),signal:controller.signal});
    const body=await response.json();
    if(!response.ok||body.accepted!==true){
      racerCreateStatus=({
        INVALID_NAME:'Use a valid UTF-8 name from 1 to 40 characters.',
        CAPACITY_FULL:'The saved MUG limit has been reached.',
        STORAGE_UNAVAILABLE:'Storage is unavailable; P&P could not confirm the MUG was saved.',
        PERMISSION_DENIED:'Only the controlling Race Director can create a MUG.',
        LIFECYCLE_NOT_SETTLED:'Wait until P&P is READY to create a MUG.',
        ID_EXHAUSTED:'No more saved MUG IDs are available.'
      })[body.result]||'P&P could not create that MUG.';
      if(body.result==='STORAGE_UNAVAILABLE')++racerCatalogueEpoch;
      return;
    }
    if(!Number.isInteger(body.id)||body.id<3)throw Error('Missing saved Racer ID');
    racerCreateStatus='MUG '+body.id+' created.';racerNameDraft='';
    ++racerCatalogueEpoch;racerSetupData=null;
  }catch(_){
    ++racerCatalogueEpoch;
    racerCreateStatus='P&P did not confirm creation. Check Racers before trying again.';
  }finally{
    clearTimeout(timer);racerCreationBusy=false;
    if(racerSetupData===null)await loadRacerSetup();
    if(V==='racers'||V==='setup')render();
    syncRacerCreationControls();
  }
}
function racerControls(){const canEdit=mayEditRacers(),a=(racerSetupData?.assignments||[]),lane1=a.find(x=>Number(x.lane)===1),lane2=a.find(x=>Number(x.lane)===2),selected1=Number(lane1?.mugId||P?.entries?.[0]?.mugId||0),selected2=Number(lane2?.mugId||P?.entries?.[1]?.mugId||0);if(!racerSetupData||racerSetupData.error)return '<p class="muted">Racer information is unavailable.</p>';const reconciliation=a.some(x=>x.reconciliationRequired);return `<div class="racer-selection">${reconciliation?'<p class="muted">A remembered racer is unavailable. Choose a replacement before starting.</p>':''}<div class="form"><label for="racerLane1">Lane 1 racer</label><select id="racerLane1" ${canEdit?'':'disabled'}>${racerOptions(selected1,selected2)}</select></div><div class="form"><label for="racerLane2">Lane 2 racer</label><select id="racerLane2" ${canEdit?'':'disabled'}>${racerOptions(selected2,selected1)}</select></div><button type="button" id="applyRacers" class="btn primary" ${canEdit?'':'disabled'}>Apply racers</button><div class="form"><label for="newMugName">New MUG name</label><input id="newMugName" maxlength="40" value="${racerEscape(racerNameDraft)}" ${canEdit&&!racerCreationBusy?'':'disabled'} placeholder="1–40 characters"></div><button type="button" id="createMug" class="btn" ${canEdit&&!racerCreationBusy?'':'disabled'}>Create named MUG</button><p id="mugCreateStatus" class="muted" role="status" aria-live="polite">${racerEscape(racerCreateStatus)}</p><p class="muted">MUG 1 and MUG 2 are built-in anonymous choices. Saved names and permanent IDs are controller-owned.</p></div>`}
function bindRacerControls(){
  const apply=$('#applyRacers'),button=$('#createMug'),field=$('#newMugName');
  if(apply)apply.onclick=submitRacerSelection;
  if(button)button.onclick=createNamedMug;
  if(field)field.oninput=()=>{racerNameDraft=field.value;racerCreateStatus='';syncRacerCreationControls()};
  syncRacerCreationControls();
}
const baseSetupWithRacers=setup;setup=function(){baseSetupWithRacers();if(specialMode(displayCandidate().mode))return;const host=document.querySelector('.entries');if(host){host.innerHTML=racerControls();bindRacerControls();if(!racerSetupData&&!racerSetupLoading)loadRacerSetup();}else loadRacerSetup()};
function racerSetupView(){if(!racerSetupData){A.innerHTML='<section class="hero"><div class="eye">RACE SETUP</div><h1>Racers</h1><p class="muted">Reading saved racer identities…</p></section>';loadRacerSetup();return}A.innerHTML=`<section class="hero"><div class="eye">RACE SETUP</div><h1>Racers</h1><p class="muted">Assign existing racer identities to the two physical lanes.</p></section><section class="card"><h2>Race entries</h2>${racerControls()}<div class="actions"><button class="btn" id="racerBack">BACK TO RACE SETUP</button></div></section>`;bindRacerControls();$('#racerBack').onclick=()=>{V='setup';viewPinned=true;render()}}
const baseRenderWithRacers=render;render=function(){if(V==='racers')return racerSetupView();return baseRenderWithRacers()};
let racerCreationBusy=false;if(V==='racers'||V==='setup')loadRacerSetup();let updateSelectedFile=null,updateUiBusy=false,updateUiMessage='',updateUiPhase='IDLE',updateUiProgress='',updateInstallPending=false,updateLastKnownFirmware=null,updatePreviousFirmwareIdentity='',updateReconnectTimer=null,updateSettingsRequestToken=0,updateLastStatus=null,updateSuppressServerFailure=false;
function updateStateLabel(s){return({IDLE:'Ready',RECEIVING_STAGING:'Uploading',VALIDATING:'Checking update',CANDIDATE_READY:'Ready to install',INSTALLING_PENDING_BOOT:'Installing',AWAITING_HEALTH_CONFIRMATION:'Confirming update',COMMITTED:'Update complete',KNOWN_GOOD_RESTORED:'Previous firmware restored',RECOVERY_REQUIRED:'Support recovery required',FAILED:'Update failed'})[s]||s||'Unknown'}
function updateReasonText(r){return({CONTROLLING_RACE_DIRECTOR_REQUIRED:'Only the controlling Race Director can update P&P.',LIFECYCLE_NOT_SETTLED:'Updates are available only when the race is settled.',UPDATE_ALREADY_IN_PROGRESS:'An update is already in progress.',INVALID_REQUEST:'Choose a complete firmware file and try again.',IMAGE_TOO_LARGE:'That firmware file is too large for P&P.',INCOMPLETE_UPLOAD:'The upload was interrupted. The current firmware is unchanged.',UNAUTHENTICATED:'P&P could not verify that firmware file.',INCOMPATIBLE_TARGET:'That firmware is not for this P&P controller.',DOWNGRADE_REJECTED:'Older firmware cannot be installed through the customer update path.',INTEGRITY_FAILURE:'The firmware file is damaged or incomplete.',INVALID_CANDIDATE:'P&P could not validate that firmware file.',UPDATE_NOT_READY:'The update is not ready for this step.',UPDATE_REJECTED:'P&P rejected the update request.',NO_UPDATE_AVAILABLE:'P&P is already up to date.',ONLINE_UPDATE_UNAVAILABLE:'Online updates are not configured yet. Use a firmware file or contact support.',ONLINE_DOWNLOAD_FAILED:'The online update download was interrupted. The current firmware is unchanged.',CONFIRMATION_REQUIRED:'Confirm the action to continue.',MAINTENANCE_ALREADY_IN_PROGRESS:'P&P is already restarting.'})[r]||'The update could not be completed.'}
function updateRecoveryMessage(s){if(s==='KNOWN_GOOD_RESTORED')return'Update failed. The previous firmware was restored.';if(s==='RECOVERY_REQUIRED')return'Update could not be recovered automatically. Contact support.';if(s==='COMMITTED')return'Update complete. P&P is running the new firmware.';return''}
function updateFirmwareIdentity(current){if(!current)return'';return`${current.firmwareBuild||''}|${current.buildEnvironment||''}`}
function updateRememberFirmware(current){if(current&&(current.firmwareBuild||current.buildEnvironment))updateLastKnownFirmware={firmwareBuild:current.firmwareBuild||'',buildEnvironment:current.buildEnvironment||''}}
function updateClearReconnectTimer(){if(updateReconnectTimer){clearTimeout(updateReconnectTimer);updateReconnectTimer=null}}
function updateSettingsCanControl(){return C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle)}
function updateSettingsNotice(status){const recovery=updateRecoveryMessage(status?.state);if(recovery)return recovery;if(updateUiMessage)return updateUiMessage;if(!updateSuppressServerFailure&&status?.validationFailure&&status.validationFailure!=='NONE')return updateReasonText(status.validationFailure);if(updateUiPhase==='TRANSFERRING')return'Transferring update to P&P…';if(updateUiPhase==='CHECKING')return'Checking update…';if(updateUiPhase==='RECONNECTING')return'Restarting P&P… Reconnecting…';if(updateUiPhase==='SUCCESS')return'Update complete. P&P is running the new firmware.';if(updateUiPhase==='ROLLBACK')return'Update failed. The previous firmware was restored.';if(updateUiPhase==='SUPPORT')return'Update could not be recovered automatically. Contact support.';if(updateUiPhase==='UNRESOLVED')return'P&P has not confirmed the update. Check the controller before retrying.';return''}
function updateStatusText(status){return updateSettingsNotice(status)}
function updateObserveInstallOutcome(current,status){if(current)updateRememberFirmware(current);if(!updateInstallPending)return;const state=status?.state;if((state==='KNOWN_GOOD_RESTORED'||state==='RECOVERY_REQUIRED'||state==='FAILED')&&!current)return;if(state==='KNOWN_GOOD_RESTORED'){updateInstallPending=false;updateUiPhase='ROLLBACK';updateUiMessage='';updateClearReconnectTimer();return}if(state==='RECOVERY_REQUIRED'){updateInstallPending=false;updateUiPhase='SUPPORT';updateUiMessage='';updateClearReconnectTimer();return}if(state==='FAILED'){updateInstallPending=false;updateUiPhase='ERROR';updateUiMessage='The update could not be completed.';updateClearReconnectTimer();return}const identity=updateFirmwareIdentity(current);if(state==='COMMITTED'&&current&&identity&&!status?.pendingReboot){updateInstallPending=false;updateUiPhase='SUCCESS';updateUiMessage='';updateClearReconnectTimer()}}
function updateEnsurePanel(){if($('#updatePage'))return;A.innerHTML=`<section id="updatePage"><section class="hero"><div class="eye">SETTINGS</div><h1>Settings</h1></section><section class="card" id="updatePanel"><h2>Firmware</h2><p id="updateCurrentFirmware" class="muted"></p><p id="updateControllerState" class="muted"></p><p id="updateNotice" class="muted"></p><p id="updateAuthorityNotice" class="muted"></p><input id="updateFile" type="file" accept=".ppu,.bin,application/octet-stream"><p id="updateFileName" class="muted">No file selected</p><div class="actions"><button class="btn primary" id="updateBegin">UPDATE P&amp;P</button><button class="btn primary" id="updateInstall" hidden>INSTALL AND RESTART</button></div><p id="updateProgress" class="muted"></p><div class="actions"><button class="btn" id="diagnosticsNav">Diagnostics</button></div></section></section><section id="maintenancePanel" class="card"></section>`;const input=$('#updateFile');if(input)input.onchange=updateFileChanged;const begin=$('#updateBegin');if(begin)begin.onclick=()=>updateBegin(updateLastKnownFirmware);const install=$('#updateInstall');if(install)install.onclick=()=>updateInstall();const diag=$('#diagnosticsNav');if(diag)diag.onclick=()=>diagnosticsPage()}
function updateFileChanged(){const input=$('#updateFile');updateSelectedFile=input&&input.files&&input.files[0]?input.files[0]:null;updateUiMessage=updateSelectedFile?'Ready to transfer update.':'';updateUiPhase='IDLE';updateUiProgress='';updateSuppressServerFailure=!!updateSelectedFile;updateSettingsRender(null,updateLastStatus||{state:'IDLE'})}
function updateSettingsRender(current,status){if(current)updateRememberFirmware(current);updateObserveInstallOutcome(current,status||{});updateLastStatus=status||{};updateEnsurePanel();const canControl=updateSettingsCanControl();const active=['RECEIVING_STAGING','VALIDATING','CANDIDATE_READY','INSTALLING_PENDING_BOOT','AWAITING_HEALTH_CONFIRMATION'].includes(status?.state);const displayCurrent=current||updateLastKnownFirmware;const fileName=updateSelectedFile?updateSelectedFile.name:'No file selected';const fileSize=updateSelectedFile?` · ${updateSelectedFile.size} bytes`:'';const candidateReady=status?.state==='CANDIDATE_READY';const installAllowed=candidateReady&&canControl&&!updateUiBusy&&!updateInstallPending;const currentEl=$('#updateCurrentFirmware');if(currentEl)currentEl.textContent=`Current firmware: ${displayCurrent?.firmwareBuild||'Unknown'}${displayCurrent?.buildEnvironment?' · '+displayCurrent.buildEnvironment:''}`;const stateEl=$('#updateControllerState');if(stateEl)stateEl.textContent=`Update state: ${updateStateLabel(status?.state)}`;const noticeEl=$('#updateNotice');if(noticeEl)noticeEl.textContent=updateSettingsNotice(status);const authorityEl=$('#updateAuthorityNotice');if(authorityEl)authorityEl.textContent=canControl?'':'Only the controlling Race Director can update P&P while the race is settled.';const input=$('#updateFile');if(input){input.disabled=active||updateUiBusy||updateInstallPending}const fileEl=$('#updateFileName');if(fileEl)fileEl.textContent=`${fileName}${fileSize}`;const begin=$('#updateBegin');if(begin){begin.disabled=!updateSelectedFile||active||!canControl||updateUiBusy||updateInstallPending}const install=$('#updateInstall');if(install){install.hidden=!installAllowed;install.disabled=!installAllowed}const progressEl=$('#updateProgress');if(progressEl)progressEl.textContent=updateUiProgress}
async function updateReadStatus(){try{return await G('/update/status')}catch(_){return{state:'UNKNOWN',readFailed:true}}}
async function settingsPage(){V='settings';rememberView();const requestToken=++updateSettingsRequestToken;let current=null,status=null;try{current=await G('/health')}catch(_){}status=await updateReadStatus();if(requestToken!==updateSettingsRequestToken||V!=='settings')return;updateSettingsRender(current,status)}
async function updateBegin(current){if(updateUiBusy||updateInstallPending||!updateSelectedFile)return;if(!updateSettingsCanControl()){updateUiMessage=updateReasonText('LIFECYCLE_NOT_SETTLED');updateUiPhase='ERROR';return settingsPage()}if(!window.confirm('Install this firmware update and restart P&P?'))return;const file=updateSelectedFile;updateUiBusy=true;updateUiMessage='Transferring update to P&P…';updateUiPhase='TRANSFERRING';updateUiProgress='Transferring update to P&P…';updateSuppressServerFailure=false;updateSettingsRender(current,updateLastStatus||{state:'IDLE'});try{const begin=await fetch('/request/update/begin',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({size:file.size})});let body={};try{body=await begin.json()}catch(_){}if(!begin.ok||body.accepted!==true)throw Error(body.reason||'UPDATE_REJECTED');const upload=await new Promise((resolve,reject)=>{const xhr=new XMLHttpRequest();xhr.open('POST','/request/update/upload');xhr.upload.onprogress=e=>{const p=e.lengthComputable?Math.round(e.loaded*100/e.total):0;updateUiProgress=`Transferring update to P&P… ${p}%`;const el=$('#updateProgress');if(el)el.textContent=updateUiProgress};xhr.onload=()=>{let value={};try{value=JSON.parse(xhr.responseText||'{}')}catch(_){}xhr.status>=200&&xhr.status<300&&value.accepted===true?resolve(value):reject(Error(value.reason||'INCOMPLETE_UPLOAD'))};xhr.onerror=()=>reject(Error('INCOMPLETE_UPLOAD'));xhr.onabort=()=>reject(Error('INCOMPLETE_UPLOAD'));xhr.send(file)});if(!upload)throw Error('INCOMPLETE_UPLOAD');updateUiPhase='CHECKING';updateUiMessage='Checking update…';updateUiProgress='Checking update…';updateSettingsRender(current,updateLastStatus||{state:'RECEIVING_STAGING'});const validation=await fetch('/request/update/validate',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});let result={};try{result=await validation.json()}catch(_){}if(!validation.ok||result.accepted!==true)throw Error(result.reason||'INVALID_CANDIDATE');updateUiPhase='READY';updateUiMessage='The update is ready to install.';updateUiProgress='';updateSelectedFile=null;const input=$('#updateFile');if(input)input.value=''}catch(error){updateUiPhase='ERROR';updateUiMessage=updateReasonText(error.message);updateUiProgress='';updateSuppressServerFailure=false}finally{updateUiBusy=false;await settingsPage()}}
function updateStartReconnectWait(){updateClearReconnectTimer();updateReconnectTimer=setTimeout(()=>{updateReconnectTimer=null;if(!updateInstallPending)return;updateUiPhase='UNRESOLVED';updateUiMessage='';updateSettingsRender(null,updateLastStatus||{state:'UNKNOWN'})},30000)}
async function updateInstall(){if(updateUiBusy||updateInstallPending)return;if(!C?.isMaster){updateUiMessage=updateReasonText('CONTROLLING_RACE_DIRECTOR_REQUIRED');updateUiPhase='ERROR';return settingsPage()}if(!['READY','FINISHED'].includes(S?.lifecycle)){updateUiMessage=updateReasonText('LIFECYCLE_NOT_SETTLED');updateUiPhase='ERROR';return settingsPage()}if(!window.confirm('Install the validated update and restart P&P now?'))return;updateUiBusy=true;updatePreviousFirmwareIdentity=updateFirmwareIdentity(updateLastKnownFirmware);try{const response=await fetch('/request/update/install',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});let body={};try{body=await response.json()}catch(_){}if(!response.ok||body.accepted!==true){updateUiMessage=updateReasonText(body.reason||'UPDATE_REJECTED');updateUiPhase='ERROR';updateInstallPending=false}else{updateInstallPending=true;updateUiPhase='RECONNECTING';updateUiMessage='Restarting P&P… Reconnecting…';updateUiProgress='';updateStartReconnectWait()}}catch(_){updateInstallPending=true;updateUiPhase='UNRESOLVED';updateUiMessage='P&P has not confirmed the install. Check the controller before retrying.';updateStartReconnectWait()}finally{updateUiBusy=false;await settingsPage()}}
let onlineOffer=null,maintenanceBusy=false,maintenanceMessage='';const baseUpdateSettingsRender=updateSettingsRender;updateSettingsRender=function(current,status){baseUpdateSettingsRender(current,status);const section=$('#maintenancePanel');if(!section)return;const canControl=C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle);section.innerHTML=`<h2>P&amp;P maintenance</h2><div class="actions"><button class="btn" id="restartPp" ${!canControl||maintenanceBusy?'disabled':''}>Restart P&amp;P</button><button class="btn" id="resetSettings" ${!canControl||maintenanceBusy?'disabled':''}>Reset settings</button><button class="btn" id="eraseEverything" ${!canControl||maintenanceBusy?'disabled':''}>Erase everything</button></div><p class="muted">${maintenanceMessage}</p><h3>Online update</h3><p class="muted">${onlineOffer?`Available version: ${onlineOffer.version||'newer firmware'}${onlineOffer.buildId?' · '+onlineOffer.buildId:''}`:status?.onlineAvailable?'A newer P&amp;P update is available.':'Check for a newer legitimate P&amp;P update when you are online.'}</p><div class="actions"><button class="btn" id="checkOnline" ${!canControl||maintenanceBusy?'disabled':''}>Check for updates</button>${onlineOffer?'<button class="btn primary" id="downloadOnline">Download and prepare</button>':''}</div>`;const restart=$('#restartPp');if(restart)restart.onclick=()=>maintenanceRequest('/request/restart','Restart P&P',false);const reset=$('#resetSettings');if(reset)reset.onclick=()=>maintenanceRequest('/request/reset-settings','Reset settings',false);const erase=$('#eraseEverything');if(erase)erase.onclick=()=>maintenanceRequest('/request/erase-everything','Erase everything',true);const check=$('#checkOnline');if(check)check.onclick=checkOnline;const download=$('#downloadOnline');if(download)download.onclick=startOnlineUpdate};async function maintenanceRequest(path,label,strong){if(maintenanceBusy)return;if(!window.confirm(strong?'Erase all settings, races and records? This cannot be undone.':`Confirm ${label}?`))return;if(strong&&window.prompt('Type ERASE EVERYTHING to confirm.')!=='ERASE EVERYTHING'){maintenanceMessage='Erase everything cancelled.';return settingsPage()}maintenanceBusy=true;try{const response=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(strong?{confirmed:true,confirmation:'ERASE EVERYTHING'}:{confirmed:true})});let body={};try{body=await response.json()}catch(_){}maintenanceMessage=response.ok&&body.accepted?'P&P will restart shortly.':updateReasonText(body.reason||'UPDATE_REJECTED')}catch(_){maintenanceMessage='The request could not be completed.'}finally{maintenanceBusy=false;await settingsPage()}}async function checkOnline(){if(maintenanceBusy)return;maintenanceBusy=true;try{const response=await fetch('/update/check-online',{cache:'no-store'});const body=await response.json();if(body.available){onlineOffer={version:body.version,buildId:body.buildId};maintenanceMessage='A newer P&P update is available.'}else if(body.reason==='NO_UPDATE_AVAILABLE'){onlineOffer=null;maintenanceMessage='P&P is already up to date.'}else{onlineOffer=null;maintenanceMessage='Online updates are not configured yet. You can use a firmware file or contact support.'}}catch(_){maintenanceMessage='Online update check failed. Try again later.'}finally{maintenanceBusy=false;await settingsPage()}}async function startOnlineUpdate(){if(maintenanceBusy||!onlineOffer)return;if(!window.confirm('Download and prepare this P&P update?'))return;maintenanceBusy=true;try{const response=await fetch('/request/update/online',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});const body=await response.json();maintenanceMessage=response.ok&&body.accepted?'The update is ready to install.':updateReasonText(body.reason||'UPDATE_REJECTED');onlineOffer=null}catch(_){maintenanceMessage='The online update download was interrupted. The current firmware is unchanged.'}finally{maintenanceBusy=false;await settingsPage()}}let devOpen=false,devArmed=false,devFact=null,devNotice=null,devHealth=null,devHealthTick=0;function devVal(v){return v===undefined||v===null||v===''?'—':v}function devGap(e){if(e.gapKind==='TIME')return`+${(+e.gapTimeUs/1e6).toFixed(2)} s`;if(e.gapKind==='LAPS')return`+${+e.gapLaps} L`;return'—'}function devPairs(x){return x.map(([a,b])=>`<span>${a}</span><b>${devVal(b)}</b>`).join('')}function renderDev(){if(!devOpen)return;let sp=S?.startPresentation||{},fd=S?.finishDisplay||{};$('#devState').innerHTML=devPairs([['Lifecycle',S?.lifecycle],['Active mode',S?.sessionMode],['Simulated session',S?.simulatedSession?'TEST ONLY':'NO'],['Proposed simulation',P?.simulatedSession?'ARMED':'OFF'],['Proposal revision',P?.proposalRevision],['Startable',P?.startable?'YES':'NO'],['Readiness',P?.readinessContext?.code||P?.readiness],['Start phase',sp.phase],['Red lamps',sp.redLightsLit===undefined?'—':`${sp.redLightsLit} / ${sp.redLightCount}`],['Start active',sp.active?'YES':'NO'],['Remaining',S?.sessionMode==='ENDURANCE'?clock(S.remainingDuration):'—'],['Duration expired',S?.durationExpired?'YES':'NO'],['Overtime',S?.overtime?sec(S.overtime):'—'],['Finish Display',fd.active?'ACTIVE':'OFF'],['Result',S?.resultSealed?(S?.resultValid?'SEALED · VALID':'SEALED · INVALID'):'OPEN'],['Persistence',S?.persistenceFault?'FAULT':S?.persistencePending?'PENDING':S?.simulatedSession?'SUPPRESSED FOR TEST':'OK'],['History sequence',S?.historySequence||'—'],['Race Director',C?.isMaster?'THIS BROWSER':C?.hasMaster?'OTHER':'NONE']]);let entries=S?.lifecycle&&S.lifecycle!=='READY'?(S.entries||[]):[];$('#devLanes').innerHTML=entries.length?entries.map(e=>`<div class="devlane"><b>L${e.lane} · Racer ${e.mugId??'—'}</b><div class="devkv">${devPairs([['Laps',e.classifiedLaps],['Position',e.position||'—'],['GAP',devGap(e)],['Last',sec(e.lastLapTime)],['Best',sec(e.bestLapTime)],['Timing origin',e.waitingForTimingOrigin?'WAITING':e.hasLap?'SET':'—']])}</div></div>`).join(''):(P?.entries||[]).map(e=>`<div class="devlane"><b>L${e.lane} · Racer ${e.mugId??'—'}</b><div class="devkv">${devPairs([['Input device',e.inputDevice],['Capability',e.inputCapability]])}</div></div>`).join('');const arm=$('#devArmStatus');if(arm)arm.textContent=devArmed||P?.simulatedSession?'Simulated session armed — START normally.':'Not armed';if(devFact)$('#devFact').textContent='Latest fact · '+(devFact.type||'NONE')+(devFact.type==='LAP_COMPLETED'?` · Entry ${devFact.raceEntryId} · Lap ${devFact.lapNumber} · ${sec(devFact.lapTime)}`:'');if(devHealth){$('#devHealth').innerHTML=devPairs([['Health',devHealth.ok===false?'FAULT':'OK'],['Wi-Fi',devHealth.wifiConnected===false?'Disconnected':'Connected'],['HTTP',devHealth.serverReady===false?'Stopped':'Running'],['Requests',`${devHealth.requestCount??'—'} · Errors ${devHealth.requestErrors??'—'}`],['Last',`${devHealth.lastRoute??'—'} · ${devHealth.lastDurationMs??'—'} ms`],['Storage',S?.persistenceFault?'FAULT':S?.persistencePending?'PENDING':'OK'],['Noticeboard',devNotice?.revision],['Proposal rev',devNotice?.proposalRevision]]);$('#devHealthMore').innerHTML=devPairs([['Reconnects',devHealth.reconnectAttempts],['Slow requests',devHealth.slowRequests],['Peak handlers',devHealth.peakHandlers],['Server starts',devHealth.serverStarts],['Server stops',devHealth.serverStops]])}}async function devPoll(){if(!devOpen)return;try{const f=await G('/fact');devFact=f;const n=await G('/noticeboard');devNotice=n;if(++devHealthTick%2===1)devHealth=await G('/health');renderDev()}catch(e){if(devOpen)$('#devHealth').innerHTML='<span>Diagnostics</span><b>Unavailable</b>'}}function setDev(open){devOpen=open;document.body.classList.toggle('devopen',open);$('#devDrawer').classList.toggle('hide',!open);$('#devTab').classList.toggle('hide',open);if(open){renderDev();devPoll()}}async function devArm(){const r=await fetch('/fixture',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'arm'})});devArmed=r.ok;$('#devFixture').textContent=r.ok?'Simulated session armed. START normally, then use keys 1 and 2.':'Simulation could not be armed; P&P must be READY and controlled.';if(devOpen)renderDev()}async function devPass(lane){if(!devArmed&&!S?.simulatedSession){$('#devFixture').textContent='Enable the simulated session before START.';return}let r=await fetch('/fixture',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'lane'+lane})});let text='';try{text=await r.text()}catch(e){}$('#devFixture').textContent=r.ok?`Lane ${lane} passage accepted (${lane===1?'key 1':'key 2'})`:r.status===404?'Test inputs unavailable in this build':`Rejected · ${text||r.status}`;if(devOpen)renderDev()}$('#devTab').onclick=()=>setDev(true);$('#devClose').onclick=()=>setDev(false);$('#devArm').onclick=devArm;$('#devL1').onclick=()=>devPass(1);$('#devL2').onclick=()=>devPass(2);window.addEventListener('keydown',e=>{if(!devOpen||(!devArmed&&!S?.simulatedSession)||e.target?.matches?.('input,textarea,select'))return;if(e.key==='1'||e.key==='2'){e.preventDefault();devPass(Number(e.key))}});setInterval(devPoll,1000);</script>
<script>
(function(){
  let b2TrackData=null,b2TrackLoading=false,b2RacersData=null,b2RacersLoading=false,b2RacersEpoch=-1;
  const b2Style=document.createElement('style');b2Style.textContent='.entry{min-width:0}.entry>div{min-width:0;overflow-wrap:anywhere}';document.head.appendChild(b2Style);
  const b2Esc=value=>String(value??'').replace(/[&<>"']/g,character=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[character]));
  const b2Revision=()=>Number(P?.proposalRevision||0);
  const b2Fresh=value=>!!value&&!value.error&&Number(value.proposalRevision||0)===b2Revision();
  const b2ViewOnly=()=>C?.isMaster?'Read-only Browser presentation. P&P remains authoritative.':'View-only Browser presentation. Race Director control is held elsewhere.';
  const b2DetectorState=detector=>[detector?.availability||'UNKNOWN',detector?.health||'UNKNOWN',detector?.replacementRequired?'reconciliation required':''].filter(Boolean).join(' · ');
  const b2Identity=detector=>'device '+Number(detector?.device||0)+' / capability '+Number(detector?.capability||0);
  function b2Retry(id,load){const button=$('#'+id);if(button)button.onclick=()=>{load(true);render()}}
  async function b2LoadTrack(force=false){if(b2TrackLoading||(!force&&b2Fresh(b2TrackData)))return;b2TrackLoading=true;try{b2TrackData=await G('/track/setup')}catch(_){b2TrackData={error:true,proposalRevision:b2Revision()}}finally{b2TrackLoading=false;if(V==='track')render()}}
  const b2RacersFresh=()=>b2RacersEpoch===racerCatalogueEpoch&&b2Fresh(b2RacersData);
  async function b2LoadRacers(force=false){
    if(b2RacersLoading||(!force&&b2RacersFresh()))return;
    b2RacersLoading=true;
    const epoch=racerCatalogueEpoch,revision=b2Revision();
    try{b2RacersData=await G('/racers')}
    catch(_){b2RacersData={error:true,proposalRevision:revision}}
    finally{b2RacersEpoch=epoch;b2RacersLoading=false;if(V==='racers')render()}
  }
  function b2TrackView(){
    if(!b2Fresh(b2TrackData)){A.innerHTML='<section class="hero"><div class="eye">INSTALLATION</div><h1>Track Setup</h1><p class="muted">'+(b2TrackData?.error?'Detector information is unavailable.':'Reading installed detector status…')+'</p>'+(b2TrackData?.error?'<button id="b2TrackRetry" class="btn">RETRY</button>':'')+'</section>';if(b2TrackData?.error)b2Retry('b2TrackRetry',b2LoadTrack);else b2LoadTrack();return}
    const assignments=Array.isArray(b2TrackData.assignments)?b2TrackData.assignments:[],detectors=Array.isArray(b2TrackData.detectors)?b2TrackData.detectors:[];
    const laneRows=[1,2].map(lane=>{const assignment=assignments.find(item=>Number(item.lane)===lane);const detector=assignment&&detectors.find(item=>Number(item.device)===Number(assignment.device)&&Number(item.capability)===Number(assignment.capability));const configured=assignment?b2Identity(assignment):'No detector assigned';const status=detector?b2DetectorState(detector):'Unknown';return '<div class="entry"><div class="lane">LANE '+lane+'</div><div><b>'+b2Esc(configured)+'</b><br><span class="muted">'+b2Esc(status)+'</span></div></div>'}).join('');
    const detectorRows=detectors.map(detector=>'<div class="entry"><div><b>'+b2Esc(b2Identity(detector))+'</b></div><div>'+b2Esc(b2DetectorState(detector))+'<br><span class="muted">Observed '+b2Esc('device '+Number(detector.observedDevice||0)+' / capability '+Number(detector.observedCapability||0))+'</span></div></div>').join('')||'<p class="muted">No detector status is available.</p>';
    const moreThanTwo=Number(b2TrackData.laneCount||0)>2?'<p class="muted">Additional lane configuration is not available in this two-lane Browser view.</p>':'';
    A.innerHTML='<section class="hero"><div class="eye">INSTALLATION</div><h1>Track Setup</h1><p class="muted">'+b2Esc(b2ViewOnly())+'</p></section><div class="grid"><section class="card"><h2>Installed lanes</h2>'+laneRows+moreThanTwo+'</section><section class="card"><h2>Detector status</h2>'+detectorRows+'</section></div>';
  }
  function b2RacerName(id){const racer=(b2RacersData?.racers||[]).find(item=>Number(item.id)===Number(id));return racer?.name||'MUG '+Number(id||0)}
  function b2RacersView(){
    if(!b2RacersFresh()){A.innerHTML='<section class="hero"><div class="eye">RACERS</div><h1>Racers</h1><p class="muted">'+(b2RacersEpoch===racerCatalogueEpoch&&b2RacersData?.error?'Racer information is unavailable.':'Reading saved racer profiles…')+'</p>'+(b2RacersEpoch===racerCatalogueEpoch&&b2RacersData?.error?'<button id="b2RacersRetry" class="btn">RETRY</button>':'')+'</section>';if(b2RacersEpoch===racerCatalogueEpoch&&b2RacersData?.error)b2Retry('b2RacersRetry',b2LoadRacers);else b2LoadRacers();return}
    const racers=Array.isArray(b2RacersData.racers)?b2RacersData.racers:[],assignments=Array.isArray(b2RacersData.assignments)?b2RacersData.assignments:[],entries=Array.isArray(P?.entries)?P.entries:[];
    const catalogRows=racers.map(racer=>'<div class="entry"><div class="lane">MUG '+Number(racer.id)+'</div><div><b>'+b2Esc(racer.name||'Unnamed racer')+'</b><br><span class="muted">'+(racer.builtin?'Built-in racer':'Saved racer')+'</span></div></div>').join('')||'<p class="muted">No saved racer profiles are available.</p>';
    const entryRows=[1,2].map(lane=>{const proposed=entries.find(entry=>Number(entry.lane)===lane),assigned=assignments.find(entry=>Number(entry.lane)===lane),id=assigned?.mugId??proposed?.mugId??0,name=assigned?.name||b2RacerName(id),status=assigned?.status||'UNKNOWN',detail=assigned?.reconciliationRequired?' · reconciliation required':assigned?.selectable===false?' · unavailable':'';return '<div class="entry"><div class="lane">LANE '+lane+'</div><div><b>'+b2Esc(name)+'</b><br><span class="muted">MUG '+Number(id)+' · '+b2Esc(status+detail)+'</span></div></div>'}).join('');
    A.innerHTML='<section class="hero"><div class="eye">RACERS</div><h1>Racers</h1><p class="muted">'+b2Esc(b2ViewOnly())+'</p></section><div class="grid"><section class="card"><h2>Saved racers</h2>'+catalogRows+'</section><section class="card"><h2>Current race entries</h2>'+entryRows+'<p class="muted">Racer changes are not available in this Browser view.</p></section></div>';
  }
  const b2BaseRender=window.render;
  window.render=function(){
    if(S&&P&&['READY','FINISHED'].includes(S.lifecycle)&&!S.finishDisplay?.active){
      if(V==='track'){header();return b2TrackView()}
      if(V==='racers'){header();return b2RacersView()}
    }
    return b2BaseRender();
  };
  $('#trackNav').onclick=()=>{viewPinned=true;V='track';render()};
  $('#racersNav').onclick=()=>{viewPinned=true;V='racers';render()};
})();
(function(){
  const c1BaseRender=window.render;
  const c1Esc=value=>String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  const c1Copy=value=>({lane1Label:String(value?.lane1Label||''),lane2Label:String(value?.lane2Label||''),lane1Graphic:Number(value?.lane1Graphic||0),lane2Graphic:Number(value?.lane2Graphic||0)});
  let c1Draft=null,c1Dirty=false,c1Loading=false,c1Saving=false,c1Request=0,c1Message='';
  function c1SettingsLinks(){
    if($('#settingsNetwork'))return;
    const panel=document.createElement('section');
    panel.className='card';
    panel.innerHTML='<h2>Connection and support</h2><div class="actions"><button class="btn" id="settingsNetwork">Network</button><button class="btn" id="settingsDiagnostics">Diagnostics</button></div>';
    panel.querySelector('#settingsNetwork').onclick=()=>networkPage();
    panel.querySelector('#settingsDiagnostics').onclick=()=>diagnosticsPage();
    A.prepend(panel);
  }
  function c1CanEdit(){return C?.isMaster===true&&S?.lifecycle==='READY'}
  function c1Capture(){if(!c1Draft)return;c1Draft.lane1Label=$('#c1Lane1Label').value;c1Draft.lane2Label=$('#c1Lane2Label').value;c1Draft.lane1Graphic=Number($('#c1Lane1Graphic').value);c1Draft.lane2Graphic=Number($('#c1Lane2Graphic').value);c1Dirty=true}
  function c1ApplyEligibility(){
    const enabled=c1CanEdit()&&!c1Saving,notice=c1Message||(c1CanEdit()?'':'Only the controlling Race Director may change the Taster while P&amp;P is READY.');
    for(const id of ['c1Lane1Label','c1Lane2Label','c1Lane1Graphic','c1Lane2Graphic','c1Save','c1Restore']){const element=$('#'+id);if(element)element.disabled=!enabled}
    const cancel=$('#c1Cancel');if(cancel)cancel.disabled=!c1Dirty||c1Saving;
    const message=$('#c1Message');if(message)message.innerHTML=c1Esc(notice);
  }
  function c1Page(){
    if(!c1Draft)return;const enabled=c1CanEdit()&&!c1Saving,disabled=enabled?'':'disabled',active=document.activeElement?.id;
    const notice=c1Message||(c1CanEdit()?'':'Only the controlling Race Director may change the Taster while P&amp;P is READY.');
    A.innerHTML='<section class="hero"><div class="eye">INTEGRATED DISPLAY</div><h1>Taster presentation</h1><p class="muted">These labels and built-in graphics are remembered for standalone use. They never change racer identities.</p></section><section class="card"><div class="form"><label>Lane 1 label</label><input id="c1Lane1Label" maxlength="24" '+disabled+'></div><div class="form"><label>Lane 1 graphic</label><select id="c1Lane1Graphic" '+disabled+'><option value="0">Green MGB</option><option value="1">Red E-Type</option></select></div><div class="form"><label>Lane 2 label</label><input id="c1Lane2Label" maxlength="24" '+disabled+'></div><div class="form"><label>Lane 2 graphic</label><select id="c1Lane2Graphic" '+disabled+'><option value="0">Green MGB</option><option value="1">Red E-Type</option></select></div><div class="actions"><button class="btn primary" id="c1Save" '+disabled+'>SAVE TASTER</button><button class="btn" id="c1Cancel" '+(c1Dirty&&!c1Saving?'':'disabled')+'>CANCEL</button><button class="btn" id="c1Restore" '+disabled+'>RESTORE FACTORY TASTER</button></div><p class="muted" id="c1Message">'+c1Esc(notice)+'</p></section><section class="card deferred"><h2>Still deferred</h2><p class="muted">Audio preferences require the separate C2 playback implementation.</p></section>';
    $('#c1Lane1Label').value=c1Draft.lane1Label;$('#c1Lane2Label').value=c1Draft.lane2Label;
    $('#c1Lane1Graphic').value=String(c1Draft.lane1Graphic);$('#c1Lane2Graphic').value=String(c1Draft.lane2Graphic);
    for(const id of ['c1Lane1Label','c1Lane2Label','c1Lane1Graphic','c1Lane2Graphic'])$('#'+id).oninput=$('#'+id).onchange=()=>c1Capture();
    $('#c1Save').onclick=()=>c1Save(false);$('#c1Restore').onclick=()=>c1Save(true);$('#c1Cancel').onclick=()=>{c1Draft=null;c1Dirty=false;c1Message='Unsaved Taster changes discarded.';c1Load()};
    c1ApplyEligibility();
    c1SettingsLinks();
    if(active&&$('#'+active)&&!c1Saving)$('#'+active).focus();
  }
  async function c1Load(){if(c1Loading||c1Draft)return;c1Loading=true;const request=++c1Request;try{const value=await G('/taster/preferences');if(request!==c1Request||V!=='settings'||c1Draft)return;c1Draft=c1Copy(value);c1Page()}catch(_){if(request===c1Request&&V==='settings'&&!c1Draft){c1Message='P&amp;P could not read its committed Taster preferences.';A.innerHTML='<section class="card"><h1>Taster presentation unavailable</h1><p class="muted">'+c1Message+'</p></section>';c1SettingsLinks()}}finally{c1Loading=false}}
  async function c1Save(factory){if(c1Saving)return;if(!c1CanEdit()){c1Message='Taster preferences can only change while P&amp;P is READY.';return c1ApplyEligibility()}c1Capture();if(factory&&!window.confirm('Restore the factory Taster labels and graphics? Race, track and racer settings are unchanged.'))return;c1Saving=true;c1ApplyEligibility();try{const path=factory?'/request/taster/preferences/restore-factory':'/request/taster/preferences';const body=factory?{confirmed:true}:c1Draft;const response=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});const result=await response.json();if(result.accepted){c1Draft=null;c1Dirty=false;c1Message=factory?'Factory Taster restored.':'Taster preferences saved.'}else c1Message=result.result||'P&amp;P rejected the Taster preferences.'}catch(_){c1Message='Taster preferences could not be saved.'}finally{c1Saving=false;if(V==='settings'){if(c1Draft)c1Page();else c1Load()}}}
  window.render=function(){
    if(S&&P&&V==='settings'&&['READY','FINISHED'].includes(S.lifecycle)&&!S.finishDisplay?.active){
      header();
      if(c1Draft&&$('#c1Lane1Label'))c1ApplyEligibility();
      else if(c1Draft)c1Page();
      else {
        if(!$('#settingsNetwork'))A.innerHTML='<section class="card"><h1>Settings</h1><p>Reading Taster preferences…</p></section>';
        c1Load();
      }
      c1SettingsLinks();
      return;
    }
    return c1BaseRender();
  };
})();
(function(){
  const base=window.render, esc=value=>String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  const fields=[['Clock',1],['Lane',2],['Racer',4],['Laps',8],['Gap ahead',16],['Position',32],['Last lap',64],['Best lap',128]];
  const factory={name:'Factory default',association:0,cycle:false,screens:[{fields:15,limit:2,dwell:5}]};
  let open=false,loading=false,loadFailed=false,saving=false,data=null,draft=null,screenIndex=0,draftPage=0,appliedPreviewAt=0,message='',playing=false,playTimer=0,playIndex=0,renderedDirector=false;
  const clone=x=>JSON.parse(JSON.stringify(x));
  const director=()=>C?.isMaster===true;
  async function read(){if(loading)return;loading=true;try{data=await G('/taster/auxiliary');loadFailed=false;if(!draft){draft=clone(data.profiles.find(x=>x.name===data.selected)||factory);screenIndex=0}}catch(_){data=null;loadFailed=true;message='Auxiliary display configurations are unavailable.'}finally{loading=false;page()}}
  async function post(body){if(!director()){message='Only the controlling Race Director can change the auxiliary display.';page();return false}saving=true;page();try{const r=await fetch('/request/taster/auxiliary',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});const result=await r.json();if(!r.ok||!result.accepted){message=result.result||'P&P rejected this configuration.';return false}message='Configuration updated.';return true}catch(_){message='The Core did not confirm the configuration update.';return false}finally{saving=false}}
  function rowCount(){
    const actual=Array.isArray(S?.entries)?S.entries.length:0;
    const proposed=Array.isArray(P?.entries)?P.entries.length:0;
    return Math.max(1,Math.min(2,actual||proposed||Number(S?.entryCount)||Number(P?.proposedLanes)||2));
  }
  function pageCount(screen){
    if(!screen)return 1;
    if(S?.lifecycle==='FINISHED')return Math.max(1,Math.ceil(rowCount()/Math.max(1,Number(screen.limit)||1)));
    if(!(Number(screen.fields)&~1))return 1;
    return Math.max(1,Math.ceil(rowCount()/Math.max(1,Number(screen.limit)||1)));
  }
  function pageItems(config){
    if(!config?.screens?.length)return [];
    const selected=config.cycle?config.screens:config.screens.slice(0,1);
    return selected.flatMap((screen,i)=>Array.from({length:pageCount(screen)},(_,p)=>({screen:i,page:p,dwell:Math.max(2,Number(screen.dwell)||2)})));
  }
  function auxiliaryMode(){const mode=String(S?.sessionMode||'').toUpperCase();return mode&&mode!=='NONE'?mode:String(P?.mode||'LAP_RACE').toUpperCase()}
  function auxiliaryClock(){
    if(!S)return '00:00';
    if(auxiliaryMode()==='ENDURANCE'){
      const us=S.lifecycle==='READY'?Number(S.durationMinutes||P?.durationMinutes||0)*60000000:Number(S.remainingDuration||0);
      return clock(us);
    }
    if(S.lifecycle==='READY')return '00:00';
    const start=Number(S.scheduledGo||0),now=Number(S.systemTime||0);
    if(start&&now>=start)return clock(now-start);
    return clock(Number(S.run?.elapsedUs||0));
  }
  function fieldValue(bit,e,mode){
    if(bit===2)return String(e.lane??'—');
    if(bit===4){const id=Number(e.mugId||0),catalog=typeof b2RacersData!=='undefined'?b2RacersData?.racers:[];const match=Array.isArray(catalog)?catalog.find(x=>Number(x.id||x.mugId)===id):null;return e.name||e.racerName||match?.name||(id?'MUG '+id:'—')}
    if(bit===8)return mode.includes('LAP')?String(e.laps||0)+' / '+String(S?.lapTarget||P?.lapTarget||0):String(e.laps||0);
    if(bit===16)return e.gapKind==='TIME'&&Number(e.gapTimeUs)>0?'+'+sec(e.gapTimeUs):Number(e.lapsBehind)>0?'+'+e.lapsBehind+' L':'—';
    if(bit===32)return e.position||'—';
    if(bit===64)return sec(e.lastLapTime);
    if(bit===128)return sec(e.bestLapTime);
    return '—';
  }
  function preview(config,index,id,pageIndex=0){
    const svg=$('#'+id);
    if(!svg||!config?.screens?.length)return;
    const screen=config.screens[Math.min(index,config.screens.length-1)]||config.screens[0];
    const lifecycle=String(S?.lifecycle||'READY').toUpperCase();
    const mode=auxiliaryMode();
    const practice=mode.includes('PRACTICE');
    const finished=lifecycle==='FINISHED';
    const start=S?.startPresentation||{};
    const startPhase=String(start.phase||'NONE').toUpperCase();
    const pageCountNow=pageCount(screen),pg=Math.max(0,Math.min(Number(pageIndex)||0,pageCountNow-1));
    const proposed=Array.isArray(P?.entries)?P.entries:[];
    const actual=Array.isArray(S?.entries)?S.entries:[];
    let entries=lifecycle==='READY'?(proposed.length?proposed:actual):actual;
    if(!entries.length)entries=Array.from({length:rowCount()},(_,i)=>({lane:i+1}));
    const per=Math.max(1,Number(screen.limit)||1);
    const rows=entries.slice(pg*per,pg*per+per);
    const clockText=auxiliaryClock();
    const clockLabel=mode==='ENDURANCE'?(lifecycle==='READY'?'TARGET TIME':S?.durationExpired?'OVERTIME':'TIME LEFT'):'ELAPSED';
    const onlyClock=!!(Number(screen.fields)&1)&&!(Number(screen.fields)&~1);
    let columns=fields.filter(([,bit])=>bit!==1&&(Number(screen.fields)&bit));
    if(practice)columns=columns.filter(([,bit])=>bit!==16&&bit!==32);
    if(finished)columns=fields.filter(([,bit])=>[2,4,8,64,128].includes(bit)||( !practice&&bit===32));
    let out='<rect width="800" height="480" fill="#000c19"/>';
    const run=S?.run;
    if(!finished&&mode==='TIMED_STAGE'&&run){
      const status=run.dnf?'DNF':run.warning?'FALSE START':run.sealed?'FINISHED':run.launched?'RUNNING':lifecycle==='STARTING'?'START SEQUENCE':'READY';
      const racer=entries.find(e=>Number(e.lane)===1);
      const time=run.dnf?'DNF':sec(run.sealed?run.adjustedUs:run.elapsedUs);
      out+='<text x="400" y="44" text-anchor="middle" fill="#ffcf20" font-size="30" font-weight="800">'+esc(status)+'</text>';
      out+='<text x="400" y="105" text-anchor="middle" fill="#f1f5fa" font-size="34" font-weight="700">'+esc(racer?fieldValue(4,racer,mode):'—')+'</text>';
      out+='<text x="400" y="155" text-anchor="middle" fill="#a8bacd" font-size="22">TIMED STAGE · '+esc(lifecycle)+'</text>';
      out+='<text x="400" y="290" text-anchor="middle" fill="#ffcf20" font-size="88" font-weight="800">'+esc(time)+'</text>';
      out+='<text x="400" y="380" text-anchor="middle" fill="#a8bacd" font-size="30">BEST · '+esc(sec(S?.sessionFastestLap))+'</text>';
      svg.innerHTML=out;return;
    }
    if(!finished&&mode==='DRAG'&&run){
      const labels=['PRE-STAGE','STAGE','AMBER 1','AMBER 2','AMBER 3','GREEN','RED'];
      const status=run.dnf?'DNF':run.red?(run.sealed?'RED LIGHT':'RED LIGHT · RUN'):run.sealed?'RESULT':run.launched?'RUNNING':run.light===5?'GO':'START SEQUENCE';
      out+='<text x="400" y="34" text-anchor="middle" fill="#ffcf20" font-size="28" font-weight="800">'+esc(status)+'</text>';
      labels.forEach((label,i)=>{
        const on=i===1&&run.staging===1?'#fff5ad':i>=2&&i<=4&&run.light>=2&&run.light<=4&&(run.light===4||i===run.light-1)?'#ffb000':i===5&&run.light===5&&!run.red?'#45d477':i===6&&(run.red||run.light===6)?'#ff4850':'#28313b';
        const y=78+i*50;
        out+='<text x="135" y="'+(y+7)+'" fill="#a8bacd" font-size="20" font-weight="700">'+label+'</text><circle cx="270" cy="'+y+'" r="19" fill="'+on+'"/>';
      });
      out+='<text x="560" y="190" text-anchor="middle" fill="#a8bacd" font-size="24">ELAPSED TIME</text><text x="560" y="270" text-anchor="middle" fill="#ffcf20" font-size="72" font-weight="800">'+esc(sec(run.elapsedUs))+'</text><text x="560" y="355" text-anchor="middle" fill="#f1f5fa" font-size="24">REACTION '+esc((Number(run.reactionUs)>=0?'+':'')+sec(Math.abs(Number(run.reactionUs)||0)))+'</text>';
      svg.innerHTML=out;return;
    }
    if(onlyClock&&!finished){
      out+='<text x="400" y="155" text-anchor="middle" fill="#a8bacd" font-size="20" font-weight="700">'+esc(clockLabel)+'</text>';
      out+='<text x="400" y="265" text-anchor="middle" fill="#f1f5fa" font-size="108" font-weight="800">'+esc(clockText)+'</text>';
    }else{
      if(finished)out+='<text x="400" y="34" text-anchor="middle" fill="#ffcf20" font-size="28" font-weight="800">'+(practice?'PRACTICE SUMMARY':'RACE COMPLETE')+'</text>';
      if(Number(screen.fields)&1&&!finished){
        out+='<text x="36" y="37" fill="#a8bacd" font-size="14" font-weight="700">'+esc(clockLabel)+'</text>';
        out+='<text x="400" y="63" text-anchor="middle" fill="#ffcf20" font-size="42" font-weight="800">'+esc(clockText)+'</text>';
      }else if(!finished&&!columns.length){
        out+='<text x="400" y="58" text-anchor="middle" fill="#ffcf20" font-size="28" font-weight="800">'+esc(mode.replaceAll('_',' '))+'</text>';
      }
      const top=finished?88:(Number(screen.fields)&1)?112:96;
      const height=finished?350:354;
      if(columns.length){
        const width=744/columns.length;
        const labels=columns.map(([label])=>label.toUpperCase());
        const values=columns.map(([,bit])=>rows.map(e=>fieldValue(bit,e,mode)));
        out+='<rect x="28" y="'+(top-26)+'" width="744" height="26" rx="4" fill="#101f32"/>';
        columns.forEach(([,bit],j)=>{
          const x=28+j*width+width/2,label=labels[j],maxValue=Math.max(label.length,...values[j].map(v=>String(v).length));
          const headSize=Math.max(9,Math.min(16,width/(maxValue*.62)));
          out+='<text x="'+x+'" y="'+(top-8)+'" text-anchor="middle" fill="#a8bacd" font-size="'+headSize+'" font-weight="700">'+esc(label)+'</text>';
        });
        const rowHeight=Math.min(126,height/Math.max(1,rows.length));
        rows.forEach((entry,i)=>{
          const y=top+i*rowHeight;
          out+='<rect x="28" y="'+y+'" width="744" height="'+(rowHeight-5)+'" rx="8" fill="'+(i%2?'#17283a':'#23364a')+'"/>';
          columns.forEach(([,bit],j)=>{
            const value=fieldValue(bit,entry,mode),x=28+j*width+width/2;
            const size=Math.max(10,Math.min(24,(width-8)/(Math.max(1,String(value).length)*.62),rowHeight*.34));
            out+='<text x="'+x+'" y="'+(y+rowHeight*.62)+'" text-anchor="middle" fill="#f1f5fa" font-size="'+size+'" font-weight="700">'+esc(value)+'</text>';
          });
        });
      }else if(!finished){
        out+='<text x="400" y="245" text-anchor="middle" fill="#a8bacd" font-size="22">No applicable fields</text>';
      }
      if(start.active&&['COUNTDOWN','RESUME_COUNTDOWN','GO'].includes(startPhase)){
        const resuming=startPhase==='RESUME_COUNTDOWN';
        if(!resuming){
          const green=startPhase==='GO'&&!!start.green;
          out+='<rect x="0" y="0" width="800" height="480" fill="#000c19"/>';
          out+='<text x="400" y="110" text-anchor="middle" fill="'+(green?'#36df70':'#ffcf20')+'" font-size="54" font-weight="800">'+(green?'GO!':'START')+'</text>';
          for(let n=0;n<5;n++)out+='<circle cx="'+(100+n*150)+'" cy="260" r="58" fill="'+(green?'#36df70':n<Number(start.redLightsLit||0)?'#ef3434':'#35404a')+'"/>';
        }else{
          const paused=lifecycle==='PAUSED',go=startPhase==='GO';
          out+='<rect x="225" y="180" width="350" height="115" rx="13" fill="#091521" fill-opacity=".76" stroke="'+(paused?'#ffcf20':go?'#36df70':'#a8bacd')+'" stroke-width="2"/>';
          out+='<text x="400" y="212" text-anchor="middle" fill="'+(go?'#36df70':'#ffcf20')+'" font-size="30" font-weight="800">'+(paused?'PAUSED':go?'GO!':'RESUME')+'</text>';
          for(let n=0;n<5;n++)out+='<circle cx="'+(280+n*60)+'" cy="258" r="22" fill="'+(go&&start.green?'#36df70':n<Number(start.redLightsLit||0)?'#ef3434':'#35404a')+'"/>';
        }
      }else if(lifecycle==='PAUSED'){
        out+='<rect x="225" y="180" width="350" height="115" rx="13" fill="#091521" fill-opacity=".76" stroke="#ffcf20" stroke-width="2"/><text x="400" y="250" text-anchor="middle" fill="#ffcf20" font-size="34" font-weight="800">PAUSED</text>';
      }
    }
    out+='<text x="400" y="466" text-anchor="middle" fill="#a8bacd" font-size="14">800 × 480 · '+esc(config.name)+' · screen '+(index+1)+' · page '+(pg+1)+' / '+pageCountNow+'</text>';
    svg.innerHTML=out;
  }
  function appliedCursor(config){
    const items=pageItems(config);
    if(!items.length)return {screen:0,page:0,total:0,index:0};
    const active=S&&(['STARTING','RACING','PAUSED','RESTARTING','FINISHED'].includes(S.lifecycle)||S.finishDisplay?.active);
    if(!active)return {screen:0,page:0,total:items.length,index:0};
    const totalSeconds=items.reduce((sum,x)=>sum+x.dwell,0);
    let offset=Math.floor(Math.max(0,Date.now()-appliedPreviewAt)/1000)%Math.max(1,totalSeconds),index=0;
    for(;index<items.length-1&&offset>=items[index].dwell;index++)offset-=items[index].dwell;
    return {screen:items[index].screen,page:items[index].page,total:items.length,index};
  }
  function refreshPreviews(){
    const q=pageItems(draft);draftPage=Math.min(draftPage,pageCount(draft.screens[screenIndex])-1);const item=playing&&q.length?q[playIndex%q.length]:{screen:screenIndex,page:draftPage};
    preview(draft,item.screen,'auxDraftPreview',item.page);
    const applied=appliedCursor(data.applied);
    preview(data.applied,applied.screen,'auxAppliedPreview',applied.page);
    const draftInfo=$('#auxDraftPageInfo');
    if(draftInfo)draftInfo.textContent='Draft preview · screen '+(item.screen+1)+' · lane page '+(item.page+1)+' / '+pageCount(draft.screens[item.screen]);
    const appliedInfo=$('#auxAppliedPageInfo');
    if(appliedInfo)appliedInfo.textContent='Applied display · screen '+(applied.screen+1)+' · page '+(applied.page+1)+' / '+pageCount(data.applied.screens[applied.screen]||data.applied.screens[0])+' · '+(applied.index+1)+' / '+applied.total;
  }
  function augmentUi(){
    const buttonDisabled=director()&&!saving?'':'disabled';
    const previousApply=$('#auxApply');if(previousApply)previousApply.remove();
    const previousPlay=$('#auxPreviewPlay');if(previousPlay)previousPlay.remove();
    const screenButtons=A.querySelectorAll('[data-aux-screen]');
    screenButtons.forEach(button=>{
      const i=Number(button.dataset.auxScreen),screen=draft.screens[i];
      if(!screen)return;
      const names=fields.filter(([,bit])=>Number(screen.fields)&bit).map(([name])=>name);
      button.innerHTML='<b>Screen '+(i+1)+'</b><br><small>'+esc(names.join(', '))+' · '+pageCount(screen)+' lane page(s) · '+screen.dwell+' s</small>';
    });
    const draftSvg=$('#auxDraftPreview');
    if(draftSvg)draftSvg.insertAdjacentHTML('afterend','<div class="actions"><button class="btn" id="auxDraftPrev" type="button">Previous page</button><span id="auxDraftPageInfo"></span><button class="btn" id="auxDraftNext" type="button">Next page</button></div>');
    const hasMultiplePages=pageCount(draft.screens[screenIndex])>1;
    const items=pageItems(draft),total=items.reduce((sum,x)=>sum+x.dwell,0);
    const section=document.createElement('section');section.className='card';
    section.innerHTML='<h2>Complete sequence</h2><div class="actions" id="auxTimeline">'+items.map((x,i)=>{
      const screen=draft.screens[x.screen],first=x.page*screen.limit+1,last=Math.min(rowCount(),(x.page+1)*screen.limit);
      const lanes=Number(screen.fields)&~1?'Lanes '+first+'–'+last:'Clock only';
      return '<button class="btn" type="button" data-aux-sequence="'+i+'">Screen '+(x.screen+1)+' · '+lanes+' · '+x.dwell+' s</button>';
    }).join('')+'</div><div class="actions"><strong id="auxCycleTotal">Total cycle: '+total+' s</strong><button class="btn" id="auxPlaySequence" type="button">'+(playing?'Stop sequence':'Play sequence')+'</button><button class="btn primary" id="auxApply" type="button" '+buttonDisabled+'>Apply to Integrated Display</button></div>';
    A.appendChild(section);
    const appliedCard=document.createElement('section');appliedCard.className='card';
    appliedCard.innerHTML='<h2>Applied Integrated Display · live parent data</h2><svg id="auxAppliedPreview" viewBox="0 0 800 480" aria-label="Applied Taster display"></svg><p class="muted" id="auxAppliedPageInfo"></p><small>Follows current race state; applying a draft does not interrupt timing or control.</small>';
    A.appendChild(appliedCard);
    A.querySelectorAll('[data-aux-sequence]').forEach(button=>button.onclick=()=>{
      const x=items[Number(button.dataset.auxSequence)];if(!x)return;screenIndex=x.screen;draftPage=x.page;page();
    });
    $('#auxDraftPrev').onclick=()=>{draftPage=(draftPage+pageCount(draft.screens[screenIndex])-1)%pageCount(draft.screens[screenIndex]);refreshPreviews()};
    $('#auxDraftPrev').disabled=!hasMultiplePages;$('#auxDraftNext').disabled=!hasMultiplePages;
    $('#auxDraftNext').onclick=()=>{draftPage=(draftPage+1)%pageCount(draft.screens[screenIndex]);refreshPreviews()};
    $('#auxPlaySequence').onclick=()=>{
      if(playing){stopPreview();page();return}
      playing=true;playIndex=0;const first=pageItems(draft)[0];if(first){screenIndex=first.screen;draftPage=first.page}schedulePreview();page();
    };
    if($('#auxPreviewPlay'))$('#auxPreviewPlay').textContent=playing?'Stop sequence':'Play sequence';
    if($('#auxApply'))$('#auxApply').textContent='Apply to Integrated Display';
    syncSequenceSummary();
  }
  function syncSequenceSummary(){
    const screenButtons=A.querySelectorAll('[data-aux-screen]');
    screenButtons.forEach(button=>{
      const i=Number(button.dataset.auxScreen),screen=draft.screens[i];
      if(!screen)return;
      const names=fields.filter(([,bit])=>Number(screen.fields)&bit).map(([name])=>name);
      button.innerHTML='<b>Screen '+(i+1)+'</b><br><small>'+esc(names.join(', '))+' · '+pageCount(screen)+' lane page(s) · '+screen.dwell+' s</small>';
    });
    const items=pageItems(draft),total=items.reduce((sum,item)=>sum+item.dwell,0),timeline=$('#auxTimeline');
    if(timeline)timeline.innerHTML=items.map((item,i)=>{
      const screen=draft.screens[item.screen],first=item.page*screen.limit+1,last=Math.min(rowCount(),(item.page+1)*screen.limit);
      const lanes=Number(screen.fields)&~1?'Lanes '+first+'–'+last:'Clock only';
      return '<button class="btn" type="button" data-aux-sequence="'+i+'">Screen '+(item.screen+1)+' · '+lanes+' · '+item.dwell+' s</button>';
    }).join('');
    if(timeline)timeline.querySelectorAll('[data-aux-sequence]').forEach(button=>button.onclick=()=>{const item=items[Number(button.dataset.auxSequence)];if(!item)return;screenIndex=item.screen;draftPage=item.page;page()});
    const totalNode=$('#auxCycleTotal');
    if(totalNode)totalNode.textContent='Total cycle: '+total+' s';
  }
  function leave(){stopPreview();open=false;draft=null;loadFailed=false;window.render()}function page(){if(!open||V!=='settings')return;if(!data){A.innerHTML='<section class="card"><h1>Auxiliary Screen Configurator</h1><p>'+esc(loadFailed?message:'Loading saved configurations…')+'</p>'+(loadFailed?'<div class="actions"><button class="btn" id="auxBack">Back to Integrated Display settings</button><button class="btn primary" id="auxRetry">Retry</button></div>':'')+'</section>';if(loadFailed){$('#auxBack').onclick=leave;$('#auxRetry').onclick=()=>{loadFailed=false;message='';read()}}else if(!loading)read();return}if(!draft)draft=clone(factory);if(!draft.screens.length)draft.screens=[clone(factory.screens[0])];screenIndex=Math.min(screenIndex,draft.screens.length-1);const s=draft.screens[screenIndex],enabled=director()&&!saving,disabled=enabled?'':'disabled',ordering=draft.cycle?'<div class="actions"><button class="btn" id="auxUp" '+disabled+' '+(screenIndex===0?'disabled':'')+'>Move up</button><button class="btn" id="auxDown" '+disabled+' '+(screenIndex===draft.screens.length-1?'disabled':'')+'>Move down</button><button class="btn" id="auxRemove" '+disabled+' '+(draft.screens.length<2?'disabled':'')+'>Delete screen</button></div>':'';
    A.innerHTML=`<section class="hero"><div class="eye">SMUGLAND · SETTINGS · INTEGRATED DISPLAY</div><h1>Auxiliary Screen Configurator</h1><p class="muted">Apply changes to the auxiliary display without changing race timing or control.</p><div class="actions"><button class="btn" id="auxBack">Back to Integrated Display settings</button></div></section><section class="card"><h2>Configuration</h2><div class="actions"><select id="auxProfile" aria-label="Saved configuration">${['Factory default',...data.profiles.map(x=>x.name)].map(name=>`<option ${name===data.selected?'selected':''}>${esc(name)}</option>`).join('')}</select><button class="btn" id="auxSave" ${disabled} ${data.selected==='Factory default'?'disabled':''}>Save</button><button class="btn" id="auxSaveAs" ${disabled}>Save As</button><button class="btn" id="auxRename" ${disabled} ${data.selected==='Factory default'?'disabled':''}>Rename</button><button class="btn" id="auxDelete" ${disabled} ${data.selected==='Factory default'?'disabled':''}>Delete</button><label>Race type <select id="auxAssociation" ${disabled} ${data.selected==='Factory default'?'disabled':''}>${[['Manual',0],['Laps',1],['Practice',2],['Endurance',3],['Timed Stage',4],['Drag',5]].map(([name,value])=>`<option value="${value}" ${Number(draft.association)===value?'selected':''}>${name}</option>`).join('')}</select></label><button class="btn" id="auxRestore" ${disabled}>Restore auxiliary display defaults</button></div><p class="muted">Factory default is protected. Save and Apply are independent.</p></section><div class="grid"><section class="card"><h2>Display sequence</h2><label><input type="checkbox" id="auxCycle" ${draft.cycle?'checked':''} ${disabled}> Cycle between screens</label><div class="actions">${(draft.cycle?draft.screens:draft.screens.slice(0,1)).map((screen,i)=>`<button class="btn ${i===screenIndex?'primary':''}" data-aux-screen="${i}">Screen ${i+1} · ${screen.dwell}s · ${Math.max(1,Math.ceil(2/screen.limit))} page(s)</button>`).join('')}${draft.cycle?'<button class="btn" id="auxAdd" '+disabled+'>+ Add screen</button>':''}</div><h2>Screen ${screenIndex+1} contents</h2><div class="actions">${[['Clock only',1],['Lap counts',10],['Standings',46],['All',255]].map(([name,mask])=>`<button class="btn" data-aux-preset="${mask}" ${disabled}>${name}</button>`).join('')}</div><div class="configFields">${fields.map(([name,bit])=>`<label class="checkline"><input type="checkbox" data-aux-field="${bit}" ${s.fields&bit?'checked':''} ${disabled}> ${name}</label>`).join('')}</div>${ordering}<div class="actions"><label>Lanes per page <select id="auxLimit" ${(disabled||!(Number(s.fields)&~1))?'disabled':''}>${[1,2,3,4,5,6,7,8].map(n=>`<option ${s.limit===n?'selected':''}>${n}</option>`).join('')}</select></label><label>Seconds per page <input id="auxDwell" type="number" min="2" max="60" value="${s.dwell}" ${disabled}></label></div><div class="actions"><button class="btn" id="auxPreviewPlay">${playing?'Stop sequence preview':'Preview sequence'}</button><button class="btn primary" id="auxApply" ${disabled}>Apply</button></div><p id="auxMessage" class="muted">${esc(message|| (director()?'Draft changes are not applied until you choose Apply to Integrated Display.':'Only the controlling Race Director can edit this display.'))}</p></section><section class="card"><h2>Draft preview · 800 × 480</h2><svg id="auxDraftPreview" viewBox="0 0 800 480" aria-label="Draft 800 by 480 auxiliary display preview"></svg></section></div>`;
    renderedDirector=director();augmentUi();refreshPreviews();
    $('#auxBack').onclick=leave;$('#auxProfile').onchange=async e=>{const name=e.target.value;const profile=name==='Factory default'?factory:data.profiles.find(x=>x.name===name);if(!profile)return;if(await post({action:'select',name})){data.selected=name;draft=clone(profile);screenIndex=0;draftPage=0;message='Loaded for editing. Applied display is unchanged.'}page()};
    $('#auxCycle').onchange=e=>{draft.cycle=e.target.checked;if(!draft.cycle){screenIndex=0;draftPage=0}page()};$('#auxAdd')?.addEventListener('click',()=>{draft.screens.push({fields:10,limit:2,dwell:10});screenIndex=draft.screens.length-1;page()});
    A.querySelectorAll('[data-aux-screen]').forEach(b=>b.onclick=()=>{screenIndex=Number(b.dataset.auxScreen);draftPage=0;page()});A.querySelectorAll('[data-aux-preset]').forEach(b=>b.onclick=()=>{draft.screens[screenIndex].fields=Number(b.dataset.auxPreset);page()});
    A.querySelectorAll('[data-aux-field]').forEach(box=>box.onchange=()=>{const bit=Number(box.dataset.auxField);s.fields=box.checked?s.fields|bit:s.fields&~bit;if(!s.fields)s.fields=1;page()});
    $('#auxLimit').onchange=e=>{s.limit=Number(e.target.value);page()};$('#auxDwell').onchange=e=>{s.dwell=Math.max(2,Math.min(60,Math.trunc(Number(e.target.value)||2)));e.target.value=String(s.dwell);syncSequenceSummary();refreshPreviews()};$('#auxAssociation').onchange=e=>{draft.association=Number(e.target.value)};
    $('#auxUp')?.addEventListener('click',()=>{if(screenIndex){[draft.screens[screenIndex-1],draft.screens[screenIndex]]=[draft.screens[screenIndex],draft.screens[screenIndex-1]];screenIndex--;draftPage=0;page()}});$('#auxDown')?.addEventListener('click',()=>{if(screenIndex+1<draft.screens.length){[draft.screens[screenIndex+1],draft.screens[screenIndex]]=[draft.screens[screenIndex],draft.screens[screenIndex+1]];screenIndex++;draftPage=0;page()}});$('#auxRemove')?.addEventListener('click',()=>{if(draft.screens.length>1){draft.screens.splice(screenIndex,1);screenIndex=0;draftPage=0;page()}});
    const current=()=>({name:draft.name,association:Number(draft.association||0),cycle:!!draft.cycle,screens:draft.screens});
    $('#auxApply').onclick=async()=>{if(await post({action:'apply',config:current()})){data.applied=clone(current());appliedPreviewAt=Date.now();message='Applied to the auxiliary display.'}page()};
    $('#auxSave').onclick=async()=>{draft.name=data.selected;const config=current(),conflict=data.profiles.find(x=>x.name!==data.selected&&Number(x.association)===Number(config.association)&&Number(config.association)>0);if(conflict&&!confirm('Replace the race-type association currently used by '+conflict.name+'?'))return;if(await post({action:'save',saveAs:false,config})){message='Saved. Apply remains separate.';await read()}page()};
    $('#auxSaveAs').onclick=async()=>{const name=prompt('Configuration name',data.selected==='Factory default'?'My display':data.selected+' copy');if(name===null)return;const previousName=draft.name,previousAssociation=draft.association;draft.name=name.trim();draft.association=0;if(await post({action:'save',saveAs:true,config:current()})){data.selected=draft.name;message='Saved as '+draft.name+'. Apply remains separate.';await read()}else{draft.name=previousName;draft.association=previousAssociation}page()};
    $('#auxRename').onclick=async()=>{const name=prompt('New configuration name',data.selected);if(!name)return;if(await post({action:'rename',oldName:data.selected,newName:name.trim()})){data.selected=name.trim();draft.name=data.selected;message='Configuration renamed.';await read()}page()};
    $('#auxDelete').onclick=async()=>{if(!confirm('Delete '+data.selected+'? The applied configuration remains active.'))return;if(await post({action:'delete',name:data.selected})){message='Configuration deleted.';data=null;draft=null;await read()}page()};
    $('#auxRestore').onclick=async()=>{if(!confirm('Apply the protected factory auxiliary display defaults? Saved named configurations are kept.'))return;if(await post({action:'restore',confirmed:true})){data.applied=clone(factory);data.selected='Factory default';draft=clone(factory);screenIndex=0;draftPage=0;appliedPreviewAt=Date.now();message='Factory defaults applied; named configurations retained.'}page()};
  }
  function schedulePreview(){
    if(!playing||!draft?.screens.length)return;
    const items=pageItems(draft);if(!items.length)return;
    const item=items[playIndex%items.length];screenIndex=item.screen;draftPage=item.page;
    refreshPreviews();
    playTimer=setTimeout(()=>{playIndex=(playIndex+1)%items.length;schedulePreview()},item.dwell*1000);
  }
  function stopPreview(){playing=false;if(playTimer){clearTimeout(playTimer);playTimer=0}}
  const observer=new MutationObserver(()=>{if(V!=='settings'||open||!A)return;if($('#auxConfiguratorLaunch'))return;const card=document.createElement('section');card.className='card';card.innerHTML='<h2>Auxiliary display</h2><p class="muted">Configure the SMUG-controlled 800 × 480 Integrated Display.</p><button class="btn primary" id="auxConfiguratorLaunch">OPEN SCREEN CONFIGURATOR</button>';A.appendChild(card);$('#auxConfiguratorLaunch').onclick=()=>{open=true;data=null;draft=null;loadFailed=false;message='';page();read()}});
  if(A)observer.observe(A,{childList:true,subtree:false});const previous=window.render;window.render=function(){if(open&&V==='settings'){header();if(!data||!draft||renderedDirector!==director())page();else refreshPreviews();return}return previous()};setInterval(()=>{if(open&&V==='settings'&&data&&draft)refreshPreviews()},250);
})();
</script>
)PPHTML";
