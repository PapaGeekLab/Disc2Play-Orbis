# Builds Disc2Play (PS4 homebrew package) on Windows.
# Needs: OpenOrbis PS4 Toolchain (C:\OpenOrbis or $env:OO_PS4_TOOLCHAIN), LLVM/clang (C:\Program Files\LLVM),
#        PCSX ReARMed source (git clone https://github.com/libretro/pcsx_rearmed, tested at commit e18c574)
#        and miniz 3.1.2 (miniz.c / miniz.h, https://github.com/richgel999/miniz).
# Usage:  .\build.ps1 -PcsxRearmed C:\src\pcsx_rearmed -Miniz C:\src\miniz
param([string]$PcsxRearmed = "$PSScriptRoot\externe\pcsx_rearmed", [string]$Miniz = "$PSScriptRoot\externe\miniz")
$ErrorActionPreference = 'Stop'
$TITLE = 'Disc2Play'; $VERSION = '01.05'; $TITLE_ID = 'PSXD00001'; $CONTENT_ID = 'IV0000-PSXD00001_00-DISC2PLAY0000000'

$here = $PSScriptRoot
$OO   = if ($env:OO_PS4_TOOLCHAIN) { $env:OO_PS4_TOOLCHAIN } else { 'C:\OpenOrbis' }
$env:OO_PS4_TOOLCHAIN = $OO
$LLVM = 'C:\Program Files\LLVM\bin'; $TOOLS = "$OO\bin\windows"
$obj = "$here\build\obj"; $root = "$here\build\pkgroot"; $out = "$here\build\out"
function Step($m) { Write-Host "`n=== $m" -ForegroundColor Cyan }
function Run($exe, [string[]]$a) { & $exe @a; if ($LASTEXITCODE -ne 0) { throw "Failed: $exe ($LASTEXITCODE)" } }

$px = (Resolve-Path $PcsxRearmed).Path; $racine = Split-Path (Split-Path $px -Parent) -Parent  # paths of this PC hidden in the program
 $mz = (Resolve-Path $Miniz).Path; $chd = "$px\deps\libchdr"
if (-not (Test-Path "$px\include\revision.h")) { Set-Content "$px\include\revision.h" '#define REV "pcsx_rearmed"' }
New-Item -ItemType Directory -Force $obj, "$root\sce_sys\about", "$root\sce_module", "$root\assets\fonts", $out | Out-Null

# PCSX ReARMed (libretro build): interpreter, "neon" software GPU (SSE), dfsound, .chd discs, USB CD drive backend
$cs = @('cdriso','cdrom','cdrom-async','cheat','database','decode_xa','mdec','misc','plugins','ppf','psxbios','psxcommon',
    'psxcounters','psxdma','psxhw','psxinterpreter','psxmem','psxevents','r3000a','sio','spu','gpu','pad','gte','gte_nf',
    'gte_divider','new_dynarec\emu_if' | ForEach-Object { "$px\libpcsxcore\$_.c" }) +
    @('dfsound\dma','dfsound\freeze','dfsound\registers','dfsound\spu','dfsound\out','dfsound\nullsnd','gpulib\gpu',
    'gpulib\vout_pl','gpulib\prim','gpulib\gpu_async','gpu_neon\psx_gpu_if','gpu_neon\psx_gpu\psx_gpu_simd' | ForEach-Object { "$px\plugins\$_.c" }) +
    @('bitstream','cdrom','chd','codec_cdfl','codec_cdlz','codec_cdzl','codec_cdzs','codec_flac','codec_huff','codec_lzma',
    'codec_zlib','codec_zstd','flac','huffman' | ForEach-Object { "$chd\src\libchdr_$_.c" }) +
    @("$chd\deps\lzma-26.02\src\LzmaDec.c", "$chd\deps\zstd-1.5.7\zstddeclib.c") +
    @('cspace','main','plugin','libretro' | ForEach-Object { "$px\frontend\$_.c" }) +
    @("$here\frontend\psx-cdrom-ps4.c", "$mz\miniz.c")
$incs = @("$px\include","$chd\include","$chd\deps\lzma-26.02\include","$px\deps\libretro-common\include","$px\frontend","$px\libpcsxcore",$mz) | ForEach-Object { "-I$_" }
$defs = @('-DHAVE_LIBRETRO','-DNO_FRONTEND','-DDRC_DISABLE','-DGPU_NEON','-DBUILTIN_GPU=neon','-DSIMD_BUILD','-DNEON_BUILD',
    '-DTEXTURE_CACHE_4BPP','-DTEXTURE_CACHE_8BPP','-O3','-march=btver2','-DHAVE_CHD','-DUSE_MINIZ','-DUSE_ASYNC_CDROM','-DHAVE_CDROM',
    '-DUSE_ASYNC_GPU','-DUSE_ASYNC_SPU','-DP_HAVE_MMAP=1','-DP_HAVE_POSIX_MEMALIGN=1','-DDISABLE_MEM_LUTS=0','-DNDEBUG',
    '-fno-strict-aliasing','-ffast-math','-include',"$here\frontend\compat\stat_ps4.h")
