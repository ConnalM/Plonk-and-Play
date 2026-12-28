from pathlib import Path
Import("env")
root = Path(env.subst("$PROJECT_DIR"))
def _cpp_define_names():
    names = set()
    for value in env.get("CPPDEFINES", []):
        if isinstance(value, (tuple, list)):
            value = value[0]
        value = str(value)
        if value.startswith("-D"):
            value = value[2:]
        names.add(value.split("=", 1)[0])
    return names

# The normal page is shared by production and test builds.  Only the named
# simulated-racing test environment receives the developer drawer and keyboard
# passage controls; production builds contain neither the controls nor their
# Browser-side handlers.
_build_defines = _cpp_define_names()
_build_flags_text = env.subst("$BUILD_FLAGS")
simulated_racing_ui = (
    "PP_SIMULATED_RACING_TEST" in _build_defines
    or "PP_CORE_ENGINEERING_SIMULATION" in _build_defines
    or "-DPP_CORE_ENGINEERING_SIMULATION" in _build_flags_text
)
html_source = root / "browser" / "normal_browser.html"
# PlatformIO expands BUILD_DIR separately for each PIOENV, including custom
# build roots. Keep the entire quoted include chain in that environment.
generated_root = Path(env.subst("$BUILD_DIR")) / "generated_normal_browser"
generated_pp = generated_root / "pp"
generated_pp.mkdir(parents=True, exist_ok=True)
page_inc = generated_pp / "normal_browser_page.inc"
html = html_source.read_bytes().decode("utf-8").replace("\r\n", "\n")

# Diagnostic observations are lossy telemetry. Keep at most one POST in flight
# and replace its pending payload with the newest observation; never queue a
# burst of fetch keepalive requests behind a constrained embedded HTTP server.
obs_start = html.find("function diagnosticObservation(kind,extra={}){")
obs_end = html.find("async function G(p)", obs_start)
if obs_start < 0 or obs_end < 0:
    raise RuntimeError("diagnostic observation integration boundary not found")
html = (html[:obs_start] +
        "let diagnosticObservationBusy=false,diagnosticObservationPending=null;function diagnosticObservation(kind,extra={}){const d={kind,operation:extra.operation||(diagnosticPresentationTracePending?diagnosticPresentationOperation:''),diagnosticTraceId:Number(extra.traceId||(diagnosticPresentationTracePending?diagnosticPresentationTraceId:0)||0),correlationId:Number(extra.correlationId||(diagnosticPresentationTracePending?diagnosticPresentationCorrelation:0)||0),revision:Number(extra.revision||0),eventId:Number(extra.eventId||0),detail:Number(extra.detail||0),lifecycle:extra.lifecycle||'',sessionMode:extra.sessionMode||'',phase:extra.phase||''};diagnosticObservationPending=d;if(diagnosticObservationBusy)return;diagnosticObservationBusy=true;(async()=>{while(diagnosticObservationPending){const value=diagnosticObservationPending;diagnosticObservationPending=null;try{await fetch('/diag/browser-observation',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(value)})}catch(_){}}diagnosticObservationBusy=false})()}" +
        html[obs_end:])

# Bound Browser-originated diagnostic traffic.  These observations are best
# effort and must not retain an HTTP keep-alive slot while the race UI is
# relying on the small Core socket pool.
html = html.replace(",{keepalive:true}).catch(()=>{})", ").catch(()=>{})")
# Older checked-in Browser copies contain a small set of double-encoded
# punctuation glyphs (for example ``…``).  Repair those presentation bytes
# in the generation input so semantic transformations remain stable across
# source copies; this does not change Browser authority or behaviour.
html = (html
        .replace("\u00e2\u20ac\u00a6", "…")
        .replace("\u00e2\u20ac\u201d", "—")
        .replace("\u00e2\u20ac\u00ba", "›")
        .replace("\u00c2\u00b7", "·"))
# Track Setup is kept as a small source-side extension so the minified
# checked-in page stays reviewable.  Fold that extension into the existing
# production script before applying the normal Browser integration passes;
# the embedded payload therefore remains one syntactically valid script.
track_script_start = html.find("\n<script>(function(){let trackSetupData=")
if track_script_start >= 0:
    track_script_end = html.find("</script>", track_script_start)
    if track_script_end < 0:
        raise RuntimeError("Track Setup Browser extension is missing its script terminator")
    track_script = html[track_script_start + len("\n<script>"):track_script_end]
    html_without_track_script = html[:track_script_start] + html[track_script_end + len("</script>"):]
    first_script_close = html_without_track_script.find("</script>")
    if first_script_close < 0 or first_script_close >= track_script_start:
        raise RuntimeError("Track Setup Browser extension has no primary script anchor")
    html = (html_without_track_script[:first_script_close] + track_script +
            html_without_track_script[first_script_close:])
if ')PPHTML"' in html:
    raise RuntimeError("normal_browser.html contains the raw-string terminator")

