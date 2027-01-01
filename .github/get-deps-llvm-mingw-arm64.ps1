# SDL has no Arm64 downloads for MinGW, so this builds the same versions as get-deps-mingw.ps1 from source.
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$llvmMingw = "llvm-mingw-20261215-ucrt-aarch64"
$sdl = "SDL2-2.32.10"
$sdlImage = "SDL2_image-2.8.8"

function Get-Archive($url, $sha256) {
    $file = Split-Path $url -Leaf
    "Downloading $url" | Write-Host
    curl.exe -sSLfO $url
    if ($LASTEXITCODE) { "Download failed" | Write-Host; exit 1 }
    if ((Get-FileHash $file).Hash -ne $sha256) { "Wrong checksum for $file" | Write-Host; exit 1 }
    # Git's tar doesn't read .zip files
    & "$env:SystemRoot\System32\tar.exe" -xf $file
    if ($LASTEXITCODE) { "Extraction failed" | Write-Host; exit 1 }
}

Get-Archive "https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/$llvmMingw.zip" "229e7ee3a76c1a8a1814691508bbd1671976262f7b63b9c260aeac3bad047bc6"
Get-Archive "https://www.libsdl.org/release/$sdl.tar.gz" "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165"
Get-Archive "https://www.libsdl.org/projects/SDL_image/release/$sdlImage.tar.gz" "2213b56fdaff2220d0e38c8e420cbe1a83c87374190cba8c70af2156097ce30a"

mv $llvmMingw llvm-mingw
$env:path = (Join-Path $pwd "llvm-mingw/bin") + ";" + $env:path
$target = Join-Path $pwd.Drive.Root "opt/local/aarch64-w64-mingw32"

function Build-Library($source, $options) {
    cmake -S $source -B "$source/build" -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=$target" $options
    if ($LASTEXITCODE) { exit 1 }
    cmake --build "$source/build" --target install
    if ($LASTEXITCODE) { exit 1 }
}

Build-Library $sdl @("-DSDL_STATIC=OFF")
# The game only loads PNG files
Build-Library $sdlImage @("-DCMAKE_PREFIX_PATH=$target", "-DSDL2IMAGE_VENDORED=OFF", "-DSDL2IMAGE_AVIF=OFF", "-DSDL2IMAGE_TIF=OFF", "-DSDL2IMAGE_WEBP=OFF")
