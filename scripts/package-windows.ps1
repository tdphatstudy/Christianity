param(
    [Parameter(Mandatory=$true)][string]$QtRoot,
    [string]$BuildDir = 'build/windows',
    [string]$Destination = 'dist/Lumen'
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent
$QtRoot = (Resolve-Path -LiteralPath $QtRoot).Path
$buildPath = Join-Path $repo $BuildDir
$outputPath = Join-Path $repo $Destination
if (-not (Test-Path -LiteralPath (Join-Path $buildPath 'lumen.exe'))) { throw 'Build lumen first.' }
$env:PATH = "$QtRoot/bin;$QtRoot/Tools/mingw1310_64/bin;$env:PATH"
New-Item -ItemType Directory -Force -Path $outputPath | Out-Null
Copy-Item -LiteralPath (Join-Path $buildPath 'lumen.exe') -Destination (Join-Path $outputPath 'Lumen.exe') -Force
Copy-Item -LiteralPath (Join-Path $buildPath 'pdfium.dll') -Destination $outputPath -Force
$speechRoot = Join-Path $repo '.tools/qt-speech'
if (-not (Test-Path -LiteralPath (Join-Path $speechRoot 'bin/Qt6TextToSpeech.dll'))) { $speechRoot = $QtRoot }
Copy-Item -LiteralPath (Join-Path $speechRoot 'bin/Qt6TextToSpeech.dll') -Destination $outputPath -Force
Copy-Item -LiteralPath (Join-Path $speechRoot 'bin/Qt6Multimedia.dll') -Destination $outputPath -Force
New-Item -ItemType Directory -Force -Path (Join-Path $outputPath 'texttospeech') | Out-Null
Copy-Item -LiteralPath (Join-Path $speechRoot 'plugins/texttospeech/qtexttospeech_sapi.dll') -Destination (Join-Path $outputPath 'texttospeech') -Force
New-Item -ItemType Directory -Force -Path (Join-Path $outputPath 'multimedia') | Out-Null
Copy-Item -LiteralPath (Join-Path $speechRoot 'plugins/multimedia/windowsmediaplugin.dll') -Destination (Join-Path $outputPath 'multimedia') -Force
Copy-Item -LiteralPath (Join-Path $speechRoot 'plugins/multimedia/ffmpegmediaplugin.dll') -Destination (Join-Path $outputPath 'multimedia') -Force
foreach ($codec in @('avcodec-61','avformat-61','avutil-59','swresample-5','swscale-8')) {
    Copy-Item -LiteralPath (Join-Path $speechRoot "bin/$codec.dll") -Destination $outputPath -Force
}
$neuralRoot = Join-Path $repo '.tools/neural'
if (-not (Test-Path -LiteralPath (Join-Path $neuralRoot 'voices/manifest.json'))) { throw 'Fetch offline neural voice packs before packaging.' }
New-Item -ItemType Directory -Force -Path (Join-Path $outputPath 'speech') | Out-Null
foreach ($folder in @('piper','voices','notices','modern')) {
    Copy-Item -LiteralPath (Join-Path $neuralRoot $folder) -Destination (Join-Path $outputPath 'speech') -Recurse -Force
}
Copy-Item -LiteralPath (Join-Path $neuralRoot 'sources.json') -Destination (Join-Path $outputPath 'speech') -Force
Copy-Item -LiteralPath (Join-Path $repo 'scripts/local_speech_worker.py') -Destination (Join-Path $outputPath 'speech/modern/worker.py') -Force
Copy-Item -LiteralPath (Join-Path $repo 'scripts/speech_prosody.py') -Destination (Join-Path $outputPath 'speech/modern/speech_prosody.py') -Force
Copy-Item -LiteralPath (Join-Path $repo 'content/books') -Destination $outputPath -Recurse -Force
New-Item -ItemType Directory -Force -Path (Join-Path $outputPath 'licenses') | Out-Null
Copy-Item -LiteralPath (Join-Path $repo '.tools/pdfium/licenses') -Destination (Join-Path $outputPath 'licenses/pdfium') -Recurse -Force
Copy-Item -LiteralPath (Join-Path $repo '.tools/pdfium/release.json') -Destination (Join-Path $outputPath 'licenses/pdfium-release.json') -Force
Copy-Item -LiteralPath (Join-Path $repo 'content/community-assets.json') -Destination (Join-Path $outputPath 'licenses/community-assets.json') -Force
Copy-Item -LiteralPath (Join-Path $repo 'content/saint-artwork.json') -Destination (Join-Path $outputPath 'licenses/saint-artwork.json') -Force
if (Test-Path -LiteralPath (Join-Path $speechRoot 'source.json')) {
    Copy-Item -LiteralPath (Join-Path $speechRoot 'source.json') -Destination (Join-Path $outputPath 'licenses/qt-speech-source.json') -Force
}
if (Test-Path -LiteralPath (Join-Path $repo 'licenses/qt')) {
    Copy-Item -LiteralPath (Join-Path $repo 'licenses/qt') -Destination (Join-Path $outputPath 'licenses') -Recurse -Force
}
Copy-Item -LiteralPath (Join-Path $repo 'licenses/ffmpeg') -Destination (Join-Path $outputPath 'licenses') -Recurse -Force
Copy-Item -LiteralPath (Join-Path $speechRoot 'sbom/qtmultimedia-6.11.2.spdx.json') -Destination (Join-Path $outputPath 'licenses/qt-multimedia-sbom.json') -Force
$deployBin = Join-Path $repo '.tools/qt-deploy/bin'
New-Item -ItemType Directory -Force -Path $deployBin | Out-Null
Get-ChildItem -LiteralPath (Join-Path $QtRoot 'bin') -Filter '*.dll' | ForEach-Object {
    $target = Join-Path $deployBin $_.Name
    if (-not (Test-Path -LiteralPath $target) -or (Get-Item -LiteralPath $target).Length -ne $_.Length -or (Get-Item -LiteralPath $target).LastWriteTimeUtc -ne $_.LastWriteTimeUtc) {
        Copy-Item -LiteralPath $_.FullName -Destination $target -Force
    }
}
Copy-Item -LiteralPath (Join-Path $QtRoot 'bin/qtpaths.exe') -Destination $deployBin -Force
Copy-Item -LiteralPath (Join-Path $speechRoot 'bin/Qt6TextToSpeech.dll') -Destination $deployBin -Force
Copy-Item -LiteralPath (Join-Path $speechRoot 'bin/Qt6Multimedia.dll') -Destination $deployBin -Force
$qtPathsRoot = $QtRoot.Replace('\','/')
$deploymentConfig = "[Paths]`nPrefix=..`nBinaries=bin`nLibraries=$qtPathsRoot/lib`nPlugins=$qtPathsRoot/plugins`nQmlImports=$qtPathsRoot/qml`nArchData=$qtPathsRoot`nData=$qtPathsRoot`nTranslations=$qtPathsRoot/translations`nLibraryExecutables=$qtPathsRoot/bin`n"
[System.IO.File]::WriteAllText((Join-Path $deployBin 'qt.conf'), $deploymentConfig, [System.Text.UTF8Encoding]::new($false))
& (Join-Path $QtRoot 'bin/windeployqt.exe') --qtpaths (Join-Path $deployBin 'qtpaths.exe') --no-ffmpeg --dir $outputPath --qmldir (Join-Path $repo 'qml') --compiler-runtime --no-translations (Join-Path $outputPath 'Lumen.exe')
if ($LASTEXITCODE -ne 0) { throw 'Qt deployment failed.' }
Write-Output "Portable application: $outputPath/Lumen.exe"