def replace_once(old, new, label):
    global html
    old_count = html.count(old)
    if old_count == 1:
        html = html.replace(old, new, 1)
        return
    # Some accepted presentation corrections are already present in the
    # checked-in source. Treat that as idempotent rather than attempting to
    # apply the same transformation twice.
    if html.count(new) == 1:
        return
    raise RuntimeError(f"normal Browser integration anchor {label} expected once or already applied, found old={old_count} new={html.count(new)}")

def replace_in_function(start, end, old, new, expected, label):
    global html
    a = html.find(start)
    b = html.find(end, a + len(start))
    if a < 0 or b < 0:
        raise RuntimeError(f"normal Browser integration function boundary {label} not found")
    section = html[a:b]
    count = section.count(old)
    if count != expected:
        if section.count(new) == expected:
            return
        raise RuntimeError(f"normal Browser integration anchor {label} expected {expected} or already applied, found old={count} new={section.count(new)}")
    section = section.replace(old, new)
    html = html[:a] + section + html[b:]

def inject_before_first_script_close(fragment, label):
    global html
    marker = "</script>"
    index = html.find(marker)
    if index < 0:
        raise RuntimeError(f"normal Browser integration anchor {label} not found")
    html = html[:index] + fragment + html[index:]

def inject_before_first_script_open(fragment, label):
    global html
    marker = "<script>"
    index = html.find(marker)
    if index < 0:
        raise RuntimeError(f"normal Browser integration anchor {label} not found")
    html = html[:index] + fragment + html[index:]

# Existing approved normal-Browser authority/presentation corrections.
replace_once("<b>Racer ${e.mugId||e.index+1}</b>", "<b>Racer ${e.mugId??'—'}</b>", "proposal racer identity")
if "All stop when winner finishes" not in html:
    replace_once("<option value=\"0\">All stop immediately</option>", "<option value=\"0\">All stop when winner finishes</option>", "lap finish wording")
if "if(e.gapKind==='TIME')" not in html:
    # The GAP formatter's fallback glyph has changed representation across
    # checked-in/generated Browser copies. Anchor the correction to the
    # function boundary instead of one byte-sensitive glyph spelling.
    gap_start = html.find("function gap(e){")
    gap_end = html.find("function race(){", gap_start + 1)
    if gap_start < 0 or gap_end < 0:
        raise RuntimeError("normal Browser integration GAP formatter boundary not found")
    gap_function = "function gap(e){if(e.gapKind==='TIME')return`+${(+e.gapTimeUs/1e6).toFixed(2)} s`;if(e.gapKind==='LAPS')return`+${+e.gapLaps} L`;return'—'}"
    html = html[:gap_start] + gap_function + html[gap_end:]
if "Racer ${e.raceEntryId}" in html:
    replace_in_function("function race(){", "function paused(){", "Racer ${e.raceEntryId}", "Racer ${e.mugId??'—'}", 2, "active race racer identities")
if "<b>Racer ${e.raceEntryId}</b>" in html[html.find("function renderResults(r){"):html.find("async function results(){")]:
    replace_in_function("function renderResults(r){", "async function results(){", "<b>Racer ${e.raceEntryId}</b>", "<b>Racer ${e.mugId??'—'}</b>", 1, "results racer identity")
if "<b>Racer ${e.raceEntryId}</b>" in html[html.find("async function practice(){"):html.find("async function details(){")]:
    replace_in_function("async function practice(){", "async function details(){", "<b>Racer ${e.raceEntryId}</b>", "<b>Racer ${e.mugId??'—'}</b>", 1, "practice summary racer identity")
if "async function req(path,extra={},setup=false){if(busy)return;busy=true;render();let id=corr++" in html:
    replace_once("async function req(path,extra={},setup=false){if(busy)return;busy=true;render();let id=corr++", "async function req(path,extra={},setup=false){if(busy)return;busy=true;if(setup){document.querySelectorAll('#fields input,#fields select,.modes button').forEach(x=>x.disabled=true);note('Updating race setup…')}else render();let id=corr++", "setup pending presentation")
# The source page now owns the complete view dispatch, including Results,
# Details, History and presentation-only navigation placeholders.

# Normal-product Race Director UX. /context is authoritative for this Browser's
# role; /bootstrap is the existing legitimate request for an unowned Director.
replace_once("function home(){", "function canControl(){return C?.isMaster}async function makeDirector(){await takeControl();render()}function home(){", "Race Director helper")
replace_in_function("function header(){", "function canControl(){", "$('#status').textContent=P?.startable?'READY':'NOT READY';$('#reason').textContent=P?.startable?'':readyText()", "$('#status').textContent=P?.startable?(canControl()?'READY':'RACE DIRECTOR REQUIRED'):'NOT READY';$('#reason').textContent=P?.startable?'':readyText()", 1, "header Race Director status")
replace_in_function("function home(){", "function mb(", "<button class=\"btn primary big\" id=\"start\">${busy?'STARTING…':'START'}</button>", "${canControl()?`<button class=\"btn primary big\" id=\"start\">${busy?'STARTING…':'START'}</button>`:'<button class=\"btn primary big\" id=\"makeDirector\">MAKE RACE DIRECTOR</button>'}", 1, "home Race Director action")
replace_in_function("function home(){", "function mb(", "$('#start').disabled=!!blocked||busy||setupRunning||!!setupDesired||!C?.isMaster||!P.startable;$('#start').onclick=()=>req('/request/start',{});", "if($('#start')){$('#start').disabled=!!blocked||busy||setupRunning||!!setupDesired||!P.startable;$('#start').onclick=()=>req('/request/start',{})}if($('#makeDirector'))$('#makeDirector').onclick=makeDirector;", 1, "home Race Director binding")
# Already integrated in normal_browser.html; no additional setup transform required.
# Already integrated in normal_browser.html; no additional setup transform required.

