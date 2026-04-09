$ErrorActionPreference = "Stop"

$Sources = @(
    "src/main.c",
    "src/app.c",
    "src/grid.c",
    "src/algorithms.c",
    "src/input.c",
    "src/render.c",
    "src/timer.c"
)

$Gcc = "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\gcc.exe"
$Output = "snake.exe"
$RaylibDir = "C:\raylib\src"

Write-Host "Compilation de Snake..."

if (!(Test-Path $Gcc)) {
    throw "Compilateur introuvable: $Gcc"
}

$Args = @(
    "-std=c11",
    "-O2",
    "-Wall",
    "-Wextra"
) + $Sources + @(
    "-o", $Output,
    "-I$RaylibDir",
    "-L$RaylibDir",
    "-lraylib",
    "-lopengl32",
    "-lgdi32",
    "-lwinmm"
)

& $Gcc @Args

if ($LASTEXITCODE -ne 0) {
    throw "Echec de la compilation."
}

Write-Host "Build OK : $Output"
