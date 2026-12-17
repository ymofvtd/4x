# Optional one-way conversion if the original Unity source is supplied again.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$original = Join-Path (Split-Path $root) 'My4XGame'
if (!(Test-Path -LiteralPath "$original\ProjectSettings\ProjectVersion.txt")) {
    throw 'The Unity source has been retired. Use the existing Saved\Exchange input files for Unreal imports.'
}
$scratch = Join-Path $root 'Saved\SourceCopy'
$exchange = Join-Path $root 'Saved\Exchange'
New-Item -ItemType Directory -Force -Path $scratch,$exchange | Out-Null
foreach ($folder in 'Assets','ProjectSettings','Packages') {
    Copy-Item -LiteralPath (Join-Path $original $folder) -Destination $scratch -Recurse -Force
}
$scripts = Join-Path $scratch 'Assets\_Game\Scripts\World'
function Add-ExportHook($file, $before, $hook) {
    $path = Join-Path $scripts $file
    $code = Get-Content -LiteralPath $path -Raw
    if (!$code.Contains($before)) { throw "Exporter needs updating for $file" }
    [IO.File]::WriteAllText($path, $code.Replace($before, $hook + [Environment]::NewLine + $before))
}
Add-ExportHook 'Landscape.cs' 'readonly List<Mesh> patches' 'public Color32[] Swatches; public float[] Heat; public float[] Elevations => heights;'
Add-ExportHook 'Landscape.cs' 'GradeWorksites(grid,palette,heat);' 'Swatches=palette; Heat=heat;'
Add-ExportHook 'GroveRenderer.cs' 'readonly Dictionary<string,Batch> types' 'public readonly Dictionary<string,List<Matrix4x4>> transforms = new(); public byte[] Shadow;'
Add-ExportHook 'GroveRenderer.cs' 'var group = sectors[ix' 'if (!transforms.TryGetValue(name,out var list)) transforms[name]=list=new(); list.Add(matrix);'
Add-ExportHook 'GroveRenderer.cs' 'shadeData=null;' 'Shadow=shadeData;'
Copy-Item -LiteralPath "$PSScriptRoot\ExportSteppe.cs" -Destination "$scratch\Assets\_Game\Editor\ExportSteppe.cs" -Force
unity run $scratch --timeout 600 --no-tail --log-file "$root\Saved\Export.log" -- -nographics -executeMethod ExportSteppe.Run
if ($LASTEXITCODE) { throw "See Saved/Export.log for the Unity export error" }
Get-Content "$exchange\Summary.txt"
