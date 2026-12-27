param(
    [string]$Compiler = 'g++.exe',
    [string]$OutputPath = ''
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($OutputPath)) {
    $OutputPath = Join-Path $root 'build\quiz.exe'
}
else {
    $OutputPath = [IO.Path]::GetFullPath($OutputPath)
}
[void](New-Item `
    -ItemType Directory `
    -Path (Split-Path $OutputPath -Parent) `
    -Force)
$code = Join-Path $root 'codigo'
$include = Join-Path $root 'include'
$src = Join-Path $root 'src'
$units = @(
    Get-ChildItem `
        -LiteralPath @($code, $src) `
        -Recurse `
        -Filter '*.cpp' `
        -File
)
if ($units.Count -ne 19) {
    throw "Numero inesperado de unidades: $($units.Count)"
}
$compilerArgs = @(
    '-std=c++17',
    '-O2',
    '-Wall',
    '-Wextra',
    '-Werror',
    '-finput-charset=UTF-8',
    '-fexec-charset=UTF-8',
    '-static',
    '-pthread',
    ('-I' + $include),
    ('-I' + $code)
)
foreach ($unit in $units) {
    $compilerArgs += $unit.FullName
    Write-Host "Unidade: $($unit.Name)"
}
$compilerArgs += '-o'
$compilerArgs += $OutputPath
$compilerArgs += '-luser32'
Push-Location $root
try {
    & $Compiler @compilerArgs
    $buildCode = $LASTEXITCODE
    if ($buildCode -ne 0) {
        throw "Compilacao falhou: $buildCode"
    }
    if (-not (Test-Path -LiteralPath $OutputPath)) {
        throw 'Executavel nao encontrado'
    }
    Write-Host 'Compilacao concluida com sucesso.'
    Write-Host "Executavel: $OutputPath"
}
finally {
    Pop-Location
}