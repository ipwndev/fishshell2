@echo off
rem FishShell2 clean rebuild: removes old objects first, then builds. Output in build.log
setlocal
set MSYSTEM=MSYS
set CHERE_INVOKING=1
cd /d "%~dp0"
"C:\devkitPro\msys2\usr\bin\bash.exe" -lc "make -f fs.mk clean > build.log 2>&1; make -f fs.mk -k -j4 >> build.log 2>&1; echo \"MAKE EXIT CODE: $?\" >> build.log"
