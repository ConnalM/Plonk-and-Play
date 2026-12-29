/* Browser-engine evidence only: intercepted JSON, no firmware or device access. */
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { chromium } = require('playwright');
const { execFileSync } = require('node:child_process');

const root = path.resolve(__dirname, '..', '..');
const html = fs.readFileSync(path.join(root, 'firmware', 'browser', 'normal_browser.html'), 'utf8');
const generated = fs.readFileSync(path.join(root, 'firmware', 'include', 'pp', 'normal_browser_page.inc'), 'utf8');
const firmwareHtml = generated.match(/R"PPHTML\(([\s\S]*)\)PPHTML";\s*$/)[1];
assert.doesNotMatch(generated, /id="devDrawer"|ENABLE SIMULATED RACE/,
  'checked-in Browser payload must be production-gated');
const python = process.env.PYTHON || (process.platform === 'win32' ? 'python' : 'python3');
const engineeringOutput = execFileSync(python,
  [path.join(__dirname, 'browser_engineering_fixture.py')],
  { cwd: root, encoding: 'utf8', maxBuffer: 2 * 1024 * 1024 });
const payloadPrefix = 'PP_ENGINEERING_PAYLOAD_BASE64=';
const payloadLines = engineeringOutput.split(/\r?\n/).filter(line => line.startsWith(payloadPrefix));
assert.equal(payloadLines.length, 1, 'engineering fixture must emit exactly one marked payload line');
const engineeringEncoded = payloadLines[0].slice(payloadPrefix.length);
assert.match(engineeringEncoded, /^[A-Za-z0-9+/]+={0,2}$/, 'engineering fixture payload is not valid base64');
const engineeringBytes = Buffer.from(engineeringEncoded, 'base64');
assert.equal(engineeringBytes.toString('base64'), engineeringEncoded, 'engineering fixture base64 did not round-trip canonically');
const engineeringGenerated = engineeringBytes.toString('utf8');
const engineeringMatch = engineeringGenerated.match(/R"PPHTML\(([\s\S]*)\)PPHTML";\s*$/);
assert.ok(engineeringMatch, 'engineering fixture did not decode to a complete firmware HTML raw string');
const engineeringHtml = engineeringMatch[1];
assert.match(engineeringGenerated, /ENABLE SIMULATED RACE/,
  'isolated engineering fixture must include the simulated-racing drawer');
const evidence = path.join(__dirname, 'evidence', 'browser-step-b2');
const browserInterfaceSource = fs.readFileSync(path.join(root, 'firmware', 'include', 'pp', 'browser_interface.h'), 'utf8');
const embedSource = fs.readFileSync(path.join(root, 'firmware', 'browser', 'embed_normal.py'), 'utf8');
const browserHtmlSource = fs.readFileSync(path.join(root, 'firmware', 'browser', 'normal_browser.html'), 'utf8');
assert.equal((browserHtmlSource.match(/\uFFFD/g) || []).length, 0, 'Browser source contains UTF-8 replacement characters');
assert.doesNotMatch(browserHtmlSource, /â€”|â€¦/, 'Browser source contains mojibake punctuation');
const previewSource = browserHtmlSource.slice(browserHtmlSource.indexOf('function fieldValue'), browserHtmlSource.indexOf('function appliedCursor'));
assert.doesNotMatch(previewSource, /raceEntryId/, 'auxiliary preview exposes an internal race entry id');
assert.match(browserHtmlSource, /Draft changes are not applied until you choose Apply to Integrated Display/);
function sourceHandler(name) {
  const start = browserInterfaceSource.indexOf(`static esp_err_t ${name}(`);
  assert.ok(start >= 0, `missing HTTP handler ${name}`);
  const end = browserInterfaceSource.indexOf('\n  static esp_err_t ', start + 1);
  return browserInterfaceSource.slice(start, end < 0 ? undefined : end);
}
for (const name of ['state', 'notice', 'browserLapDisplayed', 'browserObservationRoute',
  'contextRoute', 'proposalRoute', 'bootstrapDiagnostic', 'networkStatusRoute', 'health']) {
  assert.match(sourceHandler(name), /httpd_resp_set_hdr\(request,\s*"Connection",\s*"close"\)/,
    `short-lived HTTP response missing for ${name}`);
}
assert.equal((generated.match(/\uFFFD/g) || []).length, 0, 'generated Browser HTML contains UTF-8 replacement characters');
assert.equal((embedSource.match(/\uFFFD/g) || []).length, 0, 'embed script contains UTF-8 replacement characters');
assert.match(generated, /diagnosticObservationBusy/, 'diagnostic requests are not coalesced');
assert.equal((generated.match(/Promise\.all/g) || []).length, 0, 'idle polling contains parallel request bursts');
assert.match(engineeringGenerated, /ENABLE SIMULATED RACE/, 'engineering fixture sidebar was not embedded');
assert.match(embedSource, /PP_CORE_ENGINEERING_SIMULATION/, 'Core engineering build gate is missing');
fs.mkdirSync(evidence, { recursive: true });

const state = () => ({ lifecycle: 'READY', sessionMode: 'NONE', finishDisplay: { active: false }, entries: [], resultSealed: false });
const context = model => ({ hasMaster: true, isMaster: model.isMaster !== false, role: 'Race Director' });
const proposal = revision => ({ proposalRevision: revision, mode: 'LAP_RACE', lapTarget: 10, durationMinutes: 5, finishBehaviour: 'IMMEDIATE', startable: true, entries: [{ lane: 1, mugId: 7 }, { lane: 2, mugId: 77 }], supportedModes: [] });
const fullTrack = device => ({
  assignments: [{ lane: 1, device, capability: 8 }, { lane: 2, device: 20, capability: 2 }],
  detectors: [
    { device, capability: 8, observedDevice: device, observedCapability: 8, availability: 'AVAILABLE', health: 'HEALTHY', replacementRequired: false },
    { device: 20, capability: 2, observedDevice: 21, observedCapability: 2, availability: 'MISSING', health: 'FAULT', replacementRequired: true },
    { device: 30, capability: 3, observedDevice: 0, observedCapability: 0, availability: 'UNKNOWN', health: 'UNKNOWN', replacementRequired: false },
  ],
});
const fullRacers = suffix => ({
  racers: [
    { id: 1, builtin: true, name: 'MUG 1' },
    { id: 7, builtin: false, name: 'Åsa & <Racer> ' + '長い名前'.repeat(12) + suffix },
  ],
  assignments: [
    { lane: 1, mugId: 7, name: 'Åsa & <Racer> ' + '長い名前'.repeat(12) + suffix, selectable: true, reconciliationRequired: false, status: 'ACTIVE' },
    { lane: 2, mugId: 77, name: 'Guest 77', selectable: false, reconciliationRequired: true, status: 'UNKNOWN' },
  ],
});

