$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    python -B launcher/package.py
    if ($LASTEXITCODE) {throw 'Could not package the source files.'}
    python -B launcher/soundtrack.py
    if ($LASTEXITCODE) {throw 'Could not package Big Band.'}
    $work = 'build/setup'
    (Get-FileHash "$work/source.zip").Hash | Set-Content -Encoding ascii "$work/revision.txt"
    $sdk = (dotnet --list-sdks | Select-Object -Last 1)
    if ($sdk -notmatch '^(\S+) \[([^\]]+)\]') {throw 'A .NET SDK is required to build the launcher.'}
    $csc = Join-Path $Matches[2] "$($Matches[1])/Roslyn/bincore/csc.dll"
    $fx = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319'
    $refs = 'mscorlib','System','System.Core','System.Windows.Forms','System.Drawing','System.IO.Compression' |
        ForEach-Object { "/r:$fx/$_.dll" }
    $sources = 'launcher/Builder.cs','launcher/Artwork.cs'
    $name = 'MelusinaSTG'
    $sources += 'launcher/Launcher.cs','launcher/Theme.cs','launcher/Text.cs'
    dotnet $csc /nologo /nostdlib /deterministic+ /debug- /platform:x64 /target:winexe /optimize+ /utf8output /win32icon:art/Naious.ico "/out:$work/$name.exe" @refs "/resource:$work/source.zip,source.zip" "/resource:$work/BigBand.zip,BigBand.zip" "/resource:$work/BigBand.lock,BigBand.lock" "/resource:$work/revision.txt,revision.txt" /resource:launcher/Naious.png,Naious.png /resource:launcher/Melusina.png,Melusina.png /resource:disks.txt,disks.txt /resource:launcher/tools.lock,tools.lock @sources
    if ($LASTEXITCODE) {throw 'Launcher build failed.'}
} finally {
    Pop-Location
}
