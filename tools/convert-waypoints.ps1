param(
  [string]$WaypointDirectory = ""
)

$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
if (-not $WaypointDirectory) {
  $WaypointDirectory = Join-Path $root "assets\bots\waypoints"
}
$WaypointDirectory = [IO.Path]::GetFullPath($WaypointDirectory)
if (-not $WaypointDirectory.StartsWith(
    $root + [IO.Path]::DirectorySeparatorChar,
    [StringComparison]::OrdinalIgnoreCase)) {
  throw "Waypoint directory is outside the workspace: $WaypointDirectory"
}

$expectedMagic = [byte[]](0x78, 0x61, 0x69, 0x62, 0x6f, 0x74, 0x00, 0x00)
$converted = 0
$validated = 0

foreach ($file in Get-ChildItem -LiteralPath $WaypointDirectory -Filter *.wpt -File) {
  $input = [IO.File]::OpenRead($file.FullName)
  try {
    $gzip = [IO.Compression.GZipStream]::new(
      $input, [IO.Compression.CompressionMode]::Decompress)
    try {
      $memory = [IO.MemoryStream]::new()
      $gzip.CopyTo($memory)
      $payload = $memory.ToArray()
      $memory.Dispose()
    } finally {
      $gzip.Dispose()
    }
  } finally {
    $input.Dispose()
  }

  if ($payload.Length -lt 56) {
    throw "Waypoint payload is truncated: $($file.Name)"
  }
  $version = [BitConverter]::ToInt32($payload, 8)
  $nodeCount = [BitConverter]::ToInt32($payload, 20)
  if ($version -ne 5 -or $nodeCount -lt 1 -or $nodeCount -gt 1024) {
    throw "Unsupported waypoint header in $($file.Name): version=$version nodes=$nodeCount"
  }
  $alreadyValid = $true
  for ($i = 0; $i -lt $expectedMagic.Length; $i++) {
    if ($payload[$i] -ne $expectedMagic[$i]) {
      $alreadyValid = $false
      break
    }
  }
  if (-not $alreadyValid) {
    [Array]::Copy($expectedMagic, 0, $payload, 0, $expectedMagic.Length)
    $output = [IO.File]::Open(
      $file.FullName, [IO.FileMode]::Create, [IO.FileAccess]::Write,
      [IO.FileShare]::None)
    try {
      $writer = [IO.Compression.GZipStream]::new(
        $output, [IO.Compression.CompressionLevel]::Optimal)
      try {
        $writer.Write($payload, 0, $payload.Length)
      } finally {
        $writer.Dispose()
      }
    } finally {
      $output.Dispose()
    }
    $converted++
  }
  $validated++
}

Write-Host "[PASS] Waypoint headers validated." -ForegroundColor Green
Write-Host "WAYPOINT_VALIDATED=$validated"
Write-Host "WAYPOINT_CONVERTED=$converted"