async function mockedPage(browser, viewport, model) {
  const page = await browser.newPage({ viewport });
  const errors = [];
  page.on('pageerror', error => errors.push(String(error)));
  page.on('console', message => { if (message.type() === 'error') errors.push(message.text()); });
  await page.route('**/*', async route => {
    const request = route.request();
    const pathname = new URL(request.url()).pathname;
    const json = body => route.fulfill({ status: 200, contentType: 'application/json', body: JSON.stringify(body) });
    if (pathname === '/') return route.fulfill({ status: 200, contentType: 'text/html', body: model.useEngineeringHtml ? engineeringHtml : model.useFirmwareHtml ? firmwareHtml : html });
    if (pathname === '/events') return route.fulfill({ status: 200, contentType: 'text/event-stream', body: 'event: heartbeat\ndata: {}\n\n' });
    if (request.method() === 'POST') {
      model.posts.push({ pathname, method: request.method() });
      if (pathname.startsWith('/request/')) model.writes.push({ pathname, method: request.method() });
      if (pathname === '/request/mug/create') {
        const submitted = JSON.parse(request.postData() || '{}');
        model.createBodies.push(submitted);
        if (!context(model).isMaster) return route.fulfill({
          status: 403, contentType: 'application/json', body: JSON.stringify({ accepted: false, result: 'PERMISSION_DENIED' }),
        });
        if (model.mugStorageUnavailable) return route.fulfill({
          status: 503, contentType: 'application/json', body: JSON.stringify({ accepted: false, result: 'STORAGE_UNAVAILABLE' }),
        });
        model.racers.racers.push({ id: 3, builtin: false, name: submitted.name });
        return route.fulfill({
          status: 202, contentType: 'application/json', body: JSON.stringify({ accepted: true, result: 'ACCEPTED', id: 3 }),
        });
      }
      if (pathname === '/request/taster/preferences') {
        if (model.preferenceFailure) return json({ accepted: false, result: 'Storage unavailable' });
        model.preferences = JSON.parse(request.postData() || '{}');
        return json({ accepted: true });
      }
      if (pathname === '/request/taster/preferences/restore-factory') {
        model.preferences = { lane1Label: 'LANE 1', lane2Label: 'LANE 2', lane1Graphic: 0, lane2Graphic: 1 };
        return json({ accepted: true });
      }
      if (pathname === '/request/taster/auxiliary') {
        const submitted = JSON.parse(request.postData() || '{}');
        model.auxiliaryActions.push(submitted);
        if (submitted.action === 'apply') model.auxiliary.applied = submitted.config;
        if (submitted.action === 'save') {
          const name = submitted.config.name;
          const index = model.auxiliary.profiles.findIndex(profile => profile.name === name);
          if (index < 0) model.auxiliary.profiles.push(submitted.config);
          else model.auxiliary.profiles[index] = submitted.config;
          if (submitted.saveAs) model.auxiliary.selected = name;
        }
        if (submitted.action === 'select') model.auxiliary.selected = submitted.name;
        if (submitted.action === 'rename') {
          const profile = model.auxiliary.profiles.find(item => item.name === submitted.oldName);
          if (profile) profile.name = submitted.newName;
          model.auxiliary.selected = submitted.newName;
        }
        if (submitted.action === 'delete' && model.auxiliaryDeleteRejected) return json({ accepted: false, result: 'DELETE_REJECTED' });
        if (submitted.action === 'delete') {
          model.auxiliary.profiles = model.auxiliary.profiles.filter(item => item.name !== submitted.name);
          model.auxiliary.selected = 'Factory default';
        }
        if (submitted.action === 'restore') {
          model.auxiliary.selected = 'Factory default';
          model.auxiliary.applied = { name: 'Factory default', association: 0, cycle: false, screens: [{ fields: 15, limit: 2, dwell: 5 }] };
        }
        return json({ accepted: true });
      }
      return route.fulfill({ status: 204 });
    }
    if (pathname === '/state') return json(state());
    if (pathname === '/proposal') return json(proposal(model.revision));
    if (pathname === '/context') return json(context(model));
    if (pathname === '/taster/preferences') return json(model.preferences || { lane1Label: 'LANE 1', lane2Label: 'LANE 2', lane1Graphic: 0, lane2Graphic: 1 });
    if (pathname === '/taster/auxiliary') {
      model.auxiliaryReads = (model.auxiliaryReads || 0) + 1;
      if (model.delayAuxiliaryRead) {
        model.delayAuxiliaryRead = false;
        if (model.onAuxiliaryReadStarted) model.onAuxiliaryReadStarted();
        await new Promise(resolve => { model.releaseAuxiliaryRead = resolve; });
      }
      if (model.auxiliaryUnavailable) return route.fulfill({ status: 503, contentType: 'application/json', body: '{"available":false}' });
      return json(model.auxiliary);
    }
    if (pathname === '/track/setup') {
      model.trackRequests += 1;
      if (model.delayTrack) await new Promise(resolve => setTimeout(resolve, model.delayTrack));
      if (model.trackFailure) return route.fulfill({ status: 503, contentType: 'application/json', body: '{}' });
      return json({ proposalRevision: model.revision, laneCount: model.laneCount || 2, ...(model.track || fullTrack(10)) });
    }
    if (pathname === '/racers') {
      model.racerRequests += 1;
      if (model.racersFailure) return route.fulfill({ status: 503, contentType: 'application/json', body: '{}' });
      return json({ proposalRevision: model.revision, ...(model.racers || fullRacers('')) });
    }
    return json({});
  });
  await page.goto('http://pp.test/', { waitUntil: 'domcontentloaded' });
  await page.waitForFunction(() => document.getElementById('status').textContent !== 'CONNECTING');
  model.posts.length = 0;
  return { page, errors };
}

async function assertReadable(page) {
  const result = await page.evaluate(() => {
    const entries = [...document.querySelectorAll('.entry')];
    return {
      documentOverflow: document.documentElement.scrollWidth > window.innerWidth + 1,
      clipped: entries.some(entry => {
        const box = entry.getBoundingClientRect();
        return box.width <= 0 || box.right > window.innerWidth + 1 || box.left < -1;
      }),
      overlap: entries.some(entry => {
        const children = [...entry.children].map(child => child.getBoundingClientRect());
        return children.length > 1 && children[0].right > children[1].left + 1;
      }),
    };
  });
  assert.equal(result.documentOverflow, false, 'unexpected document-level horizontal overflow');
  assert.equal(result.clipped, false, 'entry is clipped by the viewport');
  assert.equal(result.overlap, false, 'entry columns overlap');
}

async function show(page, selector, title, readyText, screenshot) {
  await page.locator(selector).click();
  await page.getByRole('heading', { name: title, exact: true }).waitFor();
  await page.waitForFunction(text => document.getElementById('app').innerText.includes(text), readyText);
  await page.screenshot({ path: screenshot, fullPage: true });
  await assertReadable(page);
}

