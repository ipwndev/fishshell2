@echo off
rem FishShell2 build helper: runs make in devkitPro's MSYS2 shell and writes build.log
setlocal
set MSYSTEM=MSYS
set CHERE_INVOKING=1
cd /d "%~dp0"
"C:\devkitPro\msys2\usr\bin\bash.exe" -lc "make -f fs.mk -k -j4 > build.log 2>&1; echo \"MAKE EXIT CODE: $?\" >> build.log"
