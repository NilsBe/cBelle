@echo off
rem Builds cbelle from its source with another C compiler on Windows, then lets it translate itself until the bytes
rem stay the same. It ends with "OK" and exit code 0, or stops at the first step that fails.
rem
rem   bootstrap\bootstrap [compiler]    a C compiler with the options of gcc: gcc (MinGW), clang (as x86_64-w64-mingw32-clang),
rem                             tcc ... (default: gcc)
rem
rem A  the C compiler builds cbelle.c with bootstrap\boot.c (the nine functions of kernel32.dll over the C library): cbelle_a.exe
rem B  cbelle_a translates cbelle.c (for Windows x86): it must be the delivered bin\cbelle.exe and its map
rem C  that cbelle translates itself: the same bytes again; it stays as bootstrap\cbelle_new.exe
setlocal
cd /d "%~dp0.."
set CC=%~1
if "%CC%"=="" set CC=gcc
set T=%TEMP%\cbelle_bootstrap
if exist "%T%" rmdir /s /q "%T%"
mkdir "%T%" || exit /b 1

echo A. %CC% builds cbelle.c with bootstrap\boot.c
"%CC%" -funsigned-char -fwrapv -Dmain=cbelle_main -c cbelle.c -o "%T%\cbelle.o" || goto failed
"%CC%" -c bootstrap\boot.c -o "%T%\boot.o" || goto failed
"%CC%" -o "%T%\cbelle_a.exe" "%T%\cbelle.o" "%T%\boot.o" || goto failed

echo B. cbelle_a translates cbelle.c: the delivered cbelle.exe and cbelle.map
"%T%\cbelle_a.exe" cbelle.c "%T%\b.exe" --map "%T%\b.map" || goto failed
fc /b bin\cbelle.exe "%T%\b.exe" > nul || (echo   not the delivered cbelle.exe & goto failed)
fc /b bin\cbelle.map "%T%\b.map" > nul || (echo   not the delivered cbelle.map & goto failed)

echo C. that cbelle translates itself: the same bytes
"%T%\b.exe" cbelle.c "%T%\c.exe" --map "%T%\c.map" || goto failed
fc /b "%T%\b.exe" "%T%\c.exe" > nul || goto failed
copy /y "%T%\b.exe" bootstrap\cbelle_new.exe > nul
rmdir /s /q "%T%"
echo OK: bootstrap\cbelle_new.exe is cbelle, built from the source with %CC%
exit /b 0

:failed
echo FAILED (the files are in %T%)
exit /b 1