async function assertTasterPresentation(browser, viewport) {
  const model = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0 };
  const { page, errors } = await mockedPage(browser, viewport, model);
  await page.locator('#settingsNav').click();
  await page.getByRole('heading', { name: 'Taster presentation', exact: true }).waitFor();
  const field = page.locator('#c1Lane1Label');
  await field.fill('Slow editor');
  await field.evaluate(element => { element.focus(); element.setSelectionRange(4, 4); });
  await page.evaluate(async () => { await window.poll('reconnect'); });
  assert.equal(await field.inputValue(), 'Slow editor', 'poll overwrote an unsaved label');
  assert.deepEqual(await field.evaluate(element => ({ focused: document.activeElement === element, start: element.selectionStart, end: element.selectionEnd })),
                   { focused: true, start: 4, end: 4 }, 'poll disrupted the editor cursor');
  model.isMaster = false;
  await page.evaluate(async () => { await window.poll('reconnect'); });
  assert.equal(await field.inputValue(), 'Slow editor', 'authority loss overwrote an unsaved label');
  assert.equal(await field.isDisabled(), true, 'authority loss left the editor writable');
  model.isMaster = true;
  await page.evaluate(async () => { await window.poll('reconnect'); });
  assert.equal(await field.inputValue(), 'Slow editor', 'reconnect overwrote an unsaved label');
  assert.equal(await field.isDisabled(), false, 'reconnect did not restore eligible edit controls');
  model.preferenceFailure = true;
  await page.locator('#c1Save').click();
  await page.getByText('Storage unavailable').waitFor();
  assert.equal(await field.inputValue(), 'Slow editor', 'failed Save discarded the draft');
  model.preferenceFailure = false;
  await page.locator('#c1Save').click();
  await page.getByText('Taster preferences saved.').waitFor();
  assert.equal(model.preferences.lane1Label, 'Slow editor', 'Save did not use the edited label');
  if (viewport.width >= 800) {
    await page.locator('#resultsNav').click();
    await page.getByRole('heading', { name: 'Results', exact: true }).waitFor();
    await page.locator('#history').click();
    await page.getByRole('heading', { name: 'Completed Sessions', exact: true }).waitFor();
    await page.locator('#settingsNav').click();
    await page.locator('#c1Lane1Label').waitFor();
    await page.locator('#setupNav').click();
    await page.locator('#start').waitFor();
    await page.locator('#settingsNav').click();
    await page.locator('#c1Lane1Label').waitFor();
  }
  await page.screenshot({ path: path.join(evidence, 'taster-presentation-' + viewport.name + '.png'), fullPage: true });
  await assertReadable(page);
  assertNoUnexpectedErrors(errors, 'C1 Browser exception or console error');
  await page.close();
}

