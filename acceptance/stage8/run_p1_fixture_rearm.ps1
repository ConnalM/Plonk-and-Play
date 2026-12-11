$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$include = Join-Path $root 'firmware\include'
$source = Join-Path $PSScriptRoot 'p1_fixture_rearm_test.cpp'
$out = Join-Path $PSScriptRoot 'p1_fixture_rearm_test.exe'

$main = Get-Content (Join-Path $root 'firmware\src\main.cpp') -Raw
$releasePath = [regex]::Match($main, '(?s)#if defined\(PP_SIMULATED_RACING_TEST\) \|\| defined\(PP_LEGACY_PASSAGE_FIXTURE\)\s+pp::advanceController\(raceControl, input, raceEngine, .*?\}\);')
if (-not $releasePath.Success -or $releasePath.Value -notmatch 'cancelSimulatedPassages\(input, simulatedARelease, simulatedBRelease\)' -or $releasePath.Value -notmatch 'releaseSimulatedPassages\(input, systemTime\(\), simulatedARelease, simulatedBRelease\)') {
  throw 'The opted-in fixture must cancel and release both lanes through the shared helpers.'
}
$fixturePath = [regex]::Match($main, '(?s)#if \(defined\(PP_PHASE8B_P1_TEST\) && defined\(PP_SIMULATED_RACING_TEST\)\)[^\r\n]+\s+bool browserFixturePass\(uint8_t lane\).*?\n\}')
if (-not $fixturePath.Success -or $fixturePath.Value -notmatch 'acceptSimulatedPassage\(raceControl, input, lane, systemTime\(\), release\)') {
  throw 'P1 Browser passages must require opt-in and use the shared admission helper.'
}
$serialPath = [regex]::Match($main, '(?s)#if defined\(PP_SIMULATED_RACING_TEST\)\s+else if\(c==''a''\).*?#elif')
if (-not $serialPath.Success -or $serialPath.Value -notmatch 'armSimulatedSession\(\)' -or $serialPath.Value -notmatch 'acceptSimulatedPassage\(raceControl,input,lane,systemTime\(\),release\)' -or $serialPath.Value -match 'setSimulatedSource') {
  throw 'Opted-in serial input must use explicit arm and the shared passage admission helper.'
}

g++ -std=c++17 -Wall -Wextra -Werror -I $include $source -o $out
if ($LASTEXITCODE -ne 0) { throw 'P1 detector re-arm test did not compile.' }
try {
  & $out
  if ($LASTEXITCODE -ne 0) { throw 'P1 detector re-arm executable failed.' }
} finally {
  Remove-Item -LiteralPath $out -Force -ErrorAction SilentlyContinue
}
Write-Output 'Stage 8B-P1 fixture assert/release/re-arm PASS'
