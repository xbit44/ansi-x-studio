param([Parameter(Mandatory)][ValidateSet('Win32','x64')][string]$Arch)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true

$archive = Join-Path $env:RUNNER_TEMP 'libwebp-1.6.0.tar.gz'
Invoke-WebRequest 'https://storage.googleapis.com/downloads.webmproject.org/releases/webp/libwebp-1.6.0.tar.gz' -OutFile $archive
if ((Get-FileHash $archive).Hash -ne 'E4AB7009BF0629FD11982D4C2AA83964CF244CFFBA7347ECD39019A9E38C4564') {
    throw 'Unexpected libwebp 1.6.0 checksum'
}
tar -xzf $archive -C $env:RUNNER_TEMP
cmake -S . -B build -G 'Visual Studio 17 2022' -A $Arch "-DWEBP_SRC:PATH=$env:RUNNER_TEMP/libwebp-1.6.0"
cmake --build build --config Release --parallel 2
python3 tools/ci/samples.py
$env:AX_SAMPLES = (Resolve-Path build/samples).Path
$studio = Start-Process -FilePath build/Release/ANSI-X.exe -ArgumentList 'examples/nightwave-source.png' -PassThru
try {
    for ($i = 0; $i -lt 60; $i++) {
        $studio.Refresh()
        if ($studio.HasExited) { throw 'Studio exited during startup' }
        if ($studio.MainWindowTitle -like '*nightwave-source.png*') { break }
        Start-Sleep -Milliseconds 500
    }
    if ($studio.MainWindowTitle -notlike '*nightwave-source.png*') { throw 'Studio did not open Nightwave' }
    if (!$studio.CloseMainWindow() -or !$studio.WaitForExit(10000) -or $studio.ExitCode -ne 0) {
        throw 'Studio failed to close normally'
    }
} finally {
    if (!$studio.HasExited) { $studio.Kill() }
}
./build/Release/checks.exe build/pictures build/checks