async function assertAuxiliaryConfigurator(browser) {
  const config = { name: 'Track night', association: 0, cycle: false, screens: [{ fields: 15, limit: 2, dwell: 5 }] };
  const model = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0,
    useEngineeringHtml: true, auxiliaryActions: [], auxiliary: { available: true, selected: config.name, applied: structuredClone(config), profiles: [structuredClone(config)] } };
  const { page, errors } = await mockedPage(browser, { width: 1280, height: 900 }, model);
  await page.locator('#settingsNav').click();
  await page.getByRole('heading', { name: 'Taster presentation', exact: true }).waitFor();
  await page.getByRole('button', { name: 'OPEN SCREEN CONFIGURATOR' }).click();
  await page.getByRole('heading', { name: 'Auxiliary Screen Configurator', exact: true }).waitFor();
  await page.locator('#auxDraftPageInfo').waitFor();
  await page.locator('#auxAppliedPageInfo').waitFor();
  assert.equal(await page.locator('#auxUp').count(), 0, 'screen reorder controls must be hidden when cycling is off');
  assert.equal(await page.locator('#auxTimeline').evaluate(el => !!(el.compareDocumentPosition(document.querySelector('#auxAppliedPreview')) & Node.DOCUMENT_POSITION_FOLLOWING)), true, 'Applied preview must follow the full sequence controls');
  assert.match(await page.locator('#auxMessage').innerText(), /not applied until you choose Apply/);
  await page.locator('#auxLimit').selectOption('1');
  await page.getByRole('button', { name: /Lanes 1–1/ }).waitFor();
  await page.getByRole('button', { name: /Lanes 2–2/ }).waitFor();
  await page.locator('#auxDraftNext').click();
  await page.getByText('lane page 2 / 2', { exact: false }).waitFor();
  await page.evaluate(() => window.render());
  await page.locator('#auxCycle').check();
  await page.locator('#auxAdd').click();
  for (const id of ['#auxUp', '#auxDown', '#auxRemove'])
    assert.equal(await page.locator(id).count(), 1, id + ' must appear once for a cycling sequence');
  assert.equal(await page.locator('#auxCycleTotal').innerText(), 'Total cycle: 20 s');
  assert.equal(await page.locator('.configFields').evaluate(el => getComputedStyle(el).display), 'grid', 'V21 field choices must use the designed grid');
  assert.equal(await page.locator('.configFields').evaluate(el => getComputedStyle(el).gridTemplateColumns.split(' ').length), 2, 'V21 field choices must render in two columns');
  await page.locator('#auxDwell').fill('11');
  await page.getByRole('button', { name: 'Clock only', exact: true }).click();
  assert.equal(await page.locator('#auxLimit').isDisabled(), true, 'blur after dwell edit dropped the Clock only click');
  assert.equal(await page.locator('#auxDwell').inputValue(), '11', 'dwell edit was not retained');
  assert.equal(await page.locator('#auxCycleTotal').innerText(), 'Total cycle: 21 s', 'total cycle stayed stale after dwell edit');
  assert.match(await page.locator('[data-aux-screen="1"]').innerText(), /Clock.*1 lane page\(s\).*11 s/, 'screen card details were lost after dwell edit');
  assert.match(await page.locator('#auxTimeline').innerText(), /Screen 2.*Clock only.*11 s/, 'complete sequence stayed stale after dwell edit');
  await page.locator('[data-aux-sequence="2"]').click();
  assert.equal(await page.locator('#auxDwell').inputValue(), '11', 'refreshed complete sequence controls lost navigation');
  await page.locator('#auxUp').click();
  assert.equal(await page.locator('#auxUp').isDisabled(), true, 'Move up did not reorder the added screen');
  await page.locator('#auxDown').click();
  assert.equal(await page.locator('#auxUp').isDisabled(), false, 'Move down did not restore sequence order');
  await page.locator('#auxCycle').uncheck();
  await page.getByRole('button', { name: 'Clock only', exact: true }).click();
  assert.equal(await page.locator('#auxLimit').isDisabled(), true, 'Clock only should disable lane pagination');
  await page.locator('#auxPlaySequence').click();
  await page.getByRole('button', { name: 'Stop sequence', exact: true }).waitFor();
  await page.locator('#auxPlaySequence').click();
  await page.locator('#auxApply').click();
  await page.getByText('Applied to the auxiliary display.').waitFor();
  assert.equal(model.auxiliary.applied.screens[0].fields, 1, 'Apply did not deliver Clock only');
  await page.evaluate(() => {
    S.lifecycle = 'FINISHED';
    S.resultSealed = true;
    S.deadHeat = false;
    S.entries = [
      { lane: 1, rank: 1, position: 1, name: 'MUG 1', laps: 10, bestLapTime: 59870000, finishDurationUs: 62760000 },
      { lane: 2, rank: 2, position: 2, name: 'MUG 2', laps: 10, bestLapTime: 69870000, finishDurationUs: 63800000 },
    ];
    window.render();
  });
  const finishedPreview = await page.locator('#auxDraftPreview').evaluate(svg => svg.innerHTML);
  assert.match(finishedPreview, /FINISH TIME/, 'competitive V21 FINISHED preview omitted Finish time');
  assert.doesNotMatch(finishedPreview, />LAST LAP</, 'competitive V21 FINISHED preview retained Last lap');
  assert.equal((finishedPreview.match(/stroke-width="2"/g) || []).length, 1,
    'V21 FINISHED preview must highlight only the unique winner');
  // Leaving Settings while the configurator is open must close its render
  // interception. Returning to Settings must rebuild the real Settings DOM.
  for (const target of ['results', 'history', 'setup']) {
    await page.evaluate(view => { V = view; window.render(); }, target);
    await page.evaluate(() => { V = 'settings'; window.render(); });
    await page.locator('#c1Lane1Label').waitFor();
    assert.equal(await page.locator('#auxConfiguratorLaunch').count(), 1,
      'returning from ' + target + ' left the configurator over the previous view');
    await page.locator('#auxConfiguratorLaunch').click();
    await page.getByRole('heading', { name: 'Auxiliary Screen Configurator', exact: true }).waitFor();
    await page.locator('#auxApply').click();
    await page.getByText('Applied to the auxiliary display.').waitFor();
  }
  // A lifecycle change invalidates Settings while the modal editor is still open.
  await page.evaluate(() => { S.lifecycle = 'RACING'; window.render(); });
  await page.waitForFunction(() => !document.querySelector('#auxDraftPreview'));
  await page.evaluate(() => { S.lifecycle = 'FINISHED'; window.render(); });
  await page.locator('#c1Lane1Label').waitFor();
  await page.locator('#auxAssociation').selectOption('1');
  page.once('dialog', dialog => dialog.accept('Race night'));
  await page.locator('#auxSaveAs').click();
  assert.equal(model.auxiliary.applied.screens[0].fields, 1, 'Save As applied an unsaved draft');
  await page.getByLabel('Saved configuration').selectOption('Race night');
  assert.equal(model.auxiliary.profiles.find(item => item.name === 'Race night').association, 0, 'Save As did not reset association to Manual');
  assert.ok(model.auxiliaryActions.some(item => item.action === 'save' && item.saveAs === true));
  page.once('dialog', dialog => dialog.accept('Sprint night'));
  await page.locator('#auxRename').click();
  await page.getByLabel('Saved configuration').selectOption('Factory default');
  await page.getByLabel('Saved configuration').selectOption('Sprint night');
  await page.getByText('Loaded for editing. Applied display is unchanged.').waitFor();
  assert.equal(model.auxiliary.selected, 'Sprint night', 'Select did not update saved selection');
  model.auxiliaryDeleteRejected = true;
  page.once('dialog', dialog => dialog.accept());
  await page.locator('#auxDelete').click();
  await page.getByText('DELETE_REJECTED').waitFor();
  assert.equal(await page.getByLabel('Saved configuration').inputValue(), 'Sprint night',
    'rejected Delete changed the selected configuration');
  assert.equal(await page.locator('#auxDelete').isDisabled(), false,
    'rejected Delete left the configurator actions disabled');
  model.auxiliaryDeleteRejected = false;
  model.delayAuxiliaryRead = true;
  const deleteReadStarted = new Promise(resolve => { model.onAuxiliaryReadStarted = resolve; });
  page.once('dialog', dialog => dialog.accept());
  await page.locator('#auxDelete').click();
  await deleteReadStarted;
  await page.getByText('Loading saved configurations…').waitFor();
  assert.equal(await page.locator('#auxRestore').count(), 0,
    'Restore remained available while the post-delete reload was unresolved');
  assert.equal(await page.locator('#auxSave').count(), 0,
    'Save remained available while the post-delete reload was unresolved');
  assert.equal(model.auxiliaryActions.filter(item => item.action === 'restore').length, 0,
    'Restore request raced the post-delete reload');
  model.releaseAuxiliaryRead();
  await page.getByLabel('Saved configuration').waitFor();
  await page.getByLabel('Saved configuration').selectOption('Factory default');
  page.once('dialog', dialog => dialog.accept());
  await page.locator('#auxRestore').click();
  await page.getByText('Factory defaults applied; named configurations retained.').waitFor();
  for (const action of ['apply', 'save', 'rename', 'select', 'delete', 'restore'])
    assert.ok(model.auxiliaryActions.some(item => item.action === action), `missing configurator ${action} request`);
  assert.equal(model.auxiliary.applied.screens[0].fields, 15, 'Restore did not reapply factory configuration');
  await page.locator('#devTab').click();
  await page.locator('#devDrawer:not(.hide)').waitFor();
  assert.match(await page.locator('#devDrawer').innerText(), /ENABLE SIMULATED RACE/);
  await page.locator('#devArm').click();
  await page.getByText('Simulated session armed.', { exact: false }).waitFor();
  await page.locator('#devL1').click();
  await page.getByText('Lane 1 passage accepted', { exact: false }).waitFor();
  await page.locator('#devL2').click();
  await page.getByText('Lane 2 passage accepted', { exact: false }).waitFor();
  assert.ok(model.posts.some(item => item.pathname === '/fixture'), 'engineering sidebar did not request fixture operations');
  assertNoUnexpectedErrors(errors, 'auxiliary configurator / engineering sidebar browser exception');
  await page.close();
}

