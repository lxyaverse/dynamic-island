# port.ps1
# Turns the Windhawk mod source into a standalone-buildable file.
# Your original dynamic_island.cpp is left untouched; the result is written to
# dynamic_island_standalone.cpp.
#
# What it changes:
#   1. Includes windhawk_shim.h (settings.ini / state.ini instead of Windhawk storage).
#   2. Deletes the Windhawk "tool mod" launcher at the bottom of the file. That is
#      the block that hooks the process entry point and spawns a child process
#      through CreateProcessInternalW. A standalone .exe doesn't need any of it.
#   3. Repoints the "Open Windhawk settings" menu item at settings.ini and adds
#      an "Exit Dynamic Island" item.

param(
    [string]$Source = "dynamic_island.cpp",
    [string]$Output = "dynamic_island_standalone.cpp"
)
$ErrorActionPreference = "Stop"

function Fail($message) {
    Write-Host "port.ps1: $message" -ForegroundColor Red
    exit 1
}

if (-not (Test-Path $Source)) { Fail "can't find $Source" }
$code = [IO.File]::ReadAllText((Resolve-Path $Source).Path)

# 1. Windhawk API stand-ins.
$anchor = "using Microsoft::WRL::ComPtr;"
if ($code.IndexOf($anchor) -lt 0) { Fail "anchor '$anchor' not found" }
if ($code.IndexOf("windhawk_shim.h") -lt 0) {
    $code = $code.Replace($anchor, "#include `"windhawk_shim.h`"`r`n`r`n$anchor")
}

# 2. Remove the tool-mod launcher block.
$marker = $code.IndexOf("// Windhawk tool mod implementation")
if ($marker -lt 0) { Fail "tool-mod launcher block not found (already removed?)" }
$cut = $code.LastIndexOf("`n", $marker - 2)
$code = $code.Substring(0, $cut + 1)

# 3a. Menu labels.
$oldItem = 'AppendMenuW(menu, MF_STRING, 9, L"Open Windhawk settings");'
$newItem = 'AppendMenuW(menu, MF_STRING, 9, L"Open settings file");' + "`r`n    " +
           'AppendMenuW(menu, MF_STRING, 99, L"Exit Dynamic Island");'
if ($code.IndexOf($oldItem) -lt 0) { Fail "menu item not found" }
$code = $code.Replace($oldItem, $newItem)

# 3b. Menu handlers.
$start = $code.IndexOf("case 9: {")
$end = $code.IndexOf("case 10: {", [Math]::Max($start, 0))
if ($start -lt 0 -or $end -lt 0) { Fail "menu handler not found" }

$newCase = @'
case 9: {
            // Standalone build: settings live in settings.ini next to the .exe.
            const std::wstring ini = L"\"" + whshim::SettingsPath() + L"\"";
            ShellExecuteW(nullptr, L"open", L"notepad.exe", ini.c_str(), nullptr, SW_SHOWNORMAL);
            break;
        }
        case 99:
            PostThreadMessageW(whshim::g_mainThreadId, WM_QUIT, 0, 0);
            break;
'@
$newCase = $newCase + "`r`n        "

$code = $code.Substring(0, $start) + $newCase + $code.Substring($end)

$outPath = Join-Path (Get-Location) $Output
[IO.File]::WriteAllText($outPath, $code, (New-Object Text.UTF8Encoding $false))
Write-Host "Wrote $Output"
