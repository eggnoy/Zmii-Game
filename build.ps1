$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Force "$PSScriptRoot\build"|Out-Null
& g++ -std=c++17 -O2 -finput-charset=UTF-8 -static -s -shared "$PSScriptRoot\game.cpp" -o "$PSScriptRoot\build\game.dll" -lgdiplus -lshlwapi -lgdi32 -luser32 '-Wl,--no-insert-timestamp'
if($LASTEXITCODE){throw 'Game build failed'}
$meta=[IO.File]::ReadAllText("$PSScriptRoot\guide.json").Replace([string][char]13,'')
$words=[IO.File]::ReadAllText("$PSScriptRoot\words.tsv").Replace([string][char]13,'').Trim()
$nl=[string][char]10
$file="$PSScriptRoot\Zmii-Game.zmiiplugin"
[IO.File]::Copy("$PSScriptRoot\build\game.dll",$file,$true)
[IO.File]::AppendAllText($file,$nl+'ZMII-GAME-META-1'+$nl+$words+$nl+'---STUDIO---'+$nl+$meta,[Text.UTF8Encoding]::new($false))
# Ship the complete projects inside the same verified file, including for offline installs.
$root=Join-Path "$PSScriptRoot\Examples" 'Игры'
$items=[string[]](Get-ChildItem -LiteralPath $root -Recurse -File | Where-Object { $_.Extension -in '.zmii','.zmiiprojekt','.png','.md' } | ForEach-Object {$_.FullName})
[Array]::Sort($items,[StringComparer]::Ordinal)
$data=[Text.StringBuilder]::new()
[void]$data.Append($nl+'---PROJECTS---'+$nl)
foreach($path in $items){
 $name=$path.Substring($root.Length+1).Replace('\','/')
 $bytes=[IO.File]::ReadAllBytes($path)
 if([IO.Path]::GetExtension($path) -ne '.png'){$bytes=[Text.Encoding]::UTF8.GetBytes([IO.File]::ReadAllText($path).Replace([string][char]13,''))}
 [void]$data.Append($name+[char]9+[Convert]::ToBase64String($bytes)+$nl)
}
[IO.File]::AppendAllText($file,$data.ToString(),[Text.UTF8Encoding]::new($false))
(Get-FileHash $file).Hash