# Developer drawer. S and P are reused from the normal Browser; additional
# diagnostics are requested only while the drawer is open.
retry_storage_js = '''let retryStoragePending=false;const baseDiagnosticsPage=diagnosticsPage;async function retryStorage(){if(retryStoragePending)return;const health=Number(document.querySelector('[data-storage-health]')?.dataset.storageHealth||0);const eligible=(health===2||health===3)&&C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle);if(!eligible){note('Retry storage is not available in the current state.');return}retryStoragePending=true;const button=$('#retryStorage');if(button){button.disabled=true;button.textContent='REQUESTING…'}try{const response=await fetch('/request/retry-storage',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});let body={};try{body=await response.json()}catch(_){}if(response.status===202&&body.accepted===true)note('Storage recovery requested; awaiting authoritative health.');else note(body.reason||'Retry storage request was rejected.')}catch(_){note('Retry storage request failed.')}finally{retryStoragePending=false;await diagnosticsPage()}}diagnosticsPage=async function(){await baseDiagnosticsPage();let status=null;try{status=await G('/diag/status')}catch(_){}const physical=String(status?.physicalStorage||'UNKNOWN');const physicalUnavailable=physical!=='HEALTHY'&&physical!=='MOUNTED';const history=String(status?.historyHealth||'UNKNOWN');const historyDegraded=history==='CORRUPT'||history==='UNSUPPORTED'||history==='DEGRADED';const card=document.querySelector('.card');if(!card||(!physicalUnavailable&&!historyDegraded))return;const host=document.createElement('div');host.dataset.storageHealth=String(status?.storageHealth||0);host.innerHTML=physicalUnavailable?'<h3>Storage Recovery</h3><p class="muted">Storage is unavailable. Recovery is available to the controlling Race Director when the race is settled.</p><button class="btn primary" id="retryStorage">RETRY STORAGE</button>':'<h3>History Integrity</h3><p class="muted">History is degraded or corrupt. Valid records remain available; Retry storage does not repair History integrity.</p>';card.appendChild(host);const button=host.querySelector('#retryStorage');if(!button)return;const eligible=C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle)&&!retryStoragePending;button.disabled=!eligible||retryStoragePending;if(!eligible)button.title='Only the controlling Race Director may retry storage while READY or FINISHED';if(retryStoragePending)button.textContent='REQUESTING…';button.onclick=retryStorage}}async function practice(){'''
# The source page already owns the practice-function boundary.  Strip the
# sentinel carried by this injected fragment and normalize its final closure
# before embedding, preserving the approved presentation behavior.
retry_storage_js = retry_storage_js.replace("async function practice(){", "")
retry_storage_js = retry_storage_js.replace("button.onclick=retryStorage}}", "button.onclick=retryStorage};")
inject_before_first_script_close(retry_storage_js, "Retry storage Browser control")

# Two-lane Racer/MUG selection uses the controller-owned catalog and the
# existing Memory-backed selection persistence. Rename/archive controls and
# historical name freezing remain outside this slice.
racer_selection_js = r'''let racerSetupData=null,racerSetupLoading=false;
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
let racerCreationBusy=false;if(V==='racers'||V==='setup')loadRacerSetup();'''
inject_before_first_script_close(racer_selection_js, "Racer/MUG selection Browser control")

