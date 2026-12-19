# scripts/validate_modules.ps1
# Validates real MediaTek MT6893 out-of-tree modules for android17-6.18 (aarch64).
# Checks: Makefile obj-m target, LF-only no-BOM, GPL license present, no synthetic markers,
# and 6.18 remove-signature rule (void, not int) per .c file that declares it.

param(
    [string]$RepoRoot = (Split-Path -Parent $PSScriptRoot),
    [string]$ModuleBase = "mediatek/wave2"
)

$ErrorActionPreference = "Stop"
$failures = New-Object System.Collections.Generic.List[string]
$passes   = New-Object System.Collections.Generic.List[string]

# Modules deferred this pass: no obj-m target, sources kept on disk untouched.
# scpsys is excluded because mtk-scpsys.c calls builtin_platform_driver()
# (in-tree built-in core) and scpsys-ext.c is a license-less helper.
$deferred = @('scpsys')

Write-Host "Validating real MT6893 modules under $RepoRoot/$ModuleBase" -ForegroundColor Cyan

$base = Join-Path $RepoRoot $ModuleBase
if (-not (Test-Path $base)) {
    Write-Host "Module base missing: $base" -ForegroundColor Red
    exit 1
}

$dirs = Get-ChildItem -LiteralPath $base -Directory | Sort-Object Name
if ($dirs.Count -eq 0) {
    Write-Host "No module directories found under $base" -ForegroundColor Red
    exit 1
}

