const fs = require('fs');

const taster = fs.readFileSync('firmware/src/s5_taster.cpp', 'utf8');
const transport = fs.readFileSync('firmware/include/pp/direct_display.h', 'utf8').replace(/\\r\\n/g, '\\n');

const requiredTasterEvents = [
  'event=selection',
  'event=associated',
  'event=identity_validated',
  'event=ip_ready',
  'flushJoinTrace()',
  'event=wait reason='
];
for (const marker of requiredTasterEvents) {
  if (!taster.includes(marker)) throw new Error(`missing Taster trace marker: ${marker}`);
}
for (const marker of [
  'ConnectStart', 'ConnectReady', 'ConnectError', 'RequestComplete',
  'ReplyProgress', 'ReplyComplete', 'DecodeReject', 'ResponseAccepted',
  'ResponseTimeout', 'SendError', 'ReceiveError', 'takeTrace'
]) {
  if (!transport.includes(marker)) throw new Error(`missing transport trace marker: ${marker}`);
}
if (!transport.includes('#if defined(PP_S5_DIRECT_DIAGNOSTICS)\n      tracedReplyProgress=false;\n#endif')) {
  throw new Error('diagnostic reply-progress state is not guarded');
}
const diagnosticGuard = taster.indexOf('#if defined(PP_S5_DIRECT_DIAGNOSTICS)');
const normalPolicy = taster.indexOf('bool enforceLowLatencyStationPolicy');
if (diagnosticGuard < 0 || normalPolicy < 0 || diagnosticGuard > normalPolicy) {
  throw new Error('diagnostic trace block is not isolated before normal policy code');
}
if (!taster.includes('Serial.begin(115200);')) throw new Error('normal serial initialization changed');
if (!taster.includes('WiFi.begin(ssid,nullptr,0,target.data(),true);')) {
  throw new Error('initial join path changed');
}
console.log('Initial-join trace contract and normal-path isolation PASS');