# Customer-facing local firmware update workflow.  The Browser owns only the
# presentation and file transfer; controller update state remains authoritative
# behind the production update API.
local_update_js = r'''let updateSelectedFile=null,updateUiBusy=false,updateUiMessage='',updateUiPhase='IDLE',updateUiProgress='',updateInstallPending=false,updateLastKnownFirmware=null,updatePreviousFirmwareIdentity='',updateReconnectTimer=null,updateSettingsRequestToken=0,updateLastStatus=null,updateSuppressServerFailure=false;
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
'''
replace_once("function simpleView(title,body){if(title==='Settings'){A.innerHTML=`<section class=\"hero\"><div class=\"eye\">SETTINGS</div><h1>Settings</h1></section><section class=\"card\"><h2>Advanced</h2><p class=\"muted\">Technical support facilities.</p><div class=\"actions\"><button class=\"btn primary\" id=\"diagnosticsNav\">Diagnostics</button></div></section>`;$('#diagnosticsNav').onclick=()=>diagnosticsPage();return}", "function simpleView(title,body){if(title==='Settings'){return settingsPage()}", "Settings update workflow")
replace_once("if(V==='settings')return simpleView('Settings','Settings are available from P&P configuration.');", "if(V==='settings')return settingsPage();", "Settings update route")
inject_before_first_script_close(local_update_js, "Customer local firmware update workflow")
maintenance_online_js = r'''let onlineOffer=null,maintenanceBusy=false,maintenanceMessage='';const baseUpdateSettingsRender=updateSettingsRender;updateSettingsRender=function(current,status){baseUpdateSettingsRender(current,status);const section=$('#maintenancePanel');if(!section)return;const canControl=C?.isMaster===true&&['READY','FINISHED'].includes(S?.lifecycle);section.innerHTML=`<h2>P&amp;P maintenance</h2><div class="actions"><button class="btn" id="restartPp" ${!canControl||maintenanceBusy?'disabled':''}>Restart P&amp;P</button><button class="btn" id="resetSettings" ${!canControl||maintenanceBusy?'disabled':''}>Reset settings</button><button class="btn" id="eraseEverything" ${!canControl||maintenanceBusy?'disabled':''}>Erase everything</button></div><p class="muted">${maintenanceMessage}</p><h3>Online update</h3><p class="muted">${onlineOffer?`Available version: ${onlineOffer.version||'newer firmware'}${onlineOffer.buildId?' · '+onlineOffer.buildId:''}`:status?.onlineAvailable?'A newer P&amp;P update is available.':'Check for a newer legitimate P&amp;P update when you are online.'}</p><div class="actions"><button class="btn" id="checkOnline" ${!canControl||maintenanceBusy?'disabled':''}>Check for updates</button>${onlineOffer?'<button class="btn primary" id="downloadOnline">Download and prepare</button>':''}</div>`;const restart=$('#restartPp');if(restart)restart.onclick=()=>maintenanceRequest('/request/restart','Restart P&P',false);const reset=$('#resetSettings');if(reset)reset.onclick=()=>maintenanceRequest('/request/reset-settings','Reset settings',false);const erase=$('#eraseEverything');if(erase)erase.onclick=()=>maintenanceRequest('/request/erase-everything','Erase everything',true);const check=$('#checkOnline');if(check)check.onclick=checkOnline;const download=$('#downloadOnline');if(download)download.onclick=startOnlineUpdate};async function maintenanceRequest(path,label,strong){if(maintenanceBusy)return;if(!window.confirm(strong?'Erase all settings, races and records? This cannot be undone.':`Confirm ${label}?`))return;if(strong&&window.prompt('Type ERASE EVERYTHING to confirm.')!=='ERASE EVERYTHING'){maintenanceMessage='Erase everything cancelled.';return settingsPage()}maintenanceBusy=true;try{const response=await fetch(path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(strong?{confirmed:true,confirmation:'ERASE EVERYTHING'}:{confirmed:true})});let body={};try{body=await response.json()}catch(_){}maintenanceMessage=response.ok&&body.accepted?'P&P will restart shortly.':updateReasonText(body.reason||'UPDATE_REJECTED')}catch(_){maintenanceMessage='The request could not be completed.'}finally{maintenanceBusy=false;await settingsPage()}}async function checkOnline(){if(maintenanceBusy)return;maintenanceBusy=true;try{const response=await fetch('/update/check-online',{cache:'no-store'});const body=await response.json();if(body.available){onlineOffer={version:body.version,buildId:body.buildId};maintenanceMessage='A newer P&P update is available.'}else if(body.reason==='NO_UPDATE_AVAILABLE'){onlineOffer=null;maintenanceMessage='P&P is already up to date.'}else{onlineOffer=null;maintenanceMessage='Online updates are not configured yet. You can use a firmware file or contact support.'}}catch(_){maintenanceMessage='Online update check failed. Try again later.'}finally{maintenanceBusy=false;await settingsPage()}}async function startOnlineUpdate(){if(maintenanceBusy||!onlineOffer)return;if(!window.confirm('Download and prepare this P&P update?'))return;maintenanceBusy=true;try{const response=await fetch('/request/update/online',{method:'POST',headers:{'Content-Type':'application/json'},body:'{}'});const body=await response.json();maintenanceMessage=response.ok&&body.accepted?'The update is ready to install.':updateReasonText(body.reason||'UPDATE_REJECTED');onlineOffer=null}catch(_){maintenanceMessage='The online update download was interrupted. The current firmware is unchanged.'}finally{maintenanceBusy=false;await settingsPage()}}'''
inject_before_first_script_close(maintenance_online_js, "Customer maintenance and online update workflow")
if simulated_racing_ui:
    dev_css = '.devtab{position:fixed;right:0;top:45%;z-index:40;border-radius:7px 0 0 7px;background:var(--y);color:#111;border:0;padding:10px 7px;font-weight:950;cursor:pointer;writing-mode:vertical-rl}.devdrawer{position:fixed;right:0;top:0;bottom:0;width:390px;max-width:95vw;background:#0b1522;border-left:1px solid var(--l);z-index:50;overflow:auto;padding:14px;box-shadow:-12px 0 28px #0008}.devhead{position:sticky;top:0;background:#0b1522;display:flex;align-items:center;gap:10px;padding:6px 0 12px;z-index:2}.devhead b{flex:1}.live{color:var(--y);font-size:12px;letter-spacing:.12em}.devsec{border-top:1px solid var(--l);padding:12px 0}.devsec h3{font-size:12px;letter-spacing:.12em;color:var(--m);margin:0 0 9px}.devkv{display:grid;grid-template-columns:1fr 1.25fr;gap:5px 10px;font-size:13px}.devkv span:nth-child(odd){color:var(--m)}.devlane{background:var(--p);border:1px solid var(--l);border-radius:8px;padding:9px;margin:7px 0;font-size:13px}.devlane b{color:var(--y)}.devfeedback{min-height:18px;color:var(--m);font-size:12px;margin-top:7px}.devmore{font-size:12px;color:var(--m)}body.devopen .s{margin-right:390px}@media(max-width:900px){body.devopen .s{margin-right:auto}.devdrawer{width:min(390px,95vw)}}'
    replace_once("</style>", dev_css + "</style>", "Developer drawer CSS")
    dev_html = '<button id="devTab" class="devtab">DEV</button><aside id="devDrawer" class="devdrawer hide" aria-label="Developer diagnostics"><div class="devhead"><b>DEVELOPER · TEST BUILD</b><span class="live">LIVE</span><button class="link" id="devClose">×</button></div><section class="devsec"><h3>P&amp;P STATE</h3><div id="devState" class="devkv"></div></section><section class="devsec"><h3>KEYBOARD RACE · TEST ONLY</h3><p class="devfeedback">Enable this session before START. During racing, press <b>1</b> for Lane 1 and <b>2</b> for Lane 2.</p><div class="actions"><button class="btn primary" id="devArm">ENABLE SIMULATED RACE</button></div><div id="devArmStatus" class="devfeedback">Not armed</div></section><section class="devsec"><h3>SIMULATED PASSAGE</h3><div class="actions"><button class="btn" id="devL1">PASS L1 [1]</button><button class="btn" id="devL2">PASS L2 [2]</button></div><div id="devFixture" class="devfeedback"></div></section><section class="devsec"><h3>LANES</h3><div id="devLanes"></div></section><section class="devsec"><h3>EVENTS / HEALTH</h3><div id="devFact" class="devlane">Latest fact —</div><div id="devHealth" class="devkv"></div><details class="devmore"><summary>MORE</summary><div id="devHealthMore" class="devkv"></div></details></section></aside>'
    inject_before_first_script_open(dev_html, "Developer drawer markup")
    dev_js = '''let devOpen=false,devArmed=false,devFact=null,devNotice=null,devHealth=null,devHealthTick=0;function devVal(v){return v===undefined||v===null||v===''?'—':v}function devGap(e){if(e.gapKind==='TIME')return`+${(+e.gapTimeUs/1e6).toFixed(2)} s`;if(e.gapKind==='LAPS')return`+${+e.gapLaps} L`;return'—'}function devPairs(x){return x.map(([a,b])=>`<span>${a}</span><b>${devVal(b)}</b>`).join('')}function renderDev(){if(!devOpen)return;let sp=S?.startPresentation||{},fd=S?.finishDisplay||{};$('#devState').innerHTML=devPairs([['Lifecycle',S?.lifecycle],['Active mode',S?.sessionMode],['Simulated session',S?.simulatedSession?'TEST ONLY':'NO'],['Proposed simulation',P?.simulatedSession?'ARMED':'OFF'],['Proposal revision',P?.proposalRevision],['Startable',P?.startable?'YES':'NO'],['Readiness',P?.readinessContext?.code||P?.readiness],['Start phase',sp.phase],['Red lamps',sp.redLightsLit===undefined?'—':`${sp.redLightsLit} / ${sp.redLightCount}`],['Start active',sp.active?'YES':'NO'],['Remaining',S?.sessionMode==='ENDURANCE'?clock(S.remainingDuration):'—'],['Duration expired',S?.durationExpired?'YES':'NO'],['Overtime',S?.overtime?sec(S.overtime):'—'],['Finish Display',fd.active?'ACTIVE':'OFF'],['Result',S?.resultSealed?(S?.resultValid?'SEALED · VALID':'SEALED · INVALID'):'OPEN'],['Persistence',S?.persistenceFault?'FAULT':S?.persistencePending?'PENDING':S?.simulatedSession?'SUPPRESSED FOR TEST':'OK'],['History sequence',S?.historySequence||'—'],['Race Director',C?.isMaster?'THIS BROWSER':C?.hasMaster?'OTHER':'NONE']]);let entries=S?.lifecycle&&S.lifecycle!=='READY'?(S.entries||[]):[];$('#devLanes').innerHTML=entries.length?entries.map(e=>`<div class="devlane"><b>L${e.lane} · Racer ${e.mugId??'—'}</b><div class="devkv">${devPairs([['Laps',e.classifiedLaps],['Position',e.position||'—'],['GAP',devGap(e)],['Last',sec(e.lastLapTime)],['Best',sec(e.bestLapTime)],['Timing origin',e.waitingForTimingOrigin?'WAITING':e.hasLap?'SET':'—']])}</div></div>`).join(''):(P?.entries||[]).map(e=>`<div class="devlane"><b>L${e.lane} · Racer ${e.mugId??'—'}</b><div class="devkv">${devPairs([['Input device',e.inputDevice],['Capability',e.inputCapability]])}</div></div>`).join('');const arm=$('#devArmStatus');if(arm)arm.textContent=devArmed||P?.simulatedSession?'Simulated session armed — START normally.':'Not armed';if(devFact)$('#devFact').textContent='Latest fact · '+(devFact.type||'NONE')+(devFact.type==='LAP_COMPLETED'?` · Entry ${devFact.raceEntryId} · Lap ${devFact.lapNumber} · ${sec(devFact.lapTime)}`:'');if(devHealth){$('#devHealth').innerHTML=devPairs([['Health',devHealth.ok===false?'FAULT':'OK'],['Wi-Fi',devHealth.wifiConnected===false?'Disconnected':'Connected'],['HTTP',devHealth.serverReady===false?'Stopped':'Running'],['Requests',`${devHealth.requestCount??'—'} · Errors ${devHealth.requestErrors??'—'}`],['Last',`${devHealth.lastRoute??'—'} · ${devHealth.lastDurationMs??'—'} ms`],['Storage',S?.persistenceFault?'FAULT':S?.persistencePending?'PENDING':'OK'],['Noticeboard',devNotice?.revision],['Proposal rev',devNotice?.proposalRevision]]);$('#devHealthMore').innerHTML=devPairs([['Reconnects',devHealth.reconnectAttempts],['Slow requests',devHealth.slowRequests],['Peak handlers',devHealth.peakHandlers],['Server starts',devHealth.serverStarts],['Server stops',devHealth.serverStops]])}}async function devPoll(){if(!devOpen)return;try{const f=await G('/fact');devFact=f;const n=await G('/noticeboard');devNotice=n;if(++devHealthTick%2===1)devHealth=await G('/health');renderDev()}catch(e){if(devOpen)$('#devHealth').innerHTML='<span>Diagnostics</span><b>Unavailable</b>'}}function setDev(open){devOpen=open;document.body.classList.toggle('devopen',open);$('#devDrawer').classList.toggle('hide',!open);$('#devTab').classList.toggle('hide',open);if(open){renderDev();devPoll()}}async function devArm(){const r=await fetch('/fixture',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'arm'})});devArmed=r.ok;$('#devFixture').textContent=r.ok?'Simulated session armed. START normally, then use keys 1 and 2.':'Simulation could not be armed; P&P must be READY and controlled.';if(devOpen)renderDev()}async function devPass(lane){if(!devArmed&&!S?.simulatedSession){$('#devFixture').textContent='Enable the simulated session before START.';return}let r=await fetch('/fixture',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action:'lane'+lane})});let text='';try{text=await r.text()}catch(e){}$('#devFixture').textContent=r.ok?`Lane ${lane} passage accepted (${lane===1?'key 1':'key 2'})`:r.status===404?'Test inputs unavailable in this build':`Rejected · ${text||r.status}`;if(devOpen)renderDev()}$('#devTab').onclick=()=>setDev(true);$('#devClose').onclick=()=>setDev(false);$('#devArm').onclick=devArm;$('#devL1').onclick=()=>devPass(1);$('#devL2').onclick=()=>devPass(2);window.addEventListener('keydown',e=>{if(!devOpen||(!devArmed&&!S?.simulatedSession)||e.target?.matches?.('input,textarea,select'))return;if(e.key==='1'||e.key==='2'){e.preventDefault();devPass(Number(e.key))}});setInterval(devPoll,1000);'''
    inject_before_first_script_close(dev_js, "Developer drawer script")

