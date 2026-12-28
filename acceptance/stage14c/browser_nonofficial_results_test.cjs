const { readFileSync } = require('node:fs');
const assert = require('node:assert/strict');
const vm = require('node:vm');

const page = readFileSync('firmware/include/pp/normal_browser_page.inc', 'utf8');
function section(start, end) {
  const first = page.indexOf(start);
  const last = page.indexOf(end, first);
  assert(first >= 0 && last > first, start);
  return page.slice(first, last);
}

const setup = {
  base: { mode: 'LAP_RACE', finishPolicy: 2, lapTarget: 10, durationMinutes: 10 },
  setupDesired: null,
  setupError: '',
  V: 'setup',
  displayCandidate() { return setup.base; },
  candidateEqual(a, b) { return JSON.stringify(a) === JSON.stringify(b); },
  render() {},
  drainSetup() {},
};
vm.createContext(setup);
vm.runInContext(section('function change(patch,defer)', 'function mb('), setup);
setup.change({ mode: 'ENDURANCE' });
assert.equal(setup.setupDesired.finishPolicy, 1);
assert.equal(setup.setupDesired.durationMinutes, 10);
setup.base.finishPolicy = 0;
setup.change({ mode: 'ENDURANCE' });
assert.equal(setup.setupDesired.finishPolicy, 0);
setup.base.finishPolicy = 2;
setup.change({ mode: 'OPEN_PRACTICE' });
assert.equal(setup.setupDesired.finishPolicy, 2);

const resultView={sec:us=>(us/1000000).toFixed(2)};
vm.createContext(resultView);
vm.runInContext(section('function resultGap(e,r)', 'function settingsRouteActive('),resultView);
const sealedResult={sealed:true,valid:true,deadHeat:false,entries:[
 {rank:1,completed:true,tied:false,completionTime:61720000,lapsBehind:0},
 {rank:2,completed:true,tied:false,completionTime:62760000,lapsBehind:0},
]};
assert.equal(resultView.resultGap(sealedResult.entries[1],sealedResult),'+1.04 s');
assert.equal(resultView.resultGap({...sealedResult.entries[1],completionTime:61720000},sealedResult),'\u2014');
assert.equal(resultView.resultGap({...sealedResult.entries[1],lapsBehind:1},sealedResult),'+1 lap');
const routeView={};
vm.createContext(routeView);
vm.runInContext(section('function settingsRouteActive(', 'function renderResults('),routeView);
assert.equal(routeView.settingsRouteActive({lifecycle:'FINISHED',finishDisplay:{active:true}},'settings'),true);
assert.equal(routeView.settingsRouteActive({lifecycle:'READY'},'settings'),true);
assert.equal(routeView.settingsRouteActive({lifecycle:'RACING'},'settings'),false);
async function checkResult(state, selected, expectedPath) {
  const view = {
    S: { lifecycle: 'FINISHED', historySequence: 0, persistencePending: false, ...state },
    selectedHistorySequence: selected,
    V: 'results',
    A: {},
    resultData: null,
    resultDataKey: null,
    resultDataHistorySequence: null,
    async G(path) { view.path = path; return { sealed: true }; },
    resultTimingPending() { return false; },
    renderResults() { view.rendered = true; },
  };
  vm.createContext(view);
  vm.runInContext(section('async function results()', 'function simpleView('), view);
  await view.results();
  assert.equal(view.path, expectedPath);
  if (expectedPath) assert(view.rendered);
  else assert.match(view.A.innerHTML, /Saving result/);
}

(async () => {
  await checkResult({ simulatedSession: true }, null, '/results');
  await checkResult({ simulatedSession: false }, null, '/results');
  await checkResult({ persistencePending: true }, null, undefined);
  await checkResult({ historySequence: 14 }, null, '/results');
  await checkResult({ persistencePending: true }, 14, '/results?sequence=14');
  console.log('Endurance setup and non-official Browser results PASS');
})().catch(error => { console.error(error); process.exitCode = 1; });