async function assertAuxiliaryLoadFailure(browser) {
  const model = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0,
    auxiliaryUnavailable: true, auxiliaryReads: 0, auxiliaryActions: [], auxiliary: { available: false, selected: 'Factory default', applied: null, profiles: [] } };
  const { page, errors } = await mockedPage(browser, { width: 1280, height: 900 }, model);
  await page.locator('#settingsNav').click();
  await page.getByRole('heading', { name: 'Taster presentation', exact: true }).waitFor();
  await page.getByRole('button', { name: 'OPEN SCREEN CONFIGURATOR' }).click();
  await page.getByText('Auxiliary display configurations are unavailable.').waitFor();
  await page.getByRole('button', { name: 'Retry', exact: true }).waitFor();
  await page.waitForTimeout(400);
  assert.equal(model.auxiliaryReads, 1, 'failed configuration load retried without user action');
  model.delayAuxiliaryRead = true;
  const retryReadStarted = new Promise(resolve => { model.onAuxiliaryReadStarted = resolve; });
  const retryResponse = page.waitForResponse(response => response.url().includes('/taster/auxiliary') && response.status() === 503);
  await page.getByRole('button', { name: 'Retry', exact: true }).click();
  await retryReadStarted;
  await page.getByText('Loading saved configurations…').waitFor();
  assert.equal(await page.locator('#auxRestore').count(), 0,
    'mutating actions became available while retry was loading');
  model.releaseAuxiliaryRead();
  await retryResponse;
  await page.getByText('Auxiliary display configurations are unavailable.').waitFor();
  assert.equal(await page.getByRole('button', { name: 'Retry', exact: true }).isDisabled(), false,
    'failed retry did not restore the retry action');
  await page.waitForTimeout(250);
  assert.equal(model.auxiliaryReads, 2, 'manual Retry did not remain bounded to one request');
  await page.getByRole('button', { name: 'Back to Integrated Display settings' }).click();
  await page.getByRole('heading', { name: 'Taster presentation', exact: true }).waitFor();
  assertNoUnexpectedErrors(errors, 'auxiliary load failure browser exception');
  await page.close();
}

