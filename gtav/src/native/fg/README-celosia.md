lsfg-deko3d runtime subset by PalindromicBreadLoaf, GPL-3.0-or-later. Based on NaGaa95/Cemu-nx 1.3.3 via LoLrD/gtav-nx v0.3.0. The version strings in version.hpp match the PC preparer. Local changes include size checks, an optional local cache reader and integration with the graphics menu.

## Frame generation

The source distribution includes no Lossless.dll, generated LSFG shaders or personal fingerprint. Use your own Lossless Scaling installation. Prepare the Performance and Quality directories from Lossless.dll on a PC using the GTA V NX v0.3.0 preparer. See https://github.com/LoLrD/gtav-nx/blob/v0.3.0/README.md#settings and https://github.com/LoLrD/gtav-nx/blob/v0.3.0/tools/lsfg_prepare.mjs.

For a personal build, place the prepared Performance and Quality directories inside .private/lsfg at the workspace root next to README.md. Optionally pin the DLL SHA-256 in .private/lsfg/source.sha256 as plain hex. Each directory must have manifest.bin and the 25 DKSH modules numbered 00 through 24.

The build script defaults to OFF. An explicit path to the prepared root also works. For tools/build.sh set the LOSSANTOS_LSFG_ROOT environment variable. For CMake set the LOSSANTOS_LSFG_ROOT cache value. OFF always builds the external-only version. Use a fresh build directory for distribution and keep private binaries, generated headers and caches out of public artifacts.

The private build reads the embedded data directly. It does not load the Windows DLL or write cache files to the SD. The external-only build checks sdmc:/config/lsfg/Cache/Deko3D/Performance and Quality. Without a cache, the game still runs and generation stays off. Enable the desired mode in Graphics, save and restart.
