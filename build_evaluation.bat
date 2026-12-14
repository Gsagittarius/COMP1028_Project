@echo off
setlocal
cd /d "%~dp0"

set "ROOT=%~1"
if "%ROOT%"=="" set "ROOT=."

if not exist "%ROOT%\include\document.h" (
    echo ERROR: cannot find "%ROOT%\include\document.h".
    echo Usage: build_evaluation.bat [path-to-project-root]
    exit /b 1
)

set "SRC=%ROOT%\src"
if not exist "%SRC%\file_loader.c" set "SRC=%ROOT%"

set "INDEX=%ROOT%\index.c"
if exist "%ROOT%\src\index.c" set "INDEX=%ROOT%\src\index.c"

if not exist "%INDEX%" (
    echo ERROR: cannot find index.c.
    exit /b 1
)
if not exist build mkdir build

echo Building evaluation.exe against "%ROOT%" ...
gcc -std=gnu11 -O2 -Wall -Wextra ^
    -I"%ROOT%\include" -I"%ROOT%" -I"%ROOT%\src" ^
    "tools\evaluation_main.c" ^
    "%SRC%\file_loader.c" "%SRC%\tokenizer.c" "%SRC%\stopwords.c" "%SRC%\document_stats.c" ^
    "%INDEX%" -o "build\evaluation.exe" -lm
if errorlevel 1 (
    echo BUILD FAILED.
    exit /b 1
)
echo Build OK: build\evaluation.exe
endlocal