# The server sends an idle SSE frame every ten seconds.  Convert the legacy
# comment frame into a Browser-visible heartbeat and add a bounded watchdog so
# a socket that remains apparently OPEN across a controller reboot cannot be
# trusted indefinitely.  The generated page is the production Browser
# payload; keeping this integration at the existing embed boundary avoids a
# second Browser implementation.
sse_start = html.find("let eventStream=null;")
sse_end = html.find("$('#logo').onclick", sse_start + 1)
if sse_start < 0 or sse_end < 0:
    raise RuntimeError("normal Browser SSE lifecycle boundary not found")
sse_section = html[sse_start:sse_end]
if "eventStreamLivenessTimeoutMs" not in sse_section:
    sse_section = '''let eventStream=null;let eventStreamWatchdog=null;let eventStreamLivenessTimer=null;let eventStreamLastActivityMs=0;const eventStreamLivenessTimeoutMs=25000;function eventStreamIsOpen(){return !!eventStream&&typeof EventSource!=='undefined'&&eventStream.readyState===EventSource.OPEN}function retireEventStream(){const stream=eventStream;if(eventStreamWatchdog){clearTimeout(eventStreamWatchdog);eventStreamWatchdog=null}if(eventStreamLivenessTimer){clearTimeout(eventStreamLivenessTimer);eventStreamLivenessTimer=null}eventStream=null;eventStreamLastActivityMs=0;if(stream){try{stream.close()}catch(_){}}}function noteEventStreamActivity(stream){if(eventStream!==stream)return;eventStreamLastActivityMs=performance.now();if(eventStreamLivenessTimer)clearTimeout(eventStreamLivenessTimer);eventStreamLivenessTimer=setTimeout(()=>{if(eventStream!==stream||!eventStreamIsOpen())return;const age=performance.now()-eventStreamLastActivityMs;if(age<eventStreamLivenessTimeoutMs){noteEventStreamActivity(stream);return}markOffline();console.log('[SSE] liveness_timeout age_ms='+Math.round(age));retireEventStream();setTimeout(openEventStream,2000)},eventStreamLivenessTimeoutMs)}function openEventStream(){if(typeof EventSource==='undefined'){console.log('[SSE] unavailable');return}if(eventStreamIsOpen()||eventStream?.readyState===EventSource.CONNECTING)return;retireEventStream();try{console.log('[SSE] constructing /events');const stream=new EventSource('/events');eventStream=stream;eventStreamWatchdog=setTimeout(()=>{if(eventStream===stream&&!eventStreamIsOpen()){console.log('[SSE] connect_timeout readyState='+stream.readyState);retireEventStream();poll('recovery');setTimeout(openEventStream,2000)}},5000);stream.onopen=()=>{if(eventStream!==stream)return;if(eventStreamWatchdog){clearTimeout(eventStreamWatchdog);eventStreamWatchdog=null}noteEventStreamActivity(stream);console.log('[SSE] open readyState='+stream.readyState);poll('reconnect')};stream.onmessage=e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream);let n=null;try{n=JSON.parse(e.data||'{}')}catch(_){}lastSseNotification=n;const receivedMs=performance.now();if(n?.lapEntry&&n?.lap){activeLatencyTrace={entry:Number(n.lapEntry),lap:Number(n.lap),eventId:Number(n.eventId||0),revision:Number(n.revision||0),serverUs:Number(n.serverUs||0),sseReceivedMs:receivedMs}}console.log('[SSE] received revision='+(n?.revision??'?')+' server_us='+(n?.serverUs??'?')+' browser_ms='+receivedMs.toFixed(1));diagnosticObservation('notification',{revision:Number(n?.revision||0),eventId:Number(n?.eventId||0)});if(typeof window.poll==='function')window.poll('sse',n);else poll('sse',n)};stream.addEventListener('heartbeat',e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream)});stream.addEventListener('control',e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream);poll('reconnect')});stream.addEventListener('presentation',e=>{if(eventStream!==stream)return;noteEventStreamActivity(stream);try{const v=JSON.parse(e.data||'{}');if(!S||S.lifecycle!==v.l||S.sessionMode!==v.m||S.run||specialMode(P?.mode)){poll('reconnect');return}S.remainingDuration=Number(v.r||0);S.overtime=Number(v.o||0);S.startPresentation=S.startPresentation||{};S.startPresentation.phase=v.p||'NONE';S.startPresentation.redLightsLit=Number(v.n||0);S.startPresentation.redLightCount=Number(v.c||0);S.startPresentation.green=!!v.g;S.startPresentation.active=S.startPresentation.phase!=='NONE';diagnosticObservation('notification',{phase:'PRESENTATION'});render();diagnosticObservation('rendered',{lifecycle:S.lifecycle,sessionMode:S.sessionMode,phase:S.startPresentation.phase});diagnosticPresentationTracePending=false}catch(_){} });stream.onerror=()=>{if(eventStream!==stream)return;markOffline();console.log('[SSE] error readyState='+stream.readyState);if(stream.readyState===EventSource.CLOSED){retireEventStream();setTimeout(openEventStream,2000)}}}catch(e){console.log('[SSE] construct_error '+e);retireEventStream();setTimeout(openEventStream,2000)}}'''
    html = html[:sse_start] + sse_section + html[sse_end:]