Step "Emulator core ($($cs.Count) files)"
$objs = @()
foreach ($s in $cs) {
    $o = Join-Path $obj (($s.Substring($px.Length) -replace '[\\/:]','_') + '.o')
    if (-not (Test-Path $o)) {
        Run "$LLVM\clang.exe" (@("-ffile-prefix-map=$racine=src",'--target=x86_64-pc-freebsd12-elf','-fPIC','-funwind-tables','-O2','-w',"-I$OO\include") + $incs + $defs + @('-c',$s,'-o',$o))
    }
    $objs += $o
}
Step 'Frontend (home screen + emulator loop)'
$fo = "$obj\frontend.o"
Run "$LLVM\clang++.exe" (@("-ffile-prefix-map=$racine=src",'--target=x86_64-pc-freebsd12-elf','-fPIC','-funwind-tables','-O2',"-I$OO\include","-I$OO\include\c++\v1") + $incs +
    @('-DCONSOLE_PSX','-DPS1_DISQUE','-c',"$here\frontend\frontend.cpp",'-o',$fo))
$rsp = "$obj\objects.rsp"
[System.IO.File]::WriteAllLines($rsp, ($objs | ForEach-Object { '"' + ($_ -replace '\\','/') + '"' }))
$LIBS = '-lc','-lkernel','-lc++','-lSceVideoOut','-lSceSysmodule','-lSceFreeType','-lScePad','-lSceUserService','-lSceSystemService','-lSceAudioOut'
Run "$LLVM\ld.lld.exe" (@('-m','elf_x86_64','-pie','--script',"$OO\link.x",'--eh-frame-hdr','-o',"$obj\disc2play.elf","-L$OO\lib") + $LIBS + @("$OO\lib\crt1.o",$fo,"@$rsp"))
Push-Location $obj
try { Run "$TOOLS\create-fself.exe" @('-in','disc2play.elf','--out','disc2play.oelf','--eboot',"$root\eboot.bin",'--paid','0x3800000000000011') } finally { Pop-Location }

Step 'Package'
Copy-Item "$here\sce_sys\icon0.png", "$here\sce_sys\pic1.png" "$root\sce_sys\"
Copy-Item "$OO\samples\hello_world\sce_sys\about\right.sprx" "$root\sce_sys\about\"
Copy-Item "$OO\samples\hello_world\sce_module\*.prx" "$root\sce_module\"
Copy-Item "$here\assets\fonts\*" "$root\assets\fonts\"
Push-Location $root
try {
    Remove-Item sce_sys/param.sfo -ErrorAction SilentlyContinue
    Run "$TOOLS\PkgTool.Core.exe" @('sfo_new','sce_sys/param.sfo')
    foreach ($e in @(@('APP_TYPE','Integer','4','1'), @('APP_VER','Utf8','8',$VERSION), @('ATTRIBUTE','Integer','4','0'),
            @('CATEGORY','Utf8','4','gd'), @('CONTENT_ID','Utf8','48',$CONTENT_ID), @('DOWNLOAD_DATA_SIZE','Integer','4','0'),
            @('SYSTEM_VER','Integer','4','0'), @('TITLE','Utf8','128',$TITLE), @('TITLE_ID','Utf8','12',$TITLE_ID), @('VERSION','Utf8','8',$VERSION))) {
        Run "$TOOLS\PkgTool.Core.exe" @('sfo_setentry','sce_sys/param.sfo',$e[0],'--type',$e[1],'--maxsize',$e[2],'--value',$e[3])
    }
    $files = Get-ChildItem -Recurse -File . | Where-Object { $_.Name -ne 'pkg.gp4' } |
        ForEach-Object { $_.FullName.Substring((Get-Location).Path.Length + 1).Replace('\','/') } | Sort-Object
    Run "$TOOLS\create-gp4.exe" @('-out','pkg.gp4',"--content-id=$CONTENT_ID",'--files',($files -join ' '))
    Run "$TOOLS\PkgTool.Core.exe" @('pkg_build','pkg.gp4',$out)
} finally { Pop-Location }
$pkg = Get-ChildItem "$out\*.pkg" | Where-Object { $_.Name -like 'IV0000*' } | Select-Object -First 1
Copy-Item $pkg.FullName "$out\Disc2Play-v$VERSION.pkg" -Force
Write-Host "`nPackage ready: $out\Disc2Play-v$VERSION.pkg" -ForegroundColor Green
