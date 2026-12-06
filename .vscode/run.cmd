@echo off
rem The tasks of VS Code (.vscode\tasks.json) on Windows: bin\cbelle.exe translates one C file into out\<name>.exe and
rem runs it there (in out\, so that files a program writes land there). An error of cbelle reads "file(line): message";
rem the task shows it in the Problems view and marks the line.
rem
rem   .vscode\run.cmd <file.c>
setlocal
cd /d "%~dp0.."
if not exist out mkdir out
bin\cbelle.exe "%~1" "out\%~n1.exe" -I lib\windows -I lib || exit /b 1
cd out
rem .\ : the program of out\, not one of the same name on the PATH (test, sort, find, ...)
".\%~n1.exe"
exit /b %ERRORLEVEL%
