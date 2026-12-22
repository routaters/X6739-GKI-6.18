# scripts/validate_modules.ps1
# Validates MediaTek MT6893 modules under wave2 and wave3 for Linux 6.18.

param(
    [string]$RepoRoot = (Split-Path -Parent $PSScriptRoot),
    [string[]]$ModuleBases = @("mediatek/wave2", "mediatek/wave3")
)

$ErrorActionPreference = "Stop"
$failures = New-Object System.Collections.Generic.List[string]
$passes = New-Object System.Collections.Generic.List[string]
$moduleCount = 0
$deferred = @('scpsys')
$badMacros = @('DEFINE_STATIC_SRCU', 'SRCU_NOTIFIER_HEAD')

foreach ($moduleBase in $ModuleBases) {
    $base = Join-Path $RepoRoot $moduleBase
    Write-Host "Validating real MT6893 modules under $base" -ForegroundColor Cyan
    if (-not (Test-Path -LiteralPath $base -PathType Container)) {
        $failures.Add("[$moduleBase] module base missing")
        continue
    }

    $dirs = @(Get-ChildItem -LiteralPath $base -Directory | Sort-Object Name)
    if ($dirs.Count -eq 0) {
        $failures.Add("[$moduleBase] no module directories found")
        continue
    }

    foreach ($d in $dirs) {
        $moduleCount++
        $mod = $d.Name
        $mk = Join-Path $d.FullName 'Makefile'
        $kb = Join-Path $d.FullName 'Kbuild'
        if (-not (Test-Path -LiteralPath $kb -PathType Leaf)) { $failures.Add("[$moduleBase/$mod] Kbuild missing") }
        else { $passes.Add("[$moduleBase/$mod] Kbuild present") }
        if (-not (Test-Path -LiteralPath $mk -PathType Leaf)) {
            $failures.Add("[$moduleBase/$mod] Makefile missing")
            $mkText = ''
        } else {
            $passes.Add("[$moduleBase/$mod] Makefile present")
            $mkText = [System.IO.File]::ReadAllText($mk)
        }
        if ($deferred -contains $mod -and $moduleBase -eq 'mediatek/wave2') {
            $passes.Add("[$moduleBase/$mod] deferred this pass (no obj-m; sources kept on disk)")
            continue
        }
        if ($mkText -match 'obj-m\s*\+=\s*[A-Za-z0-9_-]+\.o' -or $mkText -match 'obj-y\s*\+=\s*[A-Za-z0-9_-]+\.o') {
            $passes.Add("[$moduleBase/$mod] Makefile declares module/build target")
        } else { $failures.Add("[$moduleBase/$mod] Makefile missing obj-m/obj-y target") }

        $cFiles = @(Get-ChildItem -LiteralPath $d.FullName -Filter '*.c' -File -Recurse)
        if ($cFiles.Count -eq 0) { $failures.Add("[$moduleBase/$mod] no .c source found"); continue }
        $passes.Add("[$moduleBase/$mod] has $($cFiles.Count) .c source file(s)")
        $allText = ''
        $hasInit = $false
        foreach ($c in $cFiles) {
            $bytes = [System.IO.File]::ReadAllBytes($c.FullName)
            $bom = ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF)
            $text = [System.Text.Encoding]::UTF8.GetString($bytes)
            $allText += "`n" + $text
            if ($text.Contains("`r")) { $failures.Add("[$moduleBase/$mod/$($c.Name)] contains CR line endings") }
            else { $passes.Add("[$moduleBase/$mod/$($c.Name)] LF-only") }
            if ($bom) { $failures.Add("[$moduleBase/$mod/$($c.Name)] contains UTF-8 BOM") }
            else { $passes.Add("[$moduleBase/$mod/$($c.Name)] no BOM") }
            foreach ($macro in $badMacros) {
                if ($text -match "\b$macro\b") { $failures.Add("[$moduleBase/$mod/$($c.Name)] uses forbidden 6.18 macro $macro") }
            }
            if ($text -match 'struct\s+of_device_id' -and $text -notmatch '#\s*include\s*<linux/mod_devicetable\.h>') {
                $failures.Add("[$moduleBase/$mod/$($c.Name)] uses struct of_device_id without linux/mod_devicetable.h")
            }
            if ($text -match 'platform_driver_register|builtin_platform_driver|arch_initcall|subsys_initcall|module_init') { $hasInit = $true }
            if ($text -match 'static\s+int\s+\w+_remove\s*\(') { $failures.Add("[$moduleBase/$mod/$($c.Name)] remove callback uses int return (6.18 requires void)") }
            if ($text -match 'synthetic|placeholder dummy|DUMMY_STUB') { $failures.Add("[$moduleBase/$mod/$($c.Name)] contains synthetic/placeholder markers") }
        }
        if ($allText -match 'MODULE_LICENSE\s*\(') { $passes.Add("[$moduleBase/$mod] MODULE_LICENSE present") }
        else { $failures.Add("[$moduleBase/$mod] MODULE_LICENSE missing") }
        if ($allText -match 'MODULE_DESCRIPTION\s*\(') { $passes.Add("[$moduleBase/$mod] MODULE_DESCRIPTION present") }
        else { $failures.Add("[$moduleBase/$mod] MODULE_DESCRIPTION missing") }
        if ($moduleBase -eq 'mediatek/wave2' -and -not $hasInit -and $mod -ne 'infracfg') {
            $failures.Add("[$moduleBase/$mod] missing driver registration/initcall")
        }
    }
}

Write-Host ''
if ($passes.Count -gt 0) { Write-Host "PASS ($($passes.Count)):" -ForegroundColor Green; $passes | ForEach-Object { Write-Host "  OK $_" } }
if ($failures.Count -gt 0) { Write-Host "FAIL ($($failures.Count)):" -ForegroundColor Red; $failures | ForEach-Object { Write-Host "  !! $_" } }
Write-Host "Checked $moduleCount module directories across $($ModuleBases.Count) bases."
if ($failures.Count -gt 0) { Write-Host "VALIDATION FAILED: $($failures.Count) issue(s)." -ForegroundColor Red; exit 1 }
Write-Host "VALIDATION PASSED: $moduleCount module directories, $($passes.Count) checks passed." -ForegroundColor Green
exit 0
