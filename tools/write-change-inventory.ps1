$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$output = Join-Path $root "docs\CHANGED_FILES.md"

function Get-RelativePath([string]$Path) {
  return [IO.Path]::GetFullPath($Path).Substring(
    $root.Length).TrimStart("\").Replace("\", "/")
}

$lines = [Collections.Generic.List[string]]::new()
$lines.Add("# XAI-System change inventory")
$lines.Add("")
$lines.Add("This inventory describes the consolidated standalone tree.")
$lines.Add("")
$lines.Add("## Final root layout")
$lines.Add("")
foreach ($directory in @(
    "core", "modules", "plugins", "configs", "assets",
    "docs", "tools", "tests", "package"
  )) {
  $files = @(Get-ChildItem -LiteralPath (Join-Path $root $directory) `
    -Recurse -File -Force | Where-Object {
      $_.FullName -notmatch "[\\/](obj|obj-windows|__pycache__)[\\/]"
    })
  $label = if ($files.Count -eq 1) { "file" } else { "files" }
  $lines.Add("- ``$directory/``: $($files.Count) $label")
}
$lines.Add('- `README.md`')
$lines.Add('- `XAI-System.version`')
$lines.Add("")
$lines.Add("## Consolidation")
$lines.Add("")
$lines.Add('- Bot runtime source is owned by `modules/xai_bot_engine/`.')
$lines.Add('- Assistant bridge contracts are owned by `modules/xai_groq_bridge/`.')
$lines.Add('- Build-only SDKs and toolchain inputs are owned by `tools/dependencies/`.')
$lines.Add('- Canonical runtime configuration is owned directly by `configs/`.')
$lines.Add('- Bot navigation assets are owned by `assets/bots/waypoints/`.')
$lines.Add('- Generated builds and release staging are excluded from the final tree.')
$lines.Add("")
$lines.Add("## XAI modules")
$lines.Add("")
Get-ChildItem -LiteralPath (Join-Path $root "core\modules") -Directory |
  Where-Object { $_.Name -like "xai_*" } |
  Sort-Object Name |
  ForEach-Object { $lines.Add("- ``$($_.Name)``") }
$lines.Add("")
$lines.Add("## XAI plugins")
$lines.Add("")
Get-ChildItem -LiteralPath (Join-Path $root "plugins") -Filter "xai_*.sma" -File |
  Sort-Object Name |
  ForEach-Object { $lines.Add("- ``$($_.BaseName)``") }
$lines.Add("")
$lines.Add("## Product integration files")
$lines.Add("")
foreach ($directory in @(
    "assets", "configs", "docs", "modules\xai_groq_bridge",
    "plugins", "tests", "tools"
  )) {
  Get-ChildItem -LiteralPath (Join-Path $root $directory) -Recurse -File -Force |
    Where-Object {
      $_.FullName -notlike (Join-Path $root "tools\dependencies\*") -and
      $_.FullName -ne $output
    } |
    Sort-Object FullName |
    ForEach-Object { $lines.Add("- ``$(Get-RelativePath $_.FullName)``") }
}

[IO.File]::WriteAllLines(
  $output,
  $lines,
  [Text.UTF8Encoding]::new($false)
)
Write-Host "Wrote $output"