elif "event: heartbeat" not in html:
    raise RuntimeError("normal Browser SSE watchdog was present without heartbeat integration")

# A transient SSE drop must not immediately blank a still-fresh state.  The
# next bounded poll decides whether the controller is genuinely unavailable.
sse_section = sse_section.replace("stream.onerror=()=>{if(eventStream!==stream)return;markOffline();console.log('[SSE] error readyState='+stream.readyState);", "stream.onerror=()=>{if(eventStream!==stream)return;console.log('[SSE] error readyState='+stream.readyState);poll('recovery');")
html = html.replace("stream.onerror=()=>{if(eventStream!==stream)return;markOffline();console.log('[SSE] error readyState='+stream.readyState);", "stream.onerror=()=>{if(eventStream!==stream)return;console.log('[SSE] error readyState='+stream.readyState);poll('recovery');")

# The idle page has no reason to open three ordinary keep-alive requests at
# once.  Keep the same data and ordering, but bound the request fan-out.
html = html.replace("[timedS,nextP,nextC]=await Promise.all([readTimedState(trace,observation),tracedGet('/proposal','proposal',trace),tracedGet('/context','context',trace)])", "timedS=await readTimedState(trace,observation);nextP=await tracedGet('/proposal','proposal',trace);nextC=await tracedGet('/context','context',trace)")
html = html.replace("[nextP,nextC]=await Promise.all([tracedGet('/proposal','proposal',trace),tracedGet('/context','context',trace)])", "nextP=await tracedGet('/proposal','proposal',trace);nextC=await tracedGet('/context','context',trace)")

