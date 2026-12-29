const fs = require('node:fs');
const assert = require('node:assert/strict');

function extractPoll(text) {
  const start = text.indexOf('async function poll(');
  assert.notEqual(start, -1, 'poll() exists');
  const open = text.indexOf('{', start);
  let depth = 0, quote = null, escaped = false, end = -1;
  for (let i = open; i < text.length; i++) {
    const ch = text[i];
    if (quote) {
      if (escaped) escaped = false;
      else if (ch === '\\\\') escaped = true;
      else if (ch === quote) quote = null;
      continue;
    }
    if (ch === "'" || ch === '"' || ch === '`') { quote = ch; continue; }
    if (ch === '{') depth++;
    else if (ch === '}' && --depth === 0) { end = i + 1; break; }
  }
  assert.notEqual(end, -1, 'poll() closes');
  return text.slice(start, end);
}

async function reconnect(page, initialContext, serverContext, trigger = 'reconnect') {
  const requests = [];
  let renderedContext = null;
  const scope = {
    polling: false, pollDirty: false, performance: { now: () => 100 },
    activeLatencyTrace: null, diagnosticPresentationTracePending: false,
    diagnosticPresentationTraceId: 0, diagnosticPresentationCorrelation: 0,
    S: { lifecycle: 'RACING', sessionMode: 'LAP_RACE', run: true,
         historySequence: 0, finishDisplay: { active: false } },
    P: { proposalRevision: 1 }, C: initialContext, V: 'home',
    lastLifecycle: 'RACING', selectedHistorySequence: null,
    resultData: null, resultDataKey: null, resultDataHistorySequence: 0,
    detailsData: null, detailsDataKey: null, practiceData: null,
    viewPinned: true, setupRunning: false, setupDesired: null,
    setupRenderedRevision: 0,
    readTimedState: async () => ({ value: {
      lifecycle: 'RACING', sessionMode: 'LAP_RACE', run: true,
      historySequence: 0, finishDisplay: { active: false }
    } }),
    tracedGet: async path => {
      requests.push(path);
      return path === '/context' ? serverContext : {};
    },
    specialMode: () => false, markSynchronised() {},
    diagnosticObservation() {}, applyProposal() {},
    render() { renderedContext = scope.C; }, header() {},
    $: () => null, markOffline() {}, setTimeout() {},
    console: { log() {} }, drainSetup() {}, refreshSetupStart() {},
    updateStaging() {}
  };
  const poll = await new Function('scope',
    `with (scope) { return (async () => { ${extractPoll(page)}; return poll; })(); }`)(scope);
  await poll(trigger);
  return { requests, context: scope.C, renderedContext };
}

async function main() {
  const source = fs.readFileSync('firmware/browser/normal_browser.html', 'utf8');
  const embedded = fs.readFileSync('firmware/include/pp/normal_browser_page.inc', 'utf8');
  for (const [name, page] of [['source', source], ['production embed', embedded]]) {
    const previousOwner = await reconnect(page,
      { hasMaster: true, isMaster: true, ownerConnected: false,
        takeoverPending: false, takeoverRequestedByThis: false },
      { hasMaster: true, isMaster: false, ownerConnected: true,
        takeoverPending: false, takeoverRequestedByThis: false });
    assert.deepEqual(previousOwner.requests, ['/context'], name);
    assert.equal(previousOwner.context.isMaster, false, name);
    assert.equal(previousOwner.renderedContext.isMaster, false, name);

    const newOwner = await reconnect(page,
      { hasMaster: true, isMaster: false, ownerConnected: true,
        takeoverPending: false, takeoverRequestedByThis: false },
      { hasMaster: true, isMaster: true, ownerConnected: true,
        takeoverPending: false, takeoverRequestedByThis: false });
    assert.equal(newOwner.context.isMaster, true, name);
    assert.equal(newOwner.renderedContext.isMaster, true, name);

    const returningOwner = await reconnect(page,
      { hasMaster: true, isMaster: true, ownerConnected: false,
        takeoverPending: false, takeoverRequestedByThis: false },
      { hasMaster: true, isMaster: true, ownerConnected: true,
        takeoverPending: true, takeoverRequestedByThis: false });
    assert.equal(returningOwner.context.takeoverPending, true, name);
    assert.equal(returningOwner.renderedContext.takeoverPending, true, name);

    const ordinaryLap = await reconnect(page,
      { hasMaster: true, isMaster: true, ownerConnected: true,
        takeoverPending: false, takeoverRequestedByThis: false },
      { hasMaster: true, isMaster: false, ownerConnected: true,
        takeoverPending: false, takeoverRequestedByThis: false }, 'sse');
    assert.deepEqual(ordinaryLap.requests, [], name);
  }
  process.stdout.write('browser authority reconnect regression PASS (two clients, ownership transfer, pending prompt; source + production embed)\\n');
}

main().catch(error => { console.error(error); process.exitCode = 1; });
