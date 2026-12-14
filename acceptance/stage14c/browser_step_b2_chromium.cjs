/* Browser-engine evidence only: intercepted JSON, no firmware or device access. */
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { chromium } = require('playwright');

const root = path.resolve(__dirname, '..', '..');
const html = fs.readFileSync(path.join(root, 'firmware', 'browser', 'normal_browser.html'), 'utf8');
const generated = fs.readFileSync(path.join(root, 'firmware', 'include', 'pp', 'normal_browser_page.inc'), 'utf8');
const firmwareHtml = generated.match(/R"PPHTML\(([\s\S]*)\)PPHTML";\s*$/)[1];
const evidence = path.join(__dirname, 'evidence', 'browser-step-b2');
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
    if (pathname === '/') return route.fulfill({ status: 200, contentType: 'text/html', body: model.useFirmwareHtml ? firmwareHtml : html });
    if (pathname === '/events') return route.fulfill({ status: 200, contentType: 'text/event-stream', body: 'event: heartbeat\ndata: {}\n\n' });
    if (request.method() === 'POST') {
      model.posts.push({ pathname, method: request.method() });
      if (pathname.startsWith('/request/')) model.writes.push({ pathname, method: request.method() });
      if (pathname === '/request/setup' && model.trackEdit) {
        model.assignment = request.postDataJSON();
        return route.fulfill({status:202,body:'{}'});
      }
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
      return route.fulfill({ status: 204 });
    }
    if (pathname === '/request-result' && model.trackAccepted) {
      model.revision++;
      model.track.assignments[1].device=model.assignment.lane2Device;
      model.track.assignments[1].capability=model.assignment.lane2Capability;
      return json({result:'ACCEPTED'});
    }
    if (pathname === '/request-result' && model.trackEdit) return json({result:'REJECTED',reason:'STORAGE_UNAVAILABLE'});
    if (pathname === '/state') return json(state());
    if (pathname === '/proposal') return json({...proposal(model.revision),...model.setup});
    if (pathname === '/context') return json(context(model));
    if (pathname === '/taster/preferences') return json(model.preferences || { lane1Label: 'LANE 1', lane2Label: 'LANE 2', lane1Graphic: 0, lane2Graphic: 1 });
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
  await page.screenshot({ path: path.join(evidence, 'taster-presentation-' + viewport.name + '.png'), fullPage: true });
  await assertReadable(page);
  assertNoUnexpectedErrors(errors, 'C1 Browser exception or console error');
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
  const lane1 = page.locator('#racerLane1'), lane2 = page.locator('#racerLane2');
  const apply = page.locator('#applyRacers');
  await lane2.waitFor();
  assert.equal(await lane2.inputValue(), '77');
  assert.ok(await apply.isDisabled(), 'unavailable remembered racer can be submitted');
  await lane2.selectOption('1');
  assert.ok(await apply.isEnabled());
  assert.ok(await lane1.locator('option[value="1"]').isDisabled());
  assert.equal(model.writes.length, 0);
  await field.fill(name);
  model.revision++;
  await poll();
  assert.equal(await field.inputValue(), name, 'proposal refresh discarded the typed Racer name');
  model.isMaster = false;
  await poll();
  assert.ok(await lane1.isDisabled() && await lane2.isDisabled() && await apply.isDisabled());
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
    {
      const endurance = {revision:9,posts:[],writes:[],trackRequests:0,racerRequests:0,useFirmwareHtml:true,
        setup:{mode:'ENDURANCE',lapTarget:0,durationMinutes:5}};
      const {page,errors}=await mockedPage(browser,{width:1024,height:768},endurance);
      await page.click('#setupNav');
      await page.selectOption('#racerLane2','1');
      const sent=page.waitForRequest(req=>req.url().endsWith('/request/setup'));
      await page.click('#applyRacers');
      const body=(await sent).postDataJSON();
      assert.deepEqual([body.mode,body.lapTarget,body.durationMinutes,body.lane1MugId,body.lane2MugId],
        ['ENDURANCE',0,5,7,1]);
      assert.equal('racerAssignmentMask' in body,false);
      await page.evaluate(()=>{document.querySelector('#racerLane2').remove();syncRacerCreationControls()});
      assert.ok(await page.isDisabled('#applyRacers'));
      assertNoUnexpectedErrors(errors,'Endurance racer assignment');
      await page.close();
    }
    const model = {revision:8,posts:[],writes:[],trackRequests:0,racerRequests:0,
      trackEdit:true,useFirmwareHtml:true,track:fullTrack(10)};
    model.track.detectors.push({...model.track.detectors[0],device:40,observedDevice:40});
    const {page,errors}=await mockedPage(browser,{width:1024,height:768},model);
    await page.click('#trackNav');
    const second=page.locator('#trackLane1'),apply=page.locator('#applyTrack');
    await second.waitFor();
    assert.equal(await second.locator('option').count(),3);
    assert.equal(await second.inputValue(),'');
    assert.ok(await apply.isDisabled());
    await second.selectOption('0');
    assert.ok(await apply.isDisabled());
    await second.selectOption('1');
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await second.inputValue(),'1');
    assert.equal(model.writes.length,0);
    await apply.click();
    await page.getByText(/STORAGE_UNAVAILABLE/).waitFor();
    assert.equal(model.writes.length,1);
    const a=model.assignment;
    assert.deepEqual([a.lane1Device,a.lane1Capability,a.lane2Device,a.lane2Capability,a.proposalRevision],[10,8,40,8,8]);
    assert.equal(await second.inputValue(),'');
    model.trackAccepted=true;
    await second.selectOption('1');
    await apply.click();
    await page.getByText(/Controller accepted detector assignments/).waitFor();
    assert.equal(await second.inputValue(),'1');
    assert.ok(await apply.isDisabled());
    assert.equal(model.writes.length,2);
    model.isMaster=false;
    await page.evaluate(()=>window.poll('reconnect'));
    assert.equal(await apply.count(),0);
    assertNoUnexpectedErrors(errors,'Track assignment');
    await page.close();
  } finally {
    await browser.close();
  }
  console.log('V21 Chromium PASS: desktop/tablet/mobile Track and Racers plus C1 preferences, read-only routes, errors/retry, draft preservation, revision invalidation, in-flight navigation and saved Racer creation');
})().catch(error => { console.error(error.stack || error); process.exitCode = 1; });
