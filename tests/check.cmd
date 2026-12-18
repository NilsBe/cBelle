@echo off
rem The check of cbelle on Windows, the counterpart of check.sh: fixed point and test program with the delivered
rem cbelle.exe; no other compiler is needed. It ends with "OK" and exit code 0, or stops at the first step that fails.
rem
rem   check            the checks with cbelle.exe
rem   set CC=...       also stage A: that C compiler (gcc or clang for Windows, as x86_64-w64-mingw32-clang.exe)
rem                    builds cbelle.c with boot.c, and its result must be the delivered cbelle.exe
setlocal
cd /d "%~dp0.."
set T=%TEMP%\cbelle_check
if exist "%T%" rmdir /s /q "%T%"
mkdir "%T%" || exit /b 1
rem the examples hello, args, runs and window.c: those of Asmonite (..\examples) inside its repository, else those
rem of this one
set EXC=..\examples\common
set EXW=..\examples\windows_intel
if not exist ..\examples\common\hello.c set EXC=examples\common
if not exist ..\examples\windows_intel\window.c set EXW=examples\windows

echo 1. the delivered cbelle.exe translates cbelle.c (stage C), the result translates it again (stage D); the delivered cbelle for Linux x64 and macOS is the one of this source too
bin\cbelle.exe cbelle.c "%T%\c.exe" --map "%T%\c.map" || goto failed
"%T%\c.exe" cbelle.c "%T%\d.exe" || goto failed
fc /b bin\cbelle.exe "%T%\c.exe" > nul || goto failed
fc /b bin\cbelle.exe "%T%\d.exe" > nul || goto failed
fc /b bin\cbelle.map "%T%\c.map" > nul || goto failed
rem the delivered cbelle for Linux x64 (an ELF, the starting point on Linux) and its map: the ones of this source too
"%T%\c.exe" cbelle.c "%T%\cbelle_l6" --target linux-x64 --map "%T%\cbelle_l6.map" || goto failed
fc /b bin\cbelle-linux-x64 "%T%\cbelle_l6" > nul || (echo bin\cbelle-linux-x64 is not the one of cbelle.c & goto failed)
fc /b bin\cbelle-linux-x64.map "%T%\cbelle_l6.map" > nul || (echo bin\cbelle-linux-x64.map is not the one of cbelle.c & goto failed)
rem the delivered cbelle for macOS (Mach-O; the one for Apple Silicon unsigned: codesign -s - after the clone)
for %%t in (macos-x64 macos-arm64) do (
    "%T%\c.exe" cbelle.c "%T%\cbelle_%%t" --target %%t || goto failed
    fc /b bin\cbelle-%%t "%T%\cbelle_%%t" > nul || (echo bin\cbelle-%%t is not the one of cbelle.c & goto failed)
)

echo 2. test.c: 161 lines, the last one "done", exit code 42
"%T%\c.exe" tests\test.c "%T%\test.exe" || goto failed
"%T%\test.exe" > "%T%\test.out"
if not "%ERRORLEVEL%"=="42" (echo exit code %ERRORLEVEL%, 42 wanted & goto failed)
rem (the lines counted by PowerShell: from a Unix shell, find on the PATH may be another program)
powershell -NoProfile -Command "$l = @(Get-Content '%T%\test.out'); if ($l.Count -ne 161 -or $l[-1] -ne 'done') { Write-Host $l.Count 'lines, the last one' $l[-1]; exit 1 }" || goto failed
echo 2b. .vscode\run.cmd (the task of VS Code): test.c into out\test.exe and run there, the same output, exit code 42
call .vscode\run.cmd tests\test.c > "%T%\run.out"
if not "%ERRORLEVEL%"=="42" (echo run.cmd: exit code %ERRORLEVEL%, 42 wanted & goto failed)
del out\test.exe
rmdir out 2> nul
fc /b "%T%\test.out" "%T%\run.out" > nul || (echo run.cmd: not the output of test.c & goto failed)

echo 3. usage errors (no argument, an unknown --target), --help, --version and a compile error
bin\cbelle.exe --help > nul
if not "%ERRORLEVEL%"=="0" (echo --help: exit code %ERRORLEVEL%, 0 wanted & goto failed)
bin\cbelle.exe --version | findstr /r /c:"^cBelle [0-9][0-9]*\.[0-9][0-9]*\.[0-9]" > nul || (echo --version: not "cBelle x.y.z" & goto failed)
bin\cbelle.exe > nul
if not "%ERRORLEVEL%"=="2" (echo no argument: exit code %ERRORLEVEL%, 2 wanted & goto failed)
bin\cbelle.exe tests\test.c --target esp99 > nul
if not "%ERRORLEVEL%"=="2" (echo --target esp99: exit code %ERRORLEVEL%, 2 wanted & goto failed)
> "%T%\err.c" echo int main() { return y; }
bin\cbelle.exe "%T%\err.c" "%T%\err.exe" > nul
if not "%ERRORLEVEL%"=="1" (echo an error: exit code %ERRORLEVEL%, 1 wanted & goto failed)
if exist "%T%\err.exe" (echo an error, and still an exe & goto failed)

echo 4. the error cases in errors\: each wrong program gets its message
powershell -NoProfile -ExecutionPolicy Bypass -File tests\errors\run.ps1 bin\cbelle.exe || goto failed

