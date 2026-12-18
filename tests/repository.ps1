# Run from any working directory. All paths passed to check-ignore are probes.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
Push-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
try {
    $references = @('The-King-Is-Watching-AnkerGames', 'Booster-Pack-Heroes-AnkerGames')
    $probes = @('data/asset_manifest.json', 'assets_local/probe.png')
    foreach ($folder in $references) {
        $probes += "$folder/"
        $probes += "$folder/nested/probe.png"
    }
    foreach ($folder in 'build', 'out', 'bin', 'logs', 'saves') {
        $probes += "$folder/probe.txt"
    }
    foreach ($extension in 'exe', 'pdb', 'obj', 'ilk', 'dll', 'zip', '7z', 'rar', 'tar', 'gz', 'xz', 'bz2', 'zst', 'tgz') {
        $probes += "probe.$extension"
    }
    $ignored = @(git check-ignore --no-index -- @probes)
    if ($LASTEXITCODE -gt 1) { throw 'git check-ignore failed' }
    $missing = @($probes | Where-Object { $_ -cnotin $ignored })
    if ($missing.Count) { throw "Missing ignore rules for $($missing -join ', ')" }

    # A forced add bypasses ignore rules. Check the index independently.
    $tracked = @(git ls-files --cached --ignored --exclude-from=.gitignore)
    if ($LASTEXITCODE -ne 0) { throw 'git ls-files failed' }
    if ($tracked.Count) { throw "Ignored files in Git index: $($tracked -join ', ')" }

    $manifest = Get-Content -Raw -Encoding UTF8 -LiteralPath 'data/asset_manifest.example.json' | ConvertFrom-Json
    $keys = @('tile.plains', 'tile.forest', 'tile.mountain', 'tile.lake', 'building.keep', 'building.portal')
    foreach ($key in $keys) {
        if ($key -cnotin $manifest.textures.PSObject.Properties.Name) {
            throw "Missing texture key: $key"
        }
    }
    $decoded = ConvertTo-Json -InputObject $manifest -Depth 32 -Compress
    foreach ($folder in $references) {
        if ($decoded -match [regex]::Escape($folder)) {
            throw "Example manifest refers to $folder"
        }
    }
    Write-Output "Passed $($probes.Count) ignore probes, Git index and example manifest checks."
}
finally {
    Pop-Location
}
