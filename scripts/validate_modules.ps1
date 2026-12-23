# scripts/validate_modules.ps1
# Validates MediaTek MT6893 modules under wave2, wave3, and port_618 for Linux 6.18.

param(
    [string]$RepoRoot = (Split-Path -Parent $PSScriptRoot),
    [string[]]$ModuleBases = @("mediatek/wave2", "mediatek/wave3", "port_618")
)

$ErrorActionPreference = "Stop"
$failures = New-Object System.Collections.Generic.List[string]
$passes   = New-Object System.Collections.Generic.List[string]
$moduleCount = 0
$deferred = @('scpsys')
$badMacros = @('DEFINE_STATIC_SRCU', 'SRCU_NOTIFIER_HEAD')

function Get-ObjTargets([string]$text) {
    $list = New-Object System.Collections.Generic.List[string]
    foreach ($line in ($text -split "`n")) {
        if ($line -match '^\s*(obj-m|obj-y)\s*\+?=\s*(.+)$') {
            foreach ($tok in ($Matches[2] -split '\s+')) {
                $t = $tok.Trim()
                if ($t -match '^([A-Za-z0-9_.-]+)\.o$') {
                    if (-not $list.Contains($Matches[1])) { $list.Add($Matches[1]) }
                }
            }
        }
    }
    return $list
}

function Get-ModuleSources([string]$dir, [string]$mod, [string]$text) {
    $srcs = New-Object System.Collections.Generic.List[string]
    $pattern = '(?m)^\s*' + [regex]::Escape($mod) + '\-y\s*:?=\s*(.+)$'
    $m = [regex]::Match($text, $pattern)
    if ($m.Success) {
        foreach ($tok in ($m.Groups[1].Value -split '\s+')) {
            if ($tok -match '^([A-Za-z0-9_.-]+)\.o$') {
                $c = Join-Path $dir ($Matches[1] + '.c')
                if (Test-Path -LiteralPath $c) { $srcs.Add($c) }
            }
        }
    }
    if ($srcs.Count -eq 0) {
        $c = Join-Path $dir ($mod + '.c')
        if (Test-Path -LiteralPath $c) { $srcs.Add($c) }
    }
    return $srcs
}

function Check-Hygiene([string]$modLabel, [string]$cFile) {
    $bytes = [System.IO.File]::ReadAllBytes($cFile)
    $bom = ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF)
    $text = [System.Text.Encoding]::UTF8.GetString($bytes)
    if ($text.Contains("`r")) { $failures.Add("[$modLabel/$($cFile | Split-Path -Leaf)] contains CR line endings") }
    else { $passes.Add("[$modLabel/$($cFile | Split-Path -Leaf)] LF-only") }
    if ($bom) { $failures.Add("[$modLabel/$($cFile | Split-Path -Leaf)] contains UTF-8 BOM") }
    else { $passes.Add("[$modLabel/$($cFile | Split-Path -Leaf)] no BOM") }
    foreach ($macro in $badMacros) {
        if ($text -match "\b$macro\b") { $failures.Add("[$modLabel/$($cFile | Split-Path -Leaf)] uses forbidden 6.18 macro $macro") }
    }
    if ($text -match 'struct\s+of_device_id' -and $text -notmatch '#\s*include\s*<linux/mod_devicetable\.h>') {
        $failures.Add("[$modLabel/$($cFile | Split-Path -Leaf)] uses struct of_device_id without linux/mod_devicetable.h")
    }
    if ($text -match 'static\s+int\s+\w+_remove\s*\(') { $failures.Add("[$modLabel/$($cFile | Split-Path -Leaf)] remove callback uses int return (6.18 requires void)") }
    if ($text -match 'synthetic|placeholder dummy|DUMMY_STUB') { $failures.Add("[$modLabel/$($cFile | Split-Path -Leaf)] contains synthetic/placeholder markers") }
    return $text
}