echo 5. imports.c: functions of msvcrt.dll (cdecl, ...), user32.dll and kernel32.dll; its output is imports.out
bin\cbelle.exe tests\imports.c "%T%\imports.exe" || goto failed
"%T%\imports.exe" > "%T%\imports.txt"
if not "%ERRORLEVEL%"=="4" (echo imports.exe: exit code %ERRORLEVEL%, 4 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\imports.txt') @(Get-Content 'tests\imports.out')) { exit 1 }" || (echo the output is not imports.out & goto failed)

echo 5b. callback.c: __stdcall functions that Windows calls, output callback.out; window.c: subsystem windows
bin\cbelle.exe tests\callback.c "%T%\callback.exe" || goto failed
"%T%\callback.exe" > "%T%\callback.txt"
if not "%ERRORLEVEL%"=="42" (echo callback.exe: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\callback.txt') @(Get-Content 'tests\callback.out')) { exit 1 }" || (echo the output is not callback.out & goto failed)
bin\cbelle.exe %EXW%\window.c "%T%\window.exe" || goto failed
powershell -NoProfile -Command "if ([IO.File]::ReadAllBytes('%T%\window.exe')[0xDC] -ne 2) { exit 1 }" || (echo window.exe: not subsystem 2 & goto failed)
echo 5b2. windows_test.c: ^<windows.h^> with WinMain, an invisible window, its messages up to WM_QUIT; output windows_test.out (x86 here, x64 in 13, arm and arm64 translated)
bin\cbelle.exe tests\windows_test.c "%T%\windows_test.exe" -I lib\windows -I lib || goto failed
"%T%\windows_test.exe" > "%T%\windows_test.txt" || (echo windows_test.exe: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\windows_test.txt') @(Get-Content 'tests\windows_test.out')) { exit 1 }" || (echo the output is not windows_test.out & goto failed)
echo 5b3. resource_test.c: #pragma resource icon and manifest (a fourth section .rsrc); the program finds its icon, both sizes, the manifest and comctl32 6; output resource_test.out (x86 here, x64 in 13, arm and arm64 translated; a DLL with resources in 5c)
bin\cbelle.exe tests\resource_test.c "%T%\resource_test.exe" -I lib\windows -I lib || goto failed
"%T%\resource_test.exe" > "%T%\resource_test.txt" || (echo resource_test.exe: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\resource_test.txt') @(Get-Content 'tests\resource_test.out')) { exit 1 }" || (echo the output is not resource_test.out & goto failed)

echo 5c. DLLs (x86 and x64; arm and arm64 translated): dll_test.c and dll_other.c (#pragma dll, #pragma export) translate into DLLs at the same base, dll_use.c calls both (Windows moves the second one), exit code 7, output dll_use.out; the example examples\dll
bin\cbelle.exe tests\dll_test.c "%T%\dll_test.dll" || goto failed
bin\cbelle.exe tests\dll_other.c "%T%\dll_other.dll" || goto failed
bin\cbelle.exe tests\dll_use.c "%T%\dll_use.exe" || goto failed
powershell -NoProfile -Command "$b = [IO.File]::ReadAllBytes('%T%\dll_test.dll'); if ($b[0x96] -ne 2 -or $b[0x97] -ne 0x21) { exit 1 }" || (echo dll_test.dll: not marked as a DLL & goto failed)
"%T%\dll_use.exe" > "%T%\dll_use.txt"
if not "%ERRORLEVEL%"=="7" (echo dll_use.exe: exit code %ERRORLEVEL%, 7 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\dll_use.txt') @(Get-Content 'tests\dll_use.out')) { exit 1 }" || (echo the output is not dll_use.out & goto failed)
rem the example examples\dll: textlib.dll called by usetext.c and, where Delphi 7 is (Asmonite's tools\find_dcc.bat), by usetext.dpr
bin\cbelle.exe examples\dll\textlib.c "%T%\textlib.dll" -I lib || goto failed
bin\cbelle.exe examples\dll\usetext.c "%T%\usetext.exe" -I lib || goto failed
"%T%\usetext.exe" > "%T%\usetext.txt" || (echo usetext.exe: exit code %ERRORLEVEL% & goto failed)
powershell -NoProfile -Command "$w = (Select-String -Path 'examples\dll\usetext.c' -Pattern '^// expect-output: (.*)$').Matches | ForEach-Object { $_.Groups[1].Value }; if (Compare-Object @(Get-Content '%T%\usetext.txt') @($w)) { exit 1 }" || (echo usetext.exe: not its expect-output lines & goto failed)
set DCC_FROM=
if exist ..\tools\find_dcc.bat call ..\tools\find_dcc.bat
if "%DCC_FROM%"=="" (echo   no Delphi 7: usetext.dpr left out & goto no_delphi_dll)
if not exist "%DCC_FROM%\bin\dcc32.exe" (echo   no Delphi 7: usetext.dpr left out & goto no_delphi_dll)
if not exist "%T%\delphi" mkdir "%T%\delphi"
copy /y examples\dll\usetext.dpr "%T%\delphi\usetext.dpr" > nul
copy /y "%T%\textlib.dll" "%T%\delphi" > nul
pushd "%T%\delphi"
%DCC% -Q usetext.dpr > usetext.log || (popd & echo usetext.dpr: Delphi 7 does not translate it & goto failed)
.\usetext.exe > usetext.txt || (popd & echo usetext.exe of Delphi: exit code %ERRORLEVEL% & goto failed)
popd
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\delphi\usetext.txt') @((Get-Content '%T%\usetext.txt') -replace 'usetext.c', 'Delphi')) { exit 1 }" || (echo usetext.dpr: not the output of usetext.c & goto failed)
:no_delphi_dll
rem the same for windows-x64 in a folder of its own (DLL marked 0x2002, base 0x10000000; the second one moved too)
if not exist "%T%\x64dll" mkdir "%T%\x64dll"
bin\cbelle.exe tests\dll_test.c "%T%\x64dll\dll_test.dll" --target windows-x64 || goto failed
bin\cbelle.exe tests\dll_other.c "%T%\x64dll\dll_other.dll" --target windows-x64 || goto failed
bin\cbelle.exe tests\dll_use.c "%T%\x64dll\dll_use.exe" --target windows-x64 || goto failed
powershell -NoProfile -Command "$b = [IO.File]::ReadAllBytes('%T%\x64dll\dll_test.dll'); if ($b[0x96] -ne 2 -or $b[0x97] -ne 0x20 -or [BitConverter]::ToUInt64($b, 0xB0) -ne 0x10000000) { exit 1 }" || (echo x64 dll_test.dll: not marked as a DLL at 0x10000000 & goto failed)
"%T%\x64dll\dll_use.exe" > "%T%\x64dll\dll_use.txt"
if not "%ERRORLEVEL%"=="7" (echo x64 dll_use.exe: exit code %ERRORLEVEL%, 7 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\x64dll\dll_use.txt') @(Get-Content 'tests\dll_use.out')) { exit 1 }" || (echo x64: the output is not dll_use.out & goto failed)
bin\cbelle.exe examples\dll\textlib.c "%T%\x64dll\textlib.dll" --target windows-x64 -I lib || goto failed
bin\cbelle.exe examples\dll\usetext.c "%T%\x64dll\usetext.exe" --target windows-x64 -I lib || goto failed
"%T%\x64dll\usetext.exe" > "%T%\x64dll\usetext.txt" || (echo x64 usetext.exe: exit code %ERRORLEVEL% & goto failed)
fc /b "%T%\usetext.txt" "%T%\x64dll\usetext.txt" > nul || (echo x64 usetext.exe: not the output of x86 & goto failed)
rem windows-arm64 and windows-arm: translated, a DLL at 0x180000000 with dynamic base (arm64) or 0x10000000 (arm) (winarm_check.py runs them on an ARM computer)
if not exist "%T%\a64dll" mkdir "%T%\a64dll"
bin\cbelle.exe tests\dll_test.c "%T%\a64dll\dll_test.dll" --target windows-arm64 || goto failed
bin\cbelle.exe tests\dll_use.c "%T%\a64dll\dll_use.exe" --target windows-arm64 || goto failed
bin\cbelle.exe examples\dll\textlib.c "%T%\a64dll\textlib.dll" --target windows-arm64 -I lib || goto failed
powershell -NoProfile -Command "$b = [IO.File]::ReadAllBytes('%T%\a64dll\dll_test.dll'); if ($b[0x84] -ne 0x64 -or $b[0x85] -ne 0xAA -or $b[0x96] -ne 2 -or $b[0x97] -ne 0x20 -or [BitConverter]::ToUInt64($b, 0xB0) -ne 0x180000000 -or $b[0xDE] -ne 0x40) { exit 1 }" || (echo arm64 dll_test.dll: not an ARM64 DLL at 0x180000000 with dynamic base & goto failed)
rem windows-arm: the same, an ARMNT DLL with base relocations and its entry in Thumb (bit 0)
if not exist "%T%\armdll" mkdir "%T%\armdll"
bin\cbelle.exe tests\dll_test.c "%T%\armdll\dll_test.dll" --target windows-arm || goto failed
bin\cbelle.exe tests\dll_use.c "%T%\armdll\dll_use.exe" --target windows-arm || goto failed
bin\cbelle.exe examples\dll\textlib.c "%T%\armdll\textlib.dll" --target windows-arm -I lib || goto failed
powershell -NoProfile -Command "$b = [IO.File]::ReadAllBytes('%T%\armdll\dll_test.dll'); if ($b[0x84] -ne 0xC4 -or $b[0x85] -ne 1 -or $b[0x96] -ne 2 -or $b[0x97] -ne 0x21 -or [BitConverter]::ToUInt32($b, 0xB4) -ne 0x10000000 -or [BitConverter]::ToUInt32($b, 0xA8) -ne 0x1001 -or [BitConverter]::ToUInt32($b, 0x124) -eq 0) { exit 1 }" || (echo arm dll_test.dll: not an ARMNT DLL at 0x10000000 with relocations & goto failed)

echo 6. includes.c: #include next to the file, nested and through -I; the map names the files
bin\cbelle.exe tests\includes.c "%T%\includes.exe" --map "%T%\includes.map" -I tests\inc\lib || goto failed
"%T%\includes.exe" > "%T%\includes.txt"
powershell -NoProfile -Command "if ((Get-Content '%T%\includes.txt') -ne '42 15 7') { exit 1 }" || (echo includes.exe: not 42 15 7 & goto failed)
"%SystemRoot%\System32\findstr.exe" /b /c:"file 3 " "%T%\includes.map" > nul || (echo the map names no file 3 & goto failed)
"%SystemRoot%\System32\findstr.exe" /b /c:"in 3" "%T%\includes.map" > nul || (echo the map has no in 3 & goto failed)

echo 7. console_test.c: the functions of lib\console.c (in %T%: it writes a file); its output is console_test.out
bin\cbelle.exe tests\console_test.c "%T%\console_test.exe" -I lib || goto failed
pushd "%T%"
> console_test.txt .\console_test.exe one two
set RC=%ERRORLEVEL%
popd
if not "%RC%"=="3" (echo console_test.exe: exit code %RC%, 3 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\console_test.txt') @(Get-Content 'tests\console_test.out')) { exit 1 }" || (echo the output is not console_test.out & goto failed)

echo 7c. file_test.c: FILE of ^<stdio.h^> (lib\stdio.c), each in a folder of its own in %T% (it writes files): windows-x86, windows-x64, windows-arm64 (a64_emu.py) and wasm32-wasi (Node) give file_test.out; windows-arm, linux-x86, -x64, -arm, -arm64, macos-x64 and -arm64 translate (check.sh and check_macos.sh run them)
for %%t in (windows-x86 windows-x64 windows-arm64 windows-arm) do (
    if not exist "%T%\ft_%%t" mkdir "%T%\ft_%%t"
    bin\cbelle.exe tests\file_test.c "%T%\ft_%%t\file_test.exe" --target %%t -I lib\windows -I lib || goto failed
)
for %%t in (linux-x86 linux-x64 linux-arm linux-arm64) do (
    bin\cbelle.exe tests\file_test.c "%T%\file_test_%%t" --target %%t -I lib\linux -I lib || goto failed
)
for %%t in (macos-x64 macos-arm64) do (
    bin\cbelle.exe tests\file_test.c "%T%\file_test_%%t" --target %%t -I lib\macos -I lib || goto failed
)
if not exist "%T%\ft_wasm" mkdir "%T%\ft_wasm"
bin\cbelle.exe tests\file_test.c "%T%\ft_wasm\file_test.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
set RUN=%CD%\tests\wasm_run.mjs
set EMU=%CD%\tools\a64_emu.py
pushd "%T%\ft_windows-x86"
.\file_test.exe > ..\file_test_x86.txt 2> nul
set RC=%ERRORLEVEL%
cd ..\ft_windows-x64
.\file_test.exe > ..\file_test_x64.txt 2> nul
set /a RC=RC+%ERRORLEVEL%
cd ..\ft_windows-arm64
python "%EMU%" file_test.exe > ..\file_test_arm64.txt 2> nul
set /a RC=RC+%ERRORLEVEL%
cd ..\ft_wasm
node "%RUN%" file_test.wasm > ..\file_test_wasm.txt 2> nul
set /a RC=RC+%ERRORLEVEL%
popd
if not "%RC%"=="0" (echo file_test: an exit code not 0 & goto failed)
for %%n in (x86 x64 arm64 wasm) do (
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\file_test_%%n.txt') @(Get-Content 'tests\file_test.out')) { exit 1 }" || (echo file_test for %%n: not file_test.out & goto failed)
)

echo 7d. libc_test.c: the functions of the library tcc needs (string, strtol, errno, unistd, fcntl, time, sys\timeb), each in a folder of its own in %T% (it writes a file): windows-x86, windows-x64, windows-arm64 (a64_emu.py) and wasm32-wasi (Node) give libc_test.out; windows-arm, linux-x86, -x64, -arm, -arm64, macos-x64 and -arm64 translate (check.sh and check_macos.sh run them)
for %%t in (windows-x86 windows-x64 windows-arm64 windows-arm) do (
    if not exist "%T%\lt_%%t" mkdir "%T%\lt_%%t"
    bin\cbelle.exe tests\libc_test.c "%T%\lt_%%t\libc_test.exe" --target %%t -I lib\windows -I lib || goto failed
)
for %%t in (linux-x86 linux-x64 linux-arm linux-arm64) do (
    bin\cbelle.exe tests\libc_test.c "%T%\libc_test_%%t" --target %%t -I lib\linux -I lib || goto failed
)
for %%t in (macos-x64 macos-arm64) do (
    bin\cbelle.exe tests\libc_test.c "%T%\libc_test_%%t" --target %%t -I lib\macos -I lib || goto failed
)
if not exist "%T%\lt_wasm" mkdir "%T%\lt_wasm"
bin\cbelle.exe tests\libc_test.c "%T%\lt_wasm\libc_test.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
pushd "%T%\lt_windows-x86"
.\libc_test.exe > ..\libc_test_x86.txt 2> nul
set RC=%ERRORLEVEL%
cd ..\lt_windows-x64
.\libc_test.exe > ..\libc_test_x64.txt 2> nul
set /a RC=RC+%ERRORLEVEL%
cd ..\lt_windows-arm64
python "%EMU%" libc_test.exe > ..\libc_test_arm64.txt 2> nul
set /a RC=RC+%ERRORLEVEL%
cd ..\lt_wasm
node "%RUN%" libc_test.wasm > ..\libc_test_wasm.txt 2> nul
set /a RC=RC+%ERRORLEVEL%
popd
if not "%RC%"=="0" (echo libc_test: an exit code not 0 & goto failed)
for %%n in (x86 x64 arm64 wasm) do (
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\libc_test_%%n.txt') @(Get-Content 'tests\libc_test.out')) { exit 1 }" || (echo libc_test for %%n: not libc_test.out & goto failed)
)

echo 7b. malloc_test.c: malloc, calloc, realloc and free of lib\windows\malloc.c (msvcrt.dll) for windows-x86 and windows-x64; for Linux and macOS translated (check.sh and check_macos.sh run them)
bin\cbelle.exe tests\malloc_test.c "%T%\malloc_test.exe" -I lib\windows -I lib || goto failed
"%T%\malloc_test.exe" > "%T%\malloc_test.txt" || (echo malloc_test.exe: exit code not 0 & goto failed)
"%SystemRoot%\System32\findstr.exe" /b /c:"malloc: 6 of 6 ok" "%T%\malloc_test.txt" > nul || (echo malloc_test.exe: not "malloc: 6 of 6 ok" & goto failed)
bin\cbelle.exe tests\malloc_test.c "%T%\malloc_test64.exe" --target windows-x64 -I lib\windows -I lib || goto failed
"%T%\malloc_test64.exe" > "%T%\malloc_test64.txt" || (echo malloc_test64.exe: exit code not 0 & goto failed)
"%SystemRoot%\System32\findstr.exe" /b /c:"malloc: 6 of 6 ok" "%T%\malloc_test64.txt" > nul || (echo malloc_test64.exe: not "malloc: 6 of 6 ok" & goto failed)
for %%t in (linux-x86 linux-x64 linux-arm linux-arm64) do (
    bin\cbelle.exe tests\malloc_test.c "%T%\malloc_test_%%t" --target %%t -I lib\linux -I lib || goto failed
)
for %%t in (macos-x64 macos-arm64) do (
    bin\cbelle.exe tests\malloc_test.c "%T%\malloc_test_%%t" --target %%t -I lib\macos -I lib || goto failed
)

echo 8. unsigned.c: unsigned * and unsigned arrays, a pointer with an address; its output is unsigned.out
bin\cbelle.exe tests\unsigned.c "%T%\unsigned.exe" || goto failed
"%T%\unsigned.exe" > "%T%\unsigned.txt" || (echo unsigned.exe: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\unsigned.txt') @(Get-Content 'tests\unsigned.out')) { exit 1 }" || (echo the output is not unsigned.out & goto failed)

echo 9. board_test.c: on Windows its output is board_test.out; for the Picos, the ESP32, the ESP32-C3 and the ESP32-S31 in their emulators the same
bin\cbelle.exe tests\board_test.c "%T%\board_test.exe" -I lib || goto failed
"%T%\board_test.exe" > "%T%\board_test.txt" || (echo board_test.exe: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\board_test.txt') @(Get-Content 'tests\board_test.out')) { exit 1 }" || (echo the output is not board_test.out & goto failed)
bin\cbelle.exe tests\board_test.c "%T%\board_test" --map "%T%\board_test.map" --target pico -I lib\pico -I lib || goto failed
"%SystemRoot%\System32\findstr.exe" /b /c:"load 0x20000000 0 " "%T%\board_test.map" > nul || (echo the map of the Pico has no load & goto failed)
bin\cbelle.exe tests\board_test.c "%T%\board_test2" --target pico2 -I lib\pico2 -I lib || goto failed
rem with Python: the program for the Pico in the Thumb emulator (pico_emu.py) says board_test.out too
where python > nul 2>&1 || goto no_python
python tools\pico_emu.py "%T%\board_test" > "%T%\board_test_emu.txt" || (echo the Pico program in the emulator: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\board_test_emu.txt') @(Get-Content 'tests\board_test.out')) { exit 1 }" || (echo the output in the emulator is not board_test.out & goto failed)
rem the Pico 2: its console has other addresses (lib\pico2)
python tools\pico_emu.py "%T%\board_test2" --pico2 > "%T%\board_test2_emu.txt" || (echo the Pico 2 program in the emulator: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\board_test2_emu.txt') @(Get-Content 'tests\board_test.out')) { exit 1 }" || (echo the output of the Pico 2 in the emulator is not board_test.out & goto failed)
rem the same for the ESP32 in the Xtensa emulator (esp32_emu.py)
bin\cbelle.exe tests\board_test.c "%T%\board_test_esp" --map "%T%\board_test_esp.map" --target esp32 -I lib\esp32 -I lib || goto failed
python tools\esp32_emu.py "%T%\board_test_esp" > "%T%\board_test_esp.txt" || (echo the ESP32 program in the emulator: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\board_test_esp.txt') @(Get-Content 'tests\board_test.out')) { exit 1 }" || (echo the output of the ESP32 in the emulator is not board_test.out & goto failed)
rem the same for the ESP32-C3 and the ESP32-S31 in the RISC-V emulator (riscv_emu.py)
bin\cbelle.exe tests\board_test.c "%T%\board_test_c3" --target esp32c3 -I lib\esp32c3 -I lib || goto failed
python tools\riscv_emu.py "%T%\board_test_c3" > "%T%\board_test_c3.txt" || (echo the ESP32-C3 program in the emulator: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\board_test_c3.txt') @(Get-Content 'tests\board_test.out')) { exit 1 }" || (echo the output of the ESP32-C3 in the emulator is not board_test.out & goto failed)
bin\cbelle.exe tests\board_test.c "%T%\board_test_s31" --target esp32s31 -I lib\esp32s31 -I lib || goto failed
python tools\riscv_emu.py "%T%\board_test_s31" --s31 > "%T%\board_test_s31.txt" || (echo the ESP32-S31 program in the emulator: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\board_test_s31.txt') @(Get-Content 'tests\board_test.out')) { exit 1 }" || (echo the output of the ESP32-S31 in the emulator is not board_test.out & goto failed)
:no_python

echo 10. struct_test.c (struct, -^> and ^&) and stage_a_test.c (*p, several declarators, do while, switch, ?:, pointer arithmetic, the comma in for, sizeof) and locals_test.c (local arrays and structs, ^& of a local) and assign_test.c (an assignment and ++ as a value) and values_test.c (arrays with values) and static_test.c (static in a function) and if_test.c (#if and #elif) and goto_test.c (goto) and misc_test.c (escapes, inline, the comma operator, long) and va_test.c (functions with ...) and printf_test.c (printf of lib/printf.c) and headers_test.c (the headers of lib/include) and pointers_test.c (char **, arrays of pointers) and short_test.c (short *, short arrays) and fields_test.c (char and short fields, laid out as in C) and small_test.c (char and short variables) and matrix_test.c (arrays of more dimensions) and funcptr_test.c (pointers to functions) and struct_value_test.c (a struct as a value, union), void_test.c (void *), macro_test.c (macros with parameters), struct_init_test.c (the values of a struct), nested_test.c (a struct as a field, enum as a type), small_c_test.c (extern, signed, (void), <stdint.h>, __func__, __LINE__), schar_test.c (signed char), typedef_array_test.c (typedef int jmp_buf[6]), struct_place_test.c (struct in place, struct name; ahead), bits_test.c (bit fields), offsetof_test.c (offsetof), gaps_test.c (++(p-^>f), typedef in a function, sizeof("s"), f(x)[i] = v, void * for a function), scope_test.c (a local hiding a global or one of a block around), setjmp_test.c (setjmp, longjmp), pp_test.c (#include twice and inside { }, #pragma once, octal numbers, comments behind #endif): on Windows each gives its .out, in the emulators of the Pico, the ESP32 and the ESP32-C3 the same
for %%p in (struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p.exe" -I lib\windows -I lib || goto failed
    "%T%\%%p.exe" > "%T%\%%p.txt" || (echo %%p.exe: exit code not 0 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo the output is not %%p.out & goto failed)
)
echo 10a. mixed_test.c (int and unsigned mixed without a cast, as in C): its warnings are mixed_test.warnings, its output mixed_test.out on Windows (x86, x64)
for %%t in (windows-x86 windows-x64) do (
    bin\cbelle.exe tests\mixed_test.c "%T%\mixed_%%t.exe" --target %%t -I lib > "%T%\mixed_%%t.warn" || (type "%T%\mixed_%%t.warn" & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\mixed_%%t.warn') @(Get-Content 'tests\mixed_test.warnings')) { exit 1 }" || (echo mixed_test.c for %%t: its warnings are not mixed_test.warnings & goto failed)
    "%T%\mixed_%%t.exe" > "%T%\mixed_%%t.txt" || (echo mixed_test for %%t: exit code not 0 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\mixed_%%t.txt') @(Get-Content 'tests\mixed_test.out')) { exit 1 }" || (echo mixed_test for %%t: not mixed_test.out & goto failed)
)
echo 10a2. mix64_test.c (int, unsigned and long long mixed without a cast, as in C): its warnings are mix64_test.warnings, its output mix64_test.out and exit code 42 on Windows (x86, x64)
for %%t in (windows-x86 windows-x64) do (
    bin\cbelle.exe tests\mix64_test.c "%T%\mix64_%%t.exe" --target %%t -I lib\windows -I lib > "%T%\mix64_%%t.warn" || (type "%T%\mix64_%%t.warn" & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\mix64_%%t.warn') @(Get-Content 'tests\mix64_test.warnings')) { exit 1 }" || (echo mix64_test.c for %%t: its warnings are not mix64_test.warnings & goto failed)
    "%T%\mix64_%%t.exe" > "%T%\mix64_%%t.txt"
    if not errorlevel 42 (echo mix64_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo mix64_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\mix64_%%t.txt') @(Get-Content 'tests\mix64_test.out')) { exit 1 }" || (echo mix64_test for %%t: not mix64_test.out & goto failed)
)
echo 10a2b. long_test.c (long as in C: 32 bits on Windows, 64 on Linux and macOS of 64 bits): long_test.out and exit code 42 on Windows (x86, x64)
for %%t in (windows-x86 windows-x64) do (
    bin\cbelle.exe tests\long_test.c "%T%\long_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\long_%%t.exe" > "%T%\long_%%t.txt"
    if not errorlevel 42 (echo long_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo long_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\long_%%t.txt') @(Get-Content 'tests\long_test.out')) { exit 1 }" || (echo long_test for %%t: not long_test.out & goto failed)
)
echo 10a3. float and double: double_test.c, float_test.c, fp_calls_test.c (their warnings in .warnings), fp_layout_test.c, fp_libc_test.c (printf, sprintf, strtod, atof, sqrt ... of msvcrt.dll: fp_libc_test.msvcrt.out) printf_float_test.c (%%f %%e %%g %%a of lib/printf.c, strtod of lib/strtod.c) math_test.c (^<math.h^>) and signal_test.c (^<signal.h^>, a handler of the program): the output of gcc and exit code 42 on Windows (x86, x64)
for %%t in (windows-x86 windows-x64) do (
    for %%p in (double_test float_test fp_calls_test) do (
        bin\cbelle.exe tests\%%p.c "%T%\%%p_%%t.exe" --target %%t -I lib\windows -I lib > "%T%\%%p_%%t.warn" || (type "%T%\%%p_%%t.warn" & goto failed)
        powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_%%t.warn') @(Get-Content 'tests\%%p.warnings')) { exit 1 }" || (echo %%p.c for %%t: its warnings are not %%p.warnings & goto failed)
        "%T%\%%p_%%t.exe" > "%T%\%%p_%%t.txt"
        if not errorlevel 42 (echo %%p for %%t: exit code not 42 & goto failed)
        if errorlevel 43 (echo %%p for %%t: exit code not 42 & goto failed)
        powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_%%t.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo %%p for %%t: not %%p.out & goto failed)
    )
    bin\cbelle.exe tests\fp_layout_test.c "%T%\fp_layout_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\fp_layout_%%t.exe" > "%T%\fp_layout_%%t.txt"
    if not errorlevel 42 (echo fp_layout_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo fp_layout_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\fp_layout_%%t.txt') @(Get-Content 'tests\fp_layout_test.out')) { exit 1 }" || (echo fp_layout_test for %%t: not fp_layout_test.out & goto failed)
    bin\cbelle.exe tests\fp_libc_test.c "%T%\fp_libc_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\fp_libc_%%t.exe" > "%T%\fp_libc_%%t.txt"
    if not errorlevel 42 (echo fp_libc_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo fp_libc_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\fp_libc_%%t.txt') @(Get-Content 'tests\fp_libc_test.msvcrt.out')) { exit 1 }" || (echo fp_libc_test for %%t: not fp_libc_test.msvcrt.out & goto failed)
    bin\cbelle.exe tests\printf_float_test.c "%T%\printf_float_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\printf_float_%%t.exe" > "%T%\printf_float_%%t.txt"
    if not errorlevel 42 (echo printf_float_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo printf_float_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\printf_float_%%t.txt') @(Get-Content 'tests\printf_float_test.out')) { exit 1 }" || (echo printf_float_test for %%t: not printf_float_test.out & goto failed)
    bin\cbelle.exe tests\math_test.c "%T%\math_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\math_%%t.exe" > "%T%\math_%%t.txt"
    if not errorlevel 42 (echo math_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo math_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\math_%%t.txt') @(Get-Content 'tests\math_test.out')) { exit 1 }" || (echo math_test for %%t: not math_test.out & goto failed)
    bin\cbelle.exe tests\signal_test.c "%T%\signal_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\signal_%%t.exe" > "%T%\signal_%%t.txt"
    if not errorlevel 42 (echo signal_test for %%t: exit code not 42 & goto failed)
    if errorlevel 43 (echo signal_test for %%t: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\signal_%%t.txt') @(Get-Content 'tests\signal_test.out')) { exit 1 }" || (echo signal_test for %%t: not signal_test.out & goto failed)
)
echo 10b. argv_test.c (int main(int argc, char **argv)) with the arguments one two three: argv_test.out and exit code 3 on Windows (x86, x64)
for %%t in (windows-x86 windows-x64) do (
    bin\cbelle.exe tests\argv_test.c "%T%\argv_%%t.exe" --target %%t -I lib\windows -I lib || goto failed
    "%T%\argv_%%t.exe" one two three > "%T%\argv_%%t.txt"
    if errorlevel 4 (echo argv_test for %%t: exit code not 3 & goto failed)
    if not errorlevel 3 (echo argv_test for %%t: exit code not 3 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\argv_%%t.txt') @(Get-Content 'tests\argv_test.out')) { exit 1 }" || (echo argv_test for %%t: not argv_test.out & goto failed)
)
echo 10c. longlong_test.c (long long; printf of msvcrt.dll) and longlong_calls_test.c (long long in calls, printf of lib/printf.c) on windows-x86, in the pair edx:eax: their .out and exit code 42
for %%p in (longlong_test longlong_calls_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_x86.exe" --target windows-x86 -I lib\windows -I lib || goto failed
    "%T%\%%p_x86.exe" > "%T%\%%p_x86.txt"
    if errorlevel 43 (echo tests\%%p.c for x86: exit code not 42 & goto failed)
    if not errorlevel 42 (echo tests\%%p.c for x86: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_x86.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo tests\%%p.c for x86: the output is not %%p.out & goto failed)
)
where python > nul 2>&1 || goto no_python_struct
for %%p in (struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_pico" --target pico -I lib\pico -I lib || goto failed
    python tools\pico_emu.py "%T%\%%p_pico" > "%T%\%%p_pico.txt" || (echo %%p for the Pico in the emulator: exit code not 0 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_pico.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo %%p for the Pico in the emulator: not %%p.out & goto failed)
    bin\cbelle.exe tests\%%p.c "%T%\%%p_esp" --map "%T%\%%p_esp.map" --target esp32 -I lib\esp32 -I lib || goto failed
    python tools\esp32_emu.py "%T%\%%p_esp" > "%T%\%%p_esp.txt" || (echo %%p for the ESP32 in the emulator: exit code not 0 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_esp.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo %%p for the ESP32 in the emulator: not %%p.out & goto failed)
    bin\cbelle.exe tests\%%p.c "%T%\%%p_c3" --target esp32c3 -I lib\esp32c3 -I lib || goto failed
    python tools\riscv_emu.py "%T%\%%p_c3" > "%T%\%%p_c3.txt" || (echo %%p for the ESP32-C3 in the emulator: exit code not 0 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_c3.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo %%p for the ESP32-C3 in the emulator: not %%p.out & goto failed)
)
:no_python_struct

echo 11. the C examples of ..\examples: for Windows (windows_intel\ and common\, each one says its // expect-output: lines) and for ARM64 (those in a64_emu.py) and x64, common\ for every board, the folder of a board for it; tests\ on Windows (x86, x64)
rem (the repository of cBelle has no ..\examples: there examples_check.py checks its own examples)
if not exist ..\examples\common\hello.c (echo   not in the repository of Asmonite: left out & goto no_asmonite_examples)
powershell -NoProfile -ExecutionPolicy Bypass -File tests\run_examples.ps1 "%CD%\bin\cbelle.exe" "%CD%\lib" "%T%" || goto failed
:no_asmonite_examples

echo 12. windows-arm64: test.c, imports.c, unsigned.c, struct_test.c, stage_a_test.c, locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, setjmp_test.c, pp_test.c, board_test.c, console_test.c, longlong_test.c, longlong_calls_test.c, mix64_test.c, long_test.c, double_test.c, float_test.c, fp_calls_test.c, fp_layout_test.c, fp_libc_test.c, printf_float_test.c, math_test.c in the A64 emulator (a64_emu.py), each as on Windows; callback.c and window.c translated (Windows calls back: on an ARM computer)
bin\cbelle.exe tests\callback.c "%T%\callback_arm64.exe" --target windows-arm64 || goto failed
bin\cbelle.exe %EXW%\window.c "%T%\window_arm64.exe" --target windows-arm64 || goto failed
bin\cbelle.exe tests\windows_test.c "%T%\windows_test_arm64.exe" --target windows-arm64 -I lib\windows -I lib || goto failed
bin\cbelle.exe tests\resource_test.c "%T%\resource_test_arm64.exe" --target windows-arm64 -I lib\windows -I lib || goto failed
powershell -NoProfile -Command "if ([IO.File]::ReadAllBytes('%T%\window_arm64.exe')[0xDC] -ne 2) { exit 1 }" || (echo window.c for ARM64: not subsystem 2 & goto failed)
where python > nul 2>&1 || goto no_python_arm64
for %%p in (test imports unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_arm64.exe" --target windows-arm64 -I lib\windows -I lib || goto failed
)
python tools\a64_emu.py "%T%\test_arm64.exe" > "%T%\test_arm64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\test.c for ARM64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "$l = @(Get-Content '%T%\test_arm64.txt'); if ($l.Count -ne 161 -or $l[-1] -ne 'done') { Write-Host $l.Count 'lines, the last one' $l[-1]; exit 1 }" || goto failed
python tools\a64_emu.py "%T%\imports_arm64.exe" > "%T%\imports_arm64.txt"
if not "%ERRORLEVEL%"=="4" (echo tests\imports.c for ARM64: exit code %ERRORLEVEL%, 4 wanted & goto failed)
pushd "%T%"
python "%~dp0..\tools\a64_emu.py" console_test_arm64.exe one two > console_test_arm64.txt
set RC=%ERRORLEVEL%
popd
if not "%RC%"=="3" (echo tests\console_test.c for ARM64: exit code %RC%, 3 wanted & goto failed)
bin\cbelle.exe tests\longlong_test.c "%T%\longlong_test_arm64.exe" --target windows-arm64 || goto failed
python tools\a64_emu.py "%T%\longlong_test_arm64.exe" > "%T%\longlong_test_arm64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\longlong_test.c for ARM64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\longlong_test_arm64.txt') @(Get-Content 'tests\longlong_test.out')) { exit 1 }" || (echo tests\longlong_test.c for ARM64: the output is not longlong_test.out & goto failed)
bin\cbelle.exe tests\mix64_test.c "%T%\mix64_test_arm64.exe" --target windows-arm64 -I lib\windows -I lib > nul || goto failed
python tools\a64_emu.py "%T%\mix64_test_arm64.exe" > "%T%\mix64_test_arm64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\mix64_test.c for ARM64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\mix64_test_arm64.txt') @(Get-Content 'tests\mix64_test.out')) { exit 1 }" || (echo tests\mix64_test.c for ARM64: the output is not mix64_test.out & goto failed)
bin\cbelle.exe tests\long_test.c "%T%\long_test_arm64.exe" --target windows-arm64 -I lib\windows -I lib || goto failed
python tools\a64_emu.py "%T%\long_test_arm64.exe" > "%T%\long_test_arm64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\long_test.c for ARM64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\long_test_arm64.txt') @(Get-Content 'tests\long_test.out')) { exit 1 }" || (echo tests\long_test.c for ARM64: the output is not long_test.out & goto failed)
bin\cbelle.exe tests\longlong_calls_test.c "%T%\longlong_calls_test_arm64.exe" --target windows-arm64 -I lib\windows -I lib || goto failed
python tools\a64_emu.py "%T%\longlong_calls_test_arm64.exe" > "%T%\longlong_calls_test_arm64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\longlong_calls_test.c for ARM64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\longlong_calls_test_arm64.txt') @(Get-Content 'tests\longlong_calls_test.out')) { exit 1 }" || (echo tests\longlong_calls_test.c for ARM64: the output is not longlong_calls_test.out & goto failed)
rem float and double in the emulator (its printf and strtod write as glibc does: fp_libc_test.out)
for %%p in (double_test float_test fp_calls_test fp_layout_test fp_libc_test printf_float_test math_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_fparm64.exe" --target windows-arm64 -I lib\windows -I lib > nul || goto failed
    python tools\a64_emu.py "%T%\%%p_fparm64.exe" > "%T%\%%p_fparm64.txt"
    if not errorlevel 42 (echo tests\%%p.c for ARM64: exit code not 42 & goto failed)
    if errorlevel 43 (echo tests\%%p.c for ARM64: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_fparm64.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo tests\%%p.c for ARM64: the output is not %%p.out & goto failed)
)
for %%p in (unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test) do (
    python tools\a64_emu.py "%T%\%%p_arm64.exe" > "%T%\%%p_arm64.txt" || (echo tests\%%p.c for ARM64: exit code not 0 & goto failed)
)
for %%p in (imports unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test console_test) do (
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_arm64.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo tests\%%p.c for ARM64: the output is not %%p.out & goto failed)
)
:no_python_arm64

echo 12b. windows-arm (Windows on ARM, 32 bits): test.c, imports.c, callback.c, unsigned.c, struct_test.c, stage_a_test.c, locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, setjmp_test.c, pp_test.c, board_test.c, console_test.c, the tests of the libraries, window.c and cbelle.c translate (they run on a Windows on ARM computer)
for %%p in (test imports callback unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_arm.exe" --target windows-arm -I lib\windows -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_arm.exe" --target windows-arm -I lib\windows -I lib || goto failed
)
bin\cbelle.exe %EXW%\window.c "%T%\window_arm.exe" --target windows-arm || goto failed
bin\cbelle.exe tests\windows_test.c "%T%\windows_test_arm.exe" --target windows-arm -I lib\windows -I lib || goto failed
bin\cbelle.exe tests\resource_test.c "%T%\resource_test_arm.exe" --target windows-arm -I lib\windows -I lib || goto failed
powershell -NoProfile -Command "if ([IO.File]::ReadAllBytes('%T%\window_arm.exe')[0xDC] -ne 2) { exit 1 }" || (echo window.c for ARM: not subsystem 2 & goto failed)
bin\cbelle.exe cbelle.c "%T%\cbelle_arm.exe" --target windows-arm || goto failed

echo 13. windows-x64: test.c, imports.c, callback.c, unsigned.c, struct_test.c, stage_a_test.c, locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, setjmp_test.c, pp_test.c, board_test.c, console_test.c run as on Windows (x86), longlong_test.c and longlong_calls_test.c (long long) give their .out; cbelle.c for x64 translates cbelle.c into the delivered cbelle.exe and itself into itself
for %%p in (test imports callback unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_x64.exe" --target windows-x64 -I lib\windows -I lib || goto failed
)
bin\cbelle.exe %EXW%\window.c "%T%\window_x64.exe" --target windows-x64 || goto failed
bin\cbelle.exe tests\windows_test.c "%T%\windows_test_x64.exe" --target windows-x64 -I lib\windows -I lib || goto failed
bin\cbelle.exe tests\resource_test.c "%T%\resource_test_x64.exe" --target windows-x64 -I lib\windows -I lib || goto failed
powershell -NoProfile -Command "if ([IO.File]::ReadAllBytes('%T%\window_x64.exe')[0xDC] -ne 2) { exit 1 }" || (echo window.c for x64: not subsystem 2 & goto failed)
bin\cbelle.exe cbelle.c "%T%\cbelle_x64.exe" --target windows-x64 || goto failed
bin\cbelle.exe tests\longlong_test.c "%T%\longlong_test_x64.exe" --target windows-x64 || goto failed
bin\cbelle.exe tests\longlong_calls_test.c "%T%\longlong_calls_test_x64.exe" --target windows-x64 -I lib\windows -I lib || goto failed
rem only Windows on x64 runs them (also a 32-bit cmd.exe there: PROCESSOR_ARCHITEW6432)
set X64=
if /i "%PROCESSOR_ARCHITECTURE%"=="AMD64" set X64=1
if /i "%PROCESSOR_ARCHITEW6432%"=="AMD64" set X64=1
if not defined X64 (echo   not an x64 Windows: translated only & goto no_x64)
"%T%\test_x64.exe" > "%T%\test_x64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\test.c for x64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
fc /b "%T%\test.out" "%T%\test_x64.txt" > nul || (echo tests\test.c for x64: the output is not that of x86 & goto failed)
"%T%\imports_x64.exe" > "%T%\imports_x64.txt"
if not "%ERRORLEVEL%"=="4" (echo tests\imports.c for x64: exit code %ERRORLEVEL%, 4 wanted & goto failed)
"%T%\callback_x64.exe" > "%T%\callback_x64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\callback.c for x64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
fc /b "%T%\callback.txt" "%T%\callback_x64.txt" > nul || (echo tests\callback.c for x64: the output is not that of x86 & goto failed)
"%T%\windows_test_x64.exe" > "%T%\windows_test_x64.txt" || (echo tests\windows_test.c for x64: exit code not 0 & goto failed)
fc /b "%T%\windows_test.txt" "%T%\windows_test_x64.txt" > nul || (echo tests\windows_test.c for x64: the output is not that of x86 & goto failed)
"%T%\resource_test_x64.exe" > "%T%\resource_test_x64.txt" || (echo tests\resource_test.c for x64: exit code not 0 & goto failed)
fc /b "%T%\resource_test.txt" "%T%\resource_test_x64.txt" > nul || (echo tests\resource_test.c for x64: the output is not that of x86 & goto failed)
pushd "%T%"
> console_test_x64.txt .\console_test_x64.exe one two
set RC=%ERRORLEVEL%
popd
if not "%RC%"=="3" (echo tests\console_test.c for x64: exit code %RC%, 3 wanted & goto failed)
for %%p in (unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test) do (
    "%T%\%%p_x64.exe" > "%T%\%%p_x64.txt" || (echo tests\%%p.c for x64: exit code not 0 & goto failed)
)
for %%p in (imports unsigned struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test board_test console_test) do (
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_x64.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo tests\%%p.c for x64: the output is not %%p.out & goto failed)
)
"%T%\longlong_test_x64.exe" > "%T%\longlong_test_x64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\longlong_test.c for x64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\longlong_test_x64.txt') @(Get-Content 'tests\longlong_test.out')) { exit 1 }" || (echo tests\longlong_test.c for x64: the output is not longlong_test.out & goto failed)
"%T%\longlong_calls_test_x64.exe" > "%T%\longlong_calls_test_x64.txt"
if not "%ERRORLEVEL%"=="42" (echo tests\longlong_calls_test.c for x64: exit code %ERRORLEVEL%, 42 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\longlong_calls_test_x64.txt') @(Get-Content 'tests\longlong_calls_test.out')) { exit 1 }" || (echo tests\longlong_calls_test.c for x64: the output is not longlong_calls_test.out & goto failed)
"%T%\cbelle_x64.exe" cbelle.c "%T%\c64.exe" --map "%T%\c64.map" || goto failed
fc /b bin\cbelle.exe "%T%\c64.exe" > nul || (echo cbelle.c for x64: its cbelle.exe is not the delivered one & goto failed)
fc /b bin\cbelle.map "%T%\c64.map" > nul || (echo cbelle.c for x64: its map is not the delivered one & goto failed)
"%T%\cbelle_x64.exe" cbelle.c "%T%\cbelle_x64b.exe" --target windows-x64 || goto failed
fc /b "%T%\cbelle_x64.exe" "%T%\cbelle_x64b.exe" > nul || (echo cbelle.c for x64 does not translate itself into itself & goto failed)
:no_x64

echo 14. linux-x86 and linux-x64: board_test.c, struct_test.c, stage_a_test.c, locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, setjmp_test.c, pp_test.c, console_test.c, the tests of the libraries, the examples of common\ without the network and cbelle.c translate into ELF programs (check.sh runs them on Linux)
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test pp_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_lx" --target linux-x86 -I lib\linux -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_lx" --target linux-x86 -I lib\linux -I lib || goto failed
)
for %%p in (args bench blink hello runs) do (
    bin\cbelle.exe %EXC%\%%p.c "%T%\ex_%%p_lx" --target linux-x86 -I lib\linux -I lib || goto failed
)
bin\cbelle.exe cbelle.c "%T%\cbelle_lx" --target linux-x86 || goto failed
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test pp_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_l6" --target linux-x64 -I lib\linux -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_l6" --target linux-x64 -I lib\linux -I lib || goto failed
)
for %%p in (args bench blink hello runs) do (
    bin\cbelle.exe %EXC%\%%p.c "%T%\ex_%%p_l6" --target linux-x64 -I lib\linux -I lib || goto failed
)
bin\cbelle.exe cbelle.c "%T%\cbelle_l6" --target linux-x64 || goto failed
bin\cbelle.exe tests\longlong_test.c "%T%\longlong_test_l6" --target linux-x64 || goto failed
echo 15. linux-arm and linux-arm64: the same programs translate into ELF programs for ARM (armhf) and ARM64 (check.sh runs them in qemu-arm and qemu-aarch64 or on an ARM Linux)
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test pp_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_la" --target linux-arm -I lib\linux -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_la" --target linux-arm -I lib\linux -I lib || goto failed
)
for %%p in (args bench blink hello runs) do (
    bin\cbelle.exe %EXC%\%%p.c "%T%\ex_%%p_la" --target linux-arm -I lib\linux -I lib || goto failed
)
bin\cbelle.exe cbelle.c "%T%\cbelle_la" --target linux-arm || goto failed
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test pp_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_l8" --target linux-arm64 -I lib\linux -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_l8" --target linux-arm64 -I lib\linux -I lib || goto failed
)
for %%p in (args bench blink hello runs) do (
    bin\cbelle.exe %EXC%\%%p.c "%T%\ex_%%p_l8" --target linux-arm64 -I lib\linux -I lib || goto failed
)
bin\cbelle.exe cbelle.c "%T%\cbelle_l8" --target linux-arm64 || goto failed
bin\cbelle.exe tests\longlong_test.c "%T%\longlong_test_l8" --target linux-arm64 || goto failed
echo 15b. macos-x64: the same programs translate into Mach-O programs for macOS on Intel (tests\check_macos.sh runs them on a Mac)
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test setjmp_test pp_test console_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_m6" --target macos-x64 -I lib\macos -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_m6" --target macos-x64 -I lib\macos -I lib || goto failed
)
for %%p in (args bench blink hello runs) do (
    bin\cbelle.exe %EXC%\%%p.c "%T%\ex_%%p_m6" --target macos-x64 -I lib\macos -I lib || goto failed
)
bin\cbelle.exe cbelle.c "%T%\cbelle_m6" --target macos-x64 || goto failed
bin\cbelle.exe tests\longlong_test.c "%T%\longlong_test_m6" --target macos-x64 || goto failed
echo 15c. macos-arm64: the same programs for macOS on Apple Silicon, and heap_test.c (tests\check_macos.sh signs and runs them on a Mac with Apple Silicon)
for %%p in (board_test struct_test stage_a_test console_test heap_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p_m8" --target macos-arm64 -I lib\macos -I lib || goto failed
)
for %%p in (tests\lib\*_test.c) do (
    bin\cbelle.exe %%p "%T%\%%~np_m8" --target macos-arm64 -I lib\macos -I lib || goto failed
)
for %%p in (args bench blink hello runs) do (
    bin\cbelle.exe %EXC%\%%p.c "%T%\ex_%%p_m8" --target macos-arm64 -I lib\macos -I lib || goto failed
)
bin\cbelle.exe cbelle.c "%T%\cbelle_m8" --target macos-arm64 || goto failed
bin\cbelle.exe tests\longlong_test.c "%T%\longlong_test_m8" --target macos-arm64 || goto failed

echo 15d. cbrun (the uploader, cbrun\cbrun.c) translates for Windows, Linux, macOS and the page (wasm32-wasi; check.sh
echo     runs its tests without a board)
bin\cbelle.exe cbrun\cbrun.c "%T%\cbrun.exe" -I lib\windows -I lib || goto failed
bin\cbelle.exe cbrun\cbrun.c "%T%\cbrun.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
for %%t in (linux-x86 linux-x64 linux-arm linux-arm64) do (
    bin\cbelle.exe cbrun\cbrun.c "%T%\cbrun_%%t" --target %%t -I lib\linux -I lib || goto failed
)
for %%t in (macos-x64 macos-arm64) do (
    bin\cbelle.exe cbrun\cbrun.c "%T%\cbrun_%%t" --target %%t -I lib\macos -I lib || goto failed
)

echo 15e. wasm32-wasi: test.c, hello.c, args.c (with two arguments), board_test.c, struct_test.c, stage_a_test.c,
echo     locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, pp_test.c, console_test.c (in the temporary folder: it writes a file), malloc_test.c and heap_test.c in
echo     node (node:wasi,
echo     tests\wasm_run.mjs), each as on Windows; bin\cbelle.wasm in node translates cbelle.c into bin\cbelle.exe and
echo     into itself; the page of web\ (web\test_web.mjs: its examples and the same two fixed points)
"%T%\c.exe" cbelle.c "%T%\cbelle.wasm" --target wasm32-wasi || goto failed
fc /b bin\cbelle.wasm "%T%\cbelle.wasm" > nul || (echo bin\cbelle.wasm is not the one of cbelle.c & goto failed)
bin\cbelle.exe tests\test.c "%T%\test.wasm" --target wasm32-wasi || goto failed
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test console_test malloc_test heap_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
)
bin\cbelle.exe %EXC%\hello.c "%T%\hello.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
bin\cbelle.exe %EXC%\args.c "%T%\args.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
where node > nul 2>&1 || goto no_node
rem node 22 or later: node 20 aborts in its WASI when a program grows its memory (malloc_test)
node -e "process.exit(+process.versions.node.split('.')[0] < 22 ? 1 : 0)" || goto no_node
node tests\wasm_run.mjs "%T%\test.wasm" > "%T%\test_wasm.txt"
if not "%ERRORLEVEL%"=="42" (echo test.wasm: exit code %ERRORLEVEL%, 42 wanted & goto failed)
fc /b "%T%\test.out" "%T%\test_wasm.txt" > nul || (echo test.wasm: not the output of test.exe & goto failed)
for %%p in (board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test pp_test typedef_array_test struct_place_test bits_test offsetof_test gaps_test scope_test) do (
    node tests\wasm_run.mjs "%T%\%%p.wasm" > "%T%\%%p_wasm.txt" || (echo %%p.wasm: exit code not 0 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_wasm.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo %%p.wasm: not %%p.out & goto failed)
)
set RUN=%CD%\tests\wasm_run.mjs
set CBW=%CD%\bin\cbelle.wasm
pushd "%T%"
node "%RUN%" console_test.wasm one two > console_test_wasm.txt
set RC=%ERRORLEVEL%
popd
if not "%RC%"=="3" (echo console_test.wasm: exit code %RC%, 3 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\console_test_wasm.txt') @(Get-Content 'tests\console_test.out')) { exit 1 }" || (echo console_test.wasm: not console_test.out & goto failed)
node tests\wasm_run.mjs "%T%\malloc_test.wasm" > "%T%\malloc_test_wasm.txt" || (echo malloc_test.wasm: exit code not 0 & goto failed)
"%SystemRoot%\System32\findstr.exe" /b /c:"malloc: 6 of 6 ok" "%T%\malloc_test_wasm.txt" > nul || (echo malloc_test.wasm: not "malloc: 6 of 6 ok" & goto failed)
node tests\wasm_run.mjs "%T%\heap_test.wasm" > "%T%\heap_test_wasm.txt" || (echo heap_test.wasm: exit code not 0 & goto failed)
"%SystemRoot%\System32\findstr.exe" /b /c:"heap: 1 GB ok" "%T%\heap_test_wasm.txt" > nul || (echo heap_test.wasm: not "heap: 1 GB ok" & goto failed)
node tests\wasm_run.mjs "%T%\hello.wasm" > "%T%\hello_wasm.txt" || (echo hello.wasm: exit code not 0 & goto failed)
powershell -NoProfile -Command "if ((Get-Content '%T%\hello_wasm.txt') -ne 'Hello, world!') { exit 1 }" || (echo hello.wasm: not "Hello, world!" & goto failed)
node tests\wasm_run.mjs "%T%\args.wasm" one two > "%T%\args_wasm.txt" || (echo args.wasm: exit code not 0 & goto failed)
powershell -NoProfile -Command "if (@(Get-Content '%T%\args_wasm.txt')[-1] -ne '2 words') { exit 1 }" || (echo args.wasm: not "2 words" & goto failed)
bin\cbelle.exe tests\argv_test.c "%T%\argv_test.wasm" --target wasm32-wasi -I lib\wasi -I lib || goto failed
node tests\wasm_run.mjs "%T%\argv_test.wasm" one two three > "%T%\argv_test_wasm.txt"
if not "%ERRORLEVEL%"=="3" (echo argv_test.wasm: exit code %ERRORLEVEL%, 3 wanted & goto failed)
powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\argv_test_wasm.txt') @(Get-Content 'tests\argv_test.out')) { exit 1 }" || (echo argv_test.wasm: not argv_test.out & goto failed)
rem long long (the pair $a and $hi, i64 for each operation), float and double (f32, f64) and math.h (math_wasm.c) on wasm: the output of gcc, exit code 42
for %%p in (longlong_test longlong_calls_test mix64_test long_test double_test float_test fp_calls_test fp_layout_test printf_float_test math_test) do (
    bin\cbelle.exe tests\%%p.c "%T%\%%p.wasm" --target wasm32-wasi -I lib\wasi -I lib 2> nul || goto failed
    node tests\wasm_run.mjs "%T%\%%p.wasm" > "%T%\%%p_wasm.txt"
    if errorlevel 43 (echo %%p.wasm: exit code not 42 & goto failed)
    if not errorlevel 42 (echo %%p.wasm: exit code not 42 & goto failed)
    powershell -NoProfile -Command "if (Compare-Object @(Get-Content '%T%\%%p_wasm.txt') @(Get-Content 'tests\%%p.out')) { exit 1 }" || (echo %%p.wasm: not %%p.out & goto failed)
)
rem cbelle.wasm sees the folder it runs in: cbelle.c copied there
copy /y cbelle.c "%T%\cbelle.c" > nul
pushd "%T%"
node "%RUN%" "%CBW%" cbelle.c c_wasm.exe --map c_wasm.map
set RC=%ERRORLEVEL%
popd
if not "%RC%"=="0" (echo cbelle.wasm: exit code %RC% & goto failed)
fc /b bin\cbelle.exe "%T%\c_wasm.exe" > nul || (echo cbelle.wasm: not the bytes of bin\cbelle.exe & goto failed)
fc /b bin\cbelle.map "%T%\c_wasm.map" > nul || (echo cbelle.wasm: not the map of bin\cbelle.exe & goto failed)
pushd "%T%"
node "%RUN%" "%CBW%" cbelle.c c_wasm.wasm --target wasm32-wasi
set RC=%ERRORLEVEL%
popd
if not "%RC%"=="0" (echo cbelle.wasm for wasm32-wasi: exit code %RC% & goto failed)
fc /b bin\cbelle.wasm "%T%\c_wasm.wasm" > nul || (echo cbelle.wasm: not the bytes of itself & goto failed)
rem the page of web\: its WASI (wasi.mjs) translates and runs its examples in node, and cbelle.c into the seeds
where python > nul 2>&1 || (echo   python is not there: the page of web\ not checked & goto wasm_done)
python web\build.py > nul || goto failed
node web\test_web.mjs > "%T%\web.txt" || (type "%T%\web.txt" & echo web\test_web.mjs failed & goto failed)
goto wasm_done
:no_node
echo   no node 22 or later here: translated, not run
:wasm_done

if "%CC%"=="" goto done
echo 16. stage A with %CC%: its translation of cbelle.c is the delivered cbelle.exe
"%CC%" -std=c99 -pedantic -Wall -Wextra -Wno-strict-prototypes -funsigned-char -fwrapv -Dmain=cbelle_main -c cbelle.c -o "%T%\cbelle.o" || goto failed
"%CC%" -c bootstrap\boot.c -o "%T%\boot.o" || goto failed
"%CC%" -o "%T%\cbelle_a.exe" "%T%\cbelle.o" "%T%\boot.o" || goto failed
"%T%\cbelle_a.exe" cbelle.c "%T%\b.exe" --map "%T%\b.map" || goto failed
fc /b bin\cbelle.exe "%T%\b.exe" > nul || goto failed
fc /b bin\cbelle.map "%T%\b.map" > nul || goto failed

:done
rmdir /s /q "%T%"
echo OK
exit /b 0

:failed
echo FAILED (the files are in %T%)
exit /b 1
