// Exercise the embedded view helpers with read-only controller snapshots.
const fs=require('node:fs'), vm=require('node:vm'), assert=require('node:assert/strict');
const html=fs.readFileSync('firmware/include/pp/normal_browser_page.inc','utf8');
const start=html.indexOf('function specialMode('),end=html.indexOf('function fields()',start);
assert(start>=0 && end>start);
const S={run:{elapsedUs:6710000,reactionUs:-80000,red:1,sealed:1,launched:1,light:6},
         lifecycle:'FINISHED',sessionMode:'DRAG'};
const A={}, C={isMaster:false}, elements={};
const context={A,S,C,$:id=>elements[id]||null};
vm.runInNewContext(html.slice(start,end),context);
context.specialRun();
assert.match(A.innerHTML,/RED LIGHT/);
assert.match(A.innerHTML,/6\.710 s/);
assert.match(A.innerHTML,/-0\.080 s/);
assert.doesNotMatch(A.innerHTML,/<button/);
S.sessionMode='TIMED_STAGE';
S.run={elapsedUs:7000000,adjustedUs:12000000,penaltyUs:5000000,lastSplitUs:7000000,sealed:1,splits:1};
S.lapTarget=1;
context.specialRun();
assert.match(A.innerHTML,/Stage time 7\.000 s/);
assert.match(A.innerHTML,/Adjusted 12\.000 s/);
S.run.warning=1; S.run.sealed=0; C.isMaster=true;
context.specialRun();
assert.match(A.innerHTML,/Confirm position and restart/);
S.run.staging=1;
elements['#stageCue']={};
context.specialFields({mode:'DRAG'},{});
assert.equal(elements['#stageCue'].textContent,'Roll back');
console.log('Embedded Browser view helpers PASS');
