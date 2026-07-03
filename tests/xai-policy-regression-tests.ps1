$ErrorActionPreference = "Stop"
$failures = [Collections.Generic.List[string]]::new()

function Assert-True([bool]$condition, [string]$label) {
  if (-not $condition) {
    $failures.Add($label)
  }
}

function Test-RoleAllows(
  [int]$id,
  [int]$role,
  [int]$required,
  [bool]$connected,
  [bool]$bot
) {
  if ($required -lt 0 -or $required -gt 4) {
    return $false
  }
  if ($role -eq 5) {
    return $id -eq 0
  }
  return $id -gt 0 -and $id -le 32 -and $connected -and -not $bot `
    -and $role -ge $required -and $role -le 4
}

Assert-True (-not (Test-RoleAllows 1 1 3 $true $false)) "registered user gained admin"
Assert-True (-not (Test-RoleAllows 1 2 4 $true $false)) "moderator gained owner"
Assert-True (Test-RoleAllows 1 3 3 $true $false) "admin denied admin"
Assert-True (Test-RoleAllows 1 4 4 $true $false) "owner denied owner"
Assert-True (Test-RoleAllows 0 5 4 $false $false) "server console denied owner"
Assert-True (-not (Test-RoleAllows 2 4 3 $true $true)) "fake client inherited owner"
Assert-True (-not (Test-RoleAllows 2 6 3 $true $true)) "bot gained human admin"
Assert-True (-not (Test-RoleAllows 2 7 3 $true $true)) "bot admin gained human admin"
Assert-True (-not (Test-RoleAllows 2 8 3 $true $false)) "debug role gained human admin"

function Test-DirectAddress([string]$message) {
  $normalized = $message.Trim().ToLowerInvariant()
  $prefixes = @(
    "hey asistan", "asistan", "hey xai", "xai asistan",
    "@xai", "@asistan", "groq"
  )
  foreach ($prefix in $prefixes) {
    if (-not $normalized.StartsWith($prefix)) {
      continue
    }
    if ($normalized.Length -eq $prefix.Length) {
      return $true
    }
    if (" :!,?-".Contains($normalized[$prefix.Length])) {
      return $true
    }
  }
  return $false
}

@(
  "hey asistan nasilsin", "asistan", "hey xai: yardim",
  "xai asistan, bakar misin", "@xai soru", "@asistan!", "groq?"
) | ForEach-Object {
  Assert-True (Test-DirectAddress $_) "direct assistant address rejected: $_"
}

@(
  "normal sohbet", "bugun asistanlik zor", "xai menu",
  "groqcu geldi", "merhaba @xai"
) | ForEach-Object {
  Assert-True (-not (Test-DirectAddress $_)) "normal chat triggered assistant: $_"
}

function Test-SafeAssetPath([string]$path) {
  if (-not $path -or $path[0] -in @("/", "\") -or $path.Contains("..") `
      -or $path.Contains(":")) {
    return $false
  }
  if ($path -notmatch "^(models|sprites|sounds|textures)/") {
    return $false
  }
  return $path -match "^[A-Za-z0-9/_\-.]+$"
}

Assert-True (Test-SafeAssetPath "models/hats/example.mdl") "safe asset rejected"
@(
  "../secret", "C:/secret", "/absolute", "models/../../secret",
  "configs/server.cfg", "models/hats/bad`nname.mdl"
) | ForEach-Object {
  Assert-True (-not (Test-SafeAssetPath $_)) "unsafe asset accepted: $_"
}

if ($failures.Count) {
  $failures | ForEach-Object { Write-Host "[FAIL] $_" -ForegroundColor Red }
  exit 1
}

Write-Host "[PASS] XAI-System authority, assistant, and path policy tests passed." -ForegroundColor Green