async function assertSavedRacerCreation(browser) {
  const model = {
    revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0,
    useFirmwareHtml: true, racers: fullRacers(''), createBodies: [],
  };
  const { page, errors } = await mockedPage(browser, { width: 1024, height: 768 }, model);
  const name = 'PR48 Persistence Test';
  const field = page.locator('#newMugName');
  const create = page.getByRole('button', { name: 'Create named MUG' });
  const output = page.locator('#mugCreateStatus');
  const openRacers = async () => {
    await page.locator('#racersNav').click();
    await page.getByRole('heading', { name: 'Saved racers' }).waitFor();
  };
  const poll = () => page.evaluate(async () => { await window.poll('reconnect'); });

  await page.locator('#setupNav').click();
  await field.fill(name);
  model.revision++;
  await poll();
  assert.equal(await field.inputValue(), name, 'proposal refresh discarded the typed Racer name');
  model.isMaster = false;
  await poll();
  assert.equal(await create.isDisabled(), true, 'the spectator can create a Racer');
  assert.equal(await field.inputValue(), name, 'authority loss discarded the typed Racer name');
  assert.equal(model.createBodies.length, 0);
  model.isMaster = true;
  await poll();

  // Prime the catalogue at the same proposal revision used after creation.
  await openRacers();
  await page.locator('#setupNav').click();
  model.mugStorageUnavailable = true;
  await create.click();
  await page.waitForFunction(() => document.querySelector('#mugCreateStatus')?.textContent.includes('Storage is unavailable'));
  assert.equal(await field.inputValue(), name, 'storage rejection discarded the typed Racer name');
  model.mugStorageUnavailable = false;
  await create.click();
  await page.waitForFunction(() => document.querySelector('#mugCreateStatus')?.textContent === 'MUG 3 created.');
  await poll();
  assert.equal(await output.innerText(), 'MUG 3 created.', 'poll removed the create acknowledgement');
  await openRacers();
  await page.locator('#app').getByText(name, { exact: true }).waitFor();
  assert.deepEqual(model.createBodies, [{ name }, { name }]);
  assert.deepEqual(model.writes.map(write => write.pathname), ['/request/mug/create', '/request/mug/create']);
  assertNoUnexpectedErrors(errors, 'saved-Racer Browser exception');
  await page.close();
}

function assertNoUnexpectedErrors(errors, label) {
  const unexpected = errors.filter(error => !/Failed to load resource: the server responded with a status of 503 \(Service Unavailable\)/.test(error));
  assert.deepEqual(unexpected, [], label);
}