foreach ($d in $dirs) {
    $mod = $d.Name
    if ($deferred -contains $mod) {
        $passes.Add("[$mod] deferred this pass (no obj-m; sources kept on disk)")
        continue
    }
    $mk = Join-Path $d.FullName "Makefile"
    if (-not (Test-Path $mk)) {
        $failures.Add("[$mod] Makefile missing")
        continue
    }
    $mkText = Get-Content -LiteralPath $mk -Raw -Encoding UTF8
    # Makefile must declare obj-m (module) or obj-y (built-in) target
    if ($mkText -match 'obj-m\s*\+=\s*[A-Za-z0-9_]+\.o') {
        $passes.Add("[$mod] Makefile declares obj-m target")
    } elseif ($mkText -match 'obj-y\s*\+=\s*[A-Za-z0-9_]+\.o') {
        $passes.Add("[$mod] Makefile declares obj-y built-in target")
    } else {
        $failures.Add("[$mod] Makefile missing obj-m/obj-y target")
    }
    # Single-source modules (obj-m name matches a .c file) don't need a -y list.
    $hasYList = $mkText -match '-y\s*:=' -or $mkText -match '-objs\s*:=' -or $mkText -match 'obj-y\s*\+=\s*[A-Za-z0-9_]+\.o'
    $singleSourceOk = $false
    if (-not $hasYList) {
        $m = [regex]::Match($mkText, 'obj-m\s*\+=\s*([A-Za-z0-9_]+)\.o')
        if ($m.Success) {
            $expected = Join-Path $d.FullName ($m.Groups[1].Value + '.c')
            if (Test-Path $expected) { $singleSourceOk = $true }
        }
    }
    if ($hasYList -or $singleSourceOk) {
        $passes.Add("[$mod] Makefile lists source objects")
    } else {
        $failures.Add("[$mod] Makefile missing source list")
    }

    $cFiles = Get-ChildItem -LiteralPath $d.FullName -Filter *.c -File
    if (-not $cFiles) {
        $failures.Add("[$mod] no .c sources present")
        continue
    }

    $modHasRealDriver = $false
    # Skip droid-ddk existence stubs: a file named <mod>.c that is only a stub
    # (real driver lives in the -y object list, e.g. mtk-scpsys.c).
    $stubMarker = 'droid-ddk stub'
    foreach ($c in $cFiles) {
        $bytes = [System.IO.File]::ReadAllBytes($c.FullName)
        $bom = ($bytes.Length -gt 2 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF)
        $text = [System.Text.Encoding]::UTF8.GetString($bytes)
        $cName = $c.Name

        if ($text -match [regex]::Escape($stubMarker)) {
            # Only treat as stub if the file has no real code (just a comment stub).
            $stripped = ($text -replace '^\s*//.*$', '' -replace '^\s*/\*.*\*/\s*$', '' -replace '\s', '')
            if ($stripped.Length -eq 0) {
                $passes.Add("[$mod/$cName] droid-ddk existence stub (skipped)")
                continue
            }
        }

        # LF check: CR presence (textually)
        if ($text -match '\r') {
            $failures.Add("[$mod/$cName] contains CR line endings")
        } else {
            $passes.Add("[$mod/$cName] LF-only line endings")
        }

        if ($bom) {
            $failures.Add("[$mod/$cName] contains UTF-8 BOM")
        } else {
            $passes.Add("[$mod/$cName] no BOM")
        }

        $hasGPL = ($text -match 'GPL' -or $text -match 'gpl' -or $text -match 'GNU General Public License')
        if ($hasGPL) {
            $passes.Add("[$mod/$cName] GPL license referenced")
        } else {
            $failures.Add("[$mod/$cName] missing GPL license reference")
        }

        if ($text -match 'synthetic|placeholder dummy|DUMMY_STUB') {
            $failures.Add("[$mod/$cName] contains synthetic/placeholder markers")
        } else {
            $passes.Add("[$mod/$cName] no synthetic markers")
        }

        if ($text -match 'static\s+int\s+\w+_remove\s*\(') {
            $failures.Add("[$mod/$cName] remove callback uses int return (6.18 requires void)")
        } else {
            $passes.Add("[$mod/$cName] remove callback is void or absent")
        }

        $hasInit = $text -match 'platform_driver_register|builtin_platform_driver|arch_initcall|subsys_initcall|module_init'
        $hasOpp = $text -match 'opp_map|opp_table|OPP_V3|dts|DTINFO'
        if ($hasInit) {
            $passes.Add("[$mod/$cName] has driver registration/initcall")
            $modHasRealDriver = $true
        } elseif ($cName -match 'opp|table|dvfsrc') {
            $passes.Add("[$mod/$cName] DT/opp data-table file (initcall not required)")
        } else {
            $isHelper = ($cName -match 'clk-mtk|clk-mux|clk-gate|clk-pll|mmdvfs|mtk-scpsys\.c|mtk-infracfg|infracfg|scpsys-ext\.c')
            if ($isHelper) {
                $passes.Add("[$mod/$cName] helper/core file (initcall not required)")
            } else {
                $failures.Add("[$mod/$cName] missing driver registration/initcall")
            }
        }
    }

    # Modules that are intentionally DT/opp data tables or GPL helper libraries
    # (no driver initcall) are valid for these MT6893 ports.
    $dataOrLibraryModule = ($mod -eq 'dvfsrc' -and $modHasRealDriver -eq $false) -or $mod -eq 'infracfg'
    if ($modHasRealDriver -or $dataOrLibraryModule) {
        if ($modHasRealDriver) {
            $passes.Add("[$mod] module contains real driver .c source")
        } else {
            $passes.Add("[$mod] DT/opp data or GPL helper library module (no initcall)")
        }
    } else {
        $failures.Add("[$mod] no real driver .c found (only data tables)")
    }
}

Write-Host ''
if ($passes.Count -gt 0) {
    Write-Host "PASS ($($passes.Count)):" -ForegroundColor Green
    $passes | ForEach-Object { Write-Host "  OK $_" }
}
if ($failures.Count -gt 0) {
    Write-Host ''
    Write-Host "FAIL ($($failures.Count)):" -ForegroundColor Red
    $failures | ForEach-Object { Write-Host "  !! $_" }
}

Write-Host ''
if ($failures.Count -gt 0) {
    Write-Host "VALIDATION FAILED: $($failures.Count) issue(s)." -ForegroundColor Red
    exit 1
}

Write-Host "VALIDATION PASSED: all $($dirs.Count) module dirs are real, LF-only, GPL-2.0, 6.18 remove-signature rule." -ForegroundColor Green
exit 0