checks = {"authoritative racer identity":"Racer ${e.mugId??'—'}","authoritative GAP kinds":"if(e.gapKind==='TIME')","authoritative GO green state":"green?'green on'","Details navigation":"V='details';render()","History navigation":"V='history';render()","duration pending presentation":"Updating race setup…","frozen lap finish wording":"All stop when winner finishes","Race Director request":"fetch('/request/take-control'","Race Director ownership":"C?.isMaster"}
if simulated_racing_ui:
    checks.update({"Developer drawer":"id=\"devDrawer\"","fixture passage":"fetch('/fixture'","closed Developer polling guard":"if(!devOpen)return","Developer state reuse":"let sp=S?.startPresentation||{}"})
for label, marker in checks.items():
    if marker not in html:
        raise RuntimeError(f"normal Browser generated-page verification failed: {label}")
if "Racer ${e.raceEntryId}" in html or "<b>Racer ${e.raceEntryId}</b>" in html:
    raise RuntimeError("normal Browser generated-page verification failed: raceEntryId still presented as Racer")
if simulated_racing_ui and "async function devPass(lane){if(!devArmed" not in html:
    raise RuntimeError("normal Browser generated-page verification failed: Developer passage does not use fixture boundary")
page_inc.write_bytes(('static const char kNormalBrowserHtml[] = R"PPHTML(' + html + ')PPHTML";\n').encode("utf-8"))

