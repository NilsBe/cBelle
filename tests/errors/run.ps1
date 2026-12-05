# The error cases of cbelle: each *.c here is a wrong program; its last line "// expect: (line): message" says what
# cbelle must answer. Checked: exit code 1, the output ends with "(line): message", no exe written.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File errors\run.ps1 <cbelle.exe>
#
# Exit code 0 when all cases answer as expected, else 1 (each one that does not is listed).
param([Parameter(Mandatory = $true)][string]$Exe)
$out = Join-Path $env:TEMP 'cbelle_error_case.exe'
$cases = 0
$failed = 0
foreach ($f in Get-ChildItem (Join-Path $PSScriptRoot '*.c') | Sort-Object Name) {
    $cases++
    $want = Get-Content $f.FullName | Where-Object { $_ -like '// expect: *' } | Select-Object -Last 1
    if (-not $want) {
        Write-Host "  $($f.Name): no line // expect:"
        $failed++
        continue
    }
    $want = $want.Substring(11)
    if (Test-Path $out) { Remove-Item $out }
    $got = (& $Exe $f.FullName $out | Out-String).Trim()
    $code = $LASTEXITCODE
    if ($code -ne 1 -or -not $got.EndsWith($want) -or (Test-Path $out)) {
        Write-Host "  $($f.Name): exit $code, '$got', wanted '$want'"
        $failed++
    }
}
Write-Host "  $cases error cases, $failed answered otherwise"
if ($failed -gt 0) { exit 1 }
exit 0
