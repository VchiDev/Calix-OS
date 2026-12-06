$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Build = Join-Path $Root 'build'
$Obj = Join-Path $Build 'obj'
$OutDir = Join-Path $Build 'EFI\BOOT'
$ModulesDir = Join-Path $Build 'modules'
$GeneratedDir = Join-Path $Build 'generated'
$ModuleOut = Join-Path $ModulesDir 'libmultitask.a'
$Out = Join-Path $OutDir 'BOOTX64.EFI'
$FontOut = Join-Path $GeneratedDir 'font_atlas_generated.hpp'

New-Item -ItemType Directory -Force -Path $Obj, $OutDir, $ModulesDir, $GeneratedDir | Out-Null

$FontSource = $env:CALIX_FONT_PATH
if ([string]::IsNullOrWhiteSpace($FontSource) -or !(Test-Path $FontSource)) {
    $Candidate = Join-Path $env:WINDIR 'Fonts\segoeui.ttf'
    if (Test-Path $Candidate) { $FontSource = $Candidate }
}
$PillowAvailable = $false
try { python -c 'from PIL import ImageFont' 2>$null; $PillowAvailable = ($LASTEXITCODE -eq 0) } catch { $PillowAvailable = $false }
if ($FontSource -and (Test-Path $FontSource) -and $PillowAvailable) {
    python (Join-Path $Root 'tools\generate_font.py') --font $FontSource --output $FontOut --size 18 --family 'Segoe UI'
    if ($LASTEXITCODE -ne 0) { throw 'Segoe UI atlas generation failed.' }
} else {
    Copy-Item (Join-Path $Root 'kernel\graphics\font_atlas_lato.hpp') $FontOut -Force
    Write-Host 'Using the embedded antialiased Lato fallback. Segoe UI is selected automatically when available with Pillow.' -ForegroundColor Yellow
}

$Common = @(
    '--target=x86_64-pc-windows-msvc',
    '-ffreestanding', '-fno-stack-protector', '-fno-builtin', '-mno-red-zone',
    '-fno-unwind-tables', '-fno-asynchronous-unwind-tables',
    '-DCALIX_ARCH_X86_64=1', "-I$(Join-Path $Root 'include')", "-I$GeneratedDir",
    '-O2', '-Wall', '-Wextra'
)
$CxxFlags = $Common + @('-std=c++20', '-fno-exceptions', '-fno-rtti', '-fno-threadsafe-statics', '-fno-use-cxa-atexit')

function Invoke-Compiler([string]$Compiler, [string[]]$Arguments) {
    & $Compiler @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Compiler failed with exit code $LASTEXITCODE" }
}
function Compile-C([string]$Source, [string]$Object) {
    Invoke-Compiler 'clang' ($Common + @('-c', (Join-Path $Root $Source), '-o', (Join-Path $Obj $Object)))
}
function Compile-Cxx([string]$Source, [string]$Object) {
    Invoke-Compiler 'clang++' ($CxxFlags + @('-c', (Join-Path $Root $Source), '-o', (Join-Path $Obj $Object)))
}
function Compile-Asm([string]$Source, [string]$Object) {
    Invoke-Compiler 'clang' (@('--target=x86_64-pc-windows-msvc', '-mno-red-zone', '-c', (Join-Path $Root $Source), '-o', (Join-Path $Obj $Object)))
}

Compile-C 'boot/uefi/entry.c' 'entry.obj'
Compile-C 'kernel/runtime.c' 'runtime.obj'
Compile-Cxx 'kernel/main.cpp' 'main.obj'
Compile-Cxx 'kernel/log.cpp' 'log.obj'
Compile-Cxx 'kernel/framebuffer.cpp' 'framebuffer.obj'
Compile-Cxx 'kernel/console.cpp' 'console.obj'
Compile-Cxx 'kernel/graphics/font.cpp' 'font.obj'
Compile-Cxx 'kernel/graphics/multitask.cpp' 'multitask_module.obj'
Compile-Cxx 'kernel/fs/vfs.cpp' 'vfs.obj'
Compile-Cxx 'kernel/memory/physical.cpp' 'physical.obj'
Compile-Cxx 'kernel/scheduler/scheduler.cpp' 'scheduler.obj'
Compile-Cxx 'kernel/drivers/serial.cpp' 'serial.obj'
Compile-Cxx 'kernel/drivers/registry.cpp' 'registry.obj'
Compile-Cxx 'kernel/arch/x86_64.cpp' 'x86_64.obj'
Compile-Asm 'arch/x86_64/gdt_idt.S' 'gdt_idt.obj'
Compile-Asm 'arch/x86_64/interrupts.S' 'interrupts.obj'
Compile-Asm 'arch/x86_64/context.S' 'context.obj'

$Objects = @(
    'entry.obj', 'runtime.obj', 'main.obj', 'log.obj', 'framebuffer.obj', 'console.obj',
    'font.obj', 'vfs.obj', 'physical.obj', 'scheduler.obj', 'serial.obj', 'registry.obj', 'x86_64.obj',
    'gdt_idt.obj', 'interrupts.obj', 'context.obj'
) | ForEach-Object { Join-Path $Obj $_ }
Invoke-Compiler 'lld-link' (@('/subsystem:efi_application', '/entry:efi_main', '/machine:x64', '/nodefaultlib', '/dynamicbase', '/nxcompat', '/stack:0x100000,0x100000', "/out:$Out") + $Objects)
Invoke-Compiler 'llvm-ar' @('rcs', $ModuleOut, (Join-Path $Obj 'multitask_module.obj'))

Write-Host "Calix UEFI image created: $Out" -ForegroundColor Green
Write-Host "Optional Multitask archive created: $ModuleOut" -ForegroundColor Cyan
Write-Host "Font atlas selected: $FontOut" -ForegroundColor Cyan