foreach ($moduleBase in $ModuleBases) {
    $base = Join-Path $RepoRoot $moduleBase
    Write-Host "Validating real MT6893 modules under $base" -ForegroundColor Cyan
    if (-not (Test-Path -LiteralPath $base -PathType Container)) {
        $failures.Add("[$moduleBase] module base missing")
        continue
    }

    if ($moduleBase -eq 'port_618') {
        # port_618 is a single-module base (x6739_stubs), not a container of dirs.
        $dirs = @(Get-Item -LiteralPath $base)
    } else {
        $dirs = @(Get-ChildItem -LiteralPath $base -Directory | Sort-Object Name)
    }
    if ($dirs.Count -eq 0) {
        $failures.Add("[$moduleBase] no module directories found")
        continue
    }

    foreach ($d in $dirs) {
        $modDirName = $d.Name
        $mk = Join-Path $d.FullName 'Makefile'
        $kb = Join-Path $d.FullName 'Kbuild'
        $kbText = ''; $mkText = ''
        if (-not (Test-Path -LiteralPath $kb -PathType Leaf)) { $failures.Add("[$moduleBase/$modDirName] Kbuild missing") }
        else { $passes.Add("[$moduleBase/$modDirName] Kbuild present"); $kbText = [System.IO.File]::ReadAllText($kb) }
        if (-not (Test-Path -LiteralPath $mk -PathType Leaf)) {
            $failures.Add("[$moduleBase/$modDirName] Makefile missing")
        } else {
            $passes.Add("[$moduleBase/$modDirName] Makefile present")
            $mkText = [System.IO.File]::ReadAllText($mk)
        }

        if ($deferred -contains $modDirName -and $moduleBase -eq 'mediatek/wave2') {
            $passes.Add("[$moduleBase/$modDirName] deferred this pass (intentionally no obj-m target)")
            continue
        }

        # Kbuild is authoritative; fall back to Makefile if Kbuild empty of obj-m
        $kbTargets = Get-ObjTargets $kbText
        $mkTargets = Get-ObjTargets $mkText
        $targets = if ($kbTargets.Count -gt 0) { $kbTargets } else { $mkTargets }

        if ($targets.Count -eq 0) {
            $failures.Add("[$moduleBase/$modDirName] no obj-m/obj-y target in Kbuild or Makefile")
            continue
        }

        # Per-module validation
        foreach ($t in $targets) {
            $moduleCount++
            $modLabel = "$moduleBase/$modDirName/$t"

            if ($deferred -contains $modDirName -and $moduleBase -eq 'mediatek/wave2') {
                $passes.Add("[$modLabel] deferred this pass (no obj-m; sources kept on disk)")
                continue
            }

            $srcs = Get-ModuleSources $d.FullName $t $kbText
            if ($srcs.Count -eq 0) { $srcs = Get-ModuleSources $d.FullName $t $mkText }
            if ($srcs.Count -eq 0) { $failures.Add("[$modLabel] no .c source file(s) resolved"); continue }
            $passes.Add("[$modLabel] has $($srcs.Count) .c source file(s)")

            $hasInit = $false
            $allModuleText = ''
            foreach ($c in $srcs) {
                $tx = Check-Hygiene $modLabel $c
                $allModuleText += "`n" + $tx
                if ($tx -match 'platform_driver_register|builtin_platform_driver|arch_initcall|subsys_initcall|module_init') { $hasInit = $true }
            }

            if ($allModuleText -match 'MODULE_LICENSE\s*\(') { $passes.Add("[$modLabel] MODULE_LICENSE present") }
            else { $failures.Add("[$modLabel] MODULE_LICENSE missing") }
            if ($allModuleText -match 'MODULE_DESCRIPTION\s*\(') { $passes.Add("[$modLabel] MODULE_DESCRIPTION present") }
            else { $failures.Add("[$modLabel] MODULE_DESCRIPTION missing") }

            if ($moduleBase -eq 'mediatek/wave2' -and -not $hasInit -and $modDirName -ne 'infracfg') {
                $failures.Add("[$modLabel] missing driver registration/initcall")
            }

            # Kbuild/Makefile target consistency
            if ($kbTargets.Count -gt 0 -and $mkTargets.Count -gt 0) {
                if (-not ($kbTargets.Contains($t) -and $mkTargets.Contains($t))) {
                    $failures.Add("[$modLabel] Kbuild/Makefile target mismatch: Kbuild=$($kbTargets -join ',') Makefile=$($mkTargets -join ',')")
                } else {
                    $passes.Add("[$modLabel] Kbuild/Makefile target consistent ($t)")
                }
            }
        }
    }
}

Write-Host ""
if ($passes.Count -gt 0) { Write-Host "PASS ($($passes.Count)):" -ForegroundColor Green; $passes | ForEach-Object { Write-Host "  OK $_" } }
if ($failures.Count -gt 0) { Write-Host "FAIL ($($failures.Count)):" -ForegroundColor Red; $failures | ForEach-Object { Write-Host "  !! $_" } }
Write-Host "Checked $moduleCount module targets across $($ModuleBases.Count) bases."
if ($failures.Count -gt 0) { Write-Host "VALIDATION FAILED: $($failures.Count) issue(s)." -ForegroundColor Red; exit 1 }
Write-Host "VALIDATION PASSED: $moduleCount module targets, $($passes.Count) checks passed." -ForegroundColor Green
exit 0
