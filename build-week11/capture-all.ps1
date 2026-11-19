$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$app = Join-Path $PSScriptRoot 'build/bin/cg.exe'
$names = @('basic','repeat','mirrored','clamp-edge','clamp-border','nearest','linear','no-mipmap','mipmap','black-cube','invalid-mag','uv4')
for ($i=0; $i -lt $names.Count; $i++) {
    $dest = 'screenshots/{0:D2}-{1}.ppm' -f ($i+1),$names[$i]
    & $app --frames 3 --preset $names[$i] --capture $dest
    if ($LASTEXITCODE -ne 0) { throw "Failed preset: $($names[$i])" }
}