# Older integrated targets use a generated BrowserInterface copy to select the
# embedded normal Browser.  The independent Core now carries that reviewed
# route in the checked-in interface too, so keep this compatibility step
# idempotent rather than creating a duplicate handler.
source = root / "include" / "pp" / "browser_interface.h"
# The wrapper uses a quoted .inc include. Using the tracked wrapper here
# would resolve its tracked production sibling before any compiler -I path.
wrapper = source.with_name("normal_browser_page.h")
(generated_pp / wrapper.name).write_bytes(wrapper.read_bytes())
text = source.read_text(encoding="utf-8")
if '#include "normal_browser_page.h"' not in text:
    text = text.replace('#include "system_time.h"', '#include "system_time.h"\n#include "normal_browser_page.h"', 1)
needle = '  static esp_err_t health(httpd_req_t* request) {'
route = '''  static esp_err_t normalPage(httpd_req_t* request) {\n    RequestTrace trace(instance(), "/normal");\n    client(request);\n    httpd_resp_set_type(request, "text/html; charset=utf-8");\n    httpd_resp_set_hdr(request, "Cache-Control", "no-store");\n    constexpr size_t NormalBrowserChunkSize = 4096;\n    const size_t length = strlen(kNormalBrowserHtml);\n    for (size_t offset = 0; offset < length; offset += NormalBrowserChunkSize) {\n      const size_t count = (length - offset) < NormalBrowserChunkSize ? (length - offset) : NormalBrowserChunkSize;\n      const esp_err_t chunkResult = httpd_resp_send_chunk(request, kNormalBrowserHtml + offset, count);\n      if (chunkResult != ESP_OK) {\n        trace.complete(chunkResult);\n        return chunkResult;\n      }\n    }\n    const esp_err_t sent = httpd_resp_send_chunk(request, nullptr, 0);\n    trace.complete(sent);\n    return sent;\n  }\n'''
if needle not in text:
    raise RuntimeError("BrowserInterface health route anchor not found")
if 'static esp_err_t normalPage(httpd_req_t* request)' not in text:
    text = text.replace(needle, route + needle, 1)
anchor = '{"/", HTTP_GET, page, nullptr},'
# The customer-facing entry point is the Normal Browser.  Keep the legacy
# diagnostic page implementation available for source compatibility, but do
# not let it masquerade as the shipped product Browser at `/`.  `/normal`
# remains an explicit equivalent route for development and acceptance tools.
normal_routes = '{"/", HTTP_GET, normalPage, nullptr},\n      {"/normal", HTTP_GET, normalPage, nullptr},'
if anchor in text:
    text = text.replace(anchor, normal_routes, 1)
elif normal_routes not in text:
    raise RuntimeError("BrowserInterface root route anchor not found")
generated_interface = generated_pp / "browser_interface.h"
generated_interface.write_text(text, encoding="utf-8")
project_pp = root / "include" / "pp"
env.Append(CCFLAGS=["-iquote", str(generated_root)])
env.Prepend(CPPPATH=[str(generated_root), str(project_pp)])
print("Embedded normal Browser", "engineering" if simulated_racing_ui else "production", page_inc)
