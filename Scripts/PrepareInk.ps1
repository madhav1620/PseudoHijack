$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$repo = "$root/Saved/Ink/upstream"
$pin = '34a2e9e940fceb83f733d81b6217b973d6a33be3'
if (!(Test-Path "$repo/.git")) {
    git init --quiet $repo
    if ($LASTEXITCODE) { throw 'Cannot create local Inkpot cache' }
}
git -C $repo cat-file -e $pin
if ($LASTEXITCODE) {
    git -C $repo fetch --depth=1 https://github.com/The-Chinese-Room/Inkpot.git $pin
    if ($LASTEXITCODE) { throw 'Cannot acquire Inkpot' }
}
$plugin = "$root/Plugins/Inkpot"
$zip = "$root/Saved/Ink/runtime.zip"
git -C $repo archive --format=zip "--output=$zip" $pin LICENSE Source/Inkpot Source/InkPlusPlus ThirdParty/InkCommandLine/windows
if ($LASTEXITCODE) { throw 'Missing pinned Inkpot revision' }
Expand-Archive $zip "$root/Saved/Ink/pinned" -Force
New-Item -ItemType Directory -Force $plugin | Out-Null
Copy-Item "$root/Saved/Ink/pinned/Source" $plugin -Recurse -Force
Copy-Item "$root/Saved/Ink/pinned/LICENSE" $plugin -Force