(async () => {
  const browser = await chromium.launch({ headless: true });
  try {
    for (const viewport of [
      { name: 'desktop', width: 1440, height: 900 },
      { name: 'tablet', width: 768, height: 1024 },
      { name: 'mobile', width: 390, height: 844 },
    ]) {
      const model = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0 };
      const { page, errors } = await mockedPage(browser, viewport, model);
      await show(page, '#trackNav', 'Track Setup', 'HEALTHY', path.join(evidence, 'track-' + viewport.name + '.png'));
      assert.match(await page.locator('#app').innerHTML(), /HEALTHY.*FAULT.*UNKNOWN/s);
      assert.equal(model.writes.length, 0, 'Track view issued a write request');
      await show(page, '#racersNav', 'Racers', 'Åsa', path.join(evidence, 'racers-' + viewport.name + '.png'));
      assert.match(await page.locator('#app').innerHTML(), /Åsa &amp; &lt;Racer&gt;/);
      assert.equal(model.writes.length, 0, 'Racers view issued a write request');
      assertNoUnexpectedErrors(errors, 'browser exception or console error');
      await page.close();
    }

    for (const viewport of [
      { name: 'desktop', width: 1440, height: 900 },
      { name: 'mobile', width: 390, height: 844 },
    ]) await assertTasterPresentation(browser, viewport);

    const empty = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0, track: { assignments: [], detectors: [] }, racers: { racers: [], assignments: [] } };
    const emptyPage = await mockedPage(browser, { width: 1440, height: 900 }, empty);
    await show(emptyPage.page, '#trackNav', 'Track Setup', 'No detector status is available.', path.join(evidence, 'track-empty.png'));
    assert.match(await emptyPage.page.locator('#app').innerText(), /No detector status is available/);
    await show(emptyPage.page, '#racersNav', 'Racers', 'No saved racer profiles are available.', path.join(evidence, 'racers-empty.png'));
    assert.match(await emptyPage.page.locator('#app').innerText(), /No saved racer profiles are available/);
    assertNoUnexpectedErrors(emptyPage.errors, 'empty-state browser exception');
    await emptyPage.page.close();

    const unavailable = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0, trackFailure: true, racersFailure: true };
    const unavailablePage = await mockedPage(browser, { width: 1440, height: 900 }, unavailable);
    await show(unavailablePage.page, '#trackNav', 'Track Setup', 'Detector information is unavailable.', path.join(evidence, 'track-unavailable.png'));
    assert.match(await unavailablePage.page.locator('#app').innerText(), /Detector information is unavailable/);
    const afterFailure = unavailable.trackRequests;
    await unavailablePage.page.waitForTimeout(250);
    assert.equal(unavailable.trackRequests, afterFailure, 'failed Track request retried without user action');
    await unavailablePage.page.locator('#b2TrackRetry').click();
    await unavailablePage.page.waitForTimeout(50);
    assert.equal(unavailable.trackRequests, afterFailure + 1, 'Track retry did not issue exactly one request');
    await show(unavailablePage.page, '#racersNav', 'Racers', 'Racer information is unavailable.', path.join(evidence, 'racers-unavailable.png'));
    assert.match(await unavailablePage.page.locator('#app').innerText(), /Racer information is unavailable/);
    assertNoUnexpectedErrors(unavailablePage.errors, 'unavailable-state browser exception');
    await unavailablePage.page.close();

    const revision = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0, track: fullTrack(10), racers: fullRacers('') };
    const revisionPage = await mockedPage(browser, { width: 768, height: 1024 }, revision);
    await show(revisionPage.page, '#trackNav', 'Track Setup', 'HEALTHY', path.join(evidence, 'track-revision-7.png'));
    revision.revision = 8; revision.track = fullTrack(88);
    await revisionPage.page.evaluate(async () => { await window.poll('reconnect'); });
    await revisionPage.page.waitForFunction(() => document.getElementById('app').innerText.includes('device 88 / capability 8'));
    assert.ok(revision.trackRequests >= 2, 'stale Track cache was not invalidated by proposal revision');
    await show(revisionPage.page, '#racersNav', 'Racers', 'Åsa', path.join(evidence, 'racers-revision-8.png'));
    revision.revision = 9; revision.racers = fullRacers(' · refreshed');
    await revisionPage.page.evaluate(async () => { await window.poll('reconnect'); });
    await revisionPage.page.waitForFunction(() => document.getElementById('app').innerText.includes('refreshed'));
    assert.ok(revision.racerRequests >= 2, 'stale Racer cache was not invalidated by proposal revision');
    assertNoUnexpectedErrors(revisionPage.errors, 'revision browser exception');
    await revisionPage.page.close();

    const delayed = { revision: 7, posts: [], writes: [], trackRequests: 0, racerRequests: 0, delayTrack: 150 };
    const delayedPage = await mockedPage(browser, { width: 390, height: 844 }, delayed);
    await delayedPage.page.locator('#trackNav').click();
    await delayedPage.page.locator('#racersNav').click();
    await delayedPage.page.getByRole('heading', { name: 'Racers', exact: true }).waitFor();
    await delayedPage.page.waitForTimeout(200);
    assert.match(await delayedPage.page.locator('#app').innerText(), /Saved racers/);
    assertNoUnexpectedErrors(delayedPage.errors, 'in-flight navigation browser exception');
    await delayedPage.page.close();
    await assertSavedRacerCreation(browser);
    await assertAuxiliaryConfigurator(browser);
    await assertAuxiliaryLoadFailure(browser);
  } finally {
    await browser.close();
  }
  console.log('V21 Chromium PASS: desktop/tablet/mobile Track and Racers plus C1 preferences, read-only routes, errors/retry, draft preservation, revision invalidation, in-flight navigation and saved Racer creation');
})().catch(error => { console.error(error.stack || error); process.exitCode = 1; });
