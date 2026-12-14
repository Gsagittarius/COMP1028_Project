@echo off
setlocal
cd /d "%~dp0"

set "ROOT=%~1"
if "%ROOT%"=="" set "ROOT=."

if not exist "%ROOT%\include\document.h" (
    echo ERROR: cannot find "%ROOT%\include\document.h".
    echo Usage: build_benchmark.bat [path-to-project-root]
    exit /b 1
)

set "SRC=%ROOT%\src"
if not exist "%SRC%\file_loader.c" set "SRC=%ROOT%"

set "INDEX=%ROOT%\index.c"
if exist "%ROOT%\src\index.c" set "INDEX=%ROOT%\src\index.c"

if not exist "%INDEX%" (
    echo ERROR: cannot find index.c under "%ROOT%" or "%ROOT%\src".
    exit /b 1
)

if not exist build mkdir build

echo Building benchmark.exe against "%ROOT%" ...
gcc -std=gnu11 -O2 -Wall -Wextra ^
    -Iinclude -I"%ROOT%\include" -I"%ROOT%" -I"%ROOT%\src" ^
    "tools\benchmark_main.c" "src\benchmark.c" ^
    "%SRC%\file_loader.c" "%SRC%\tokenizer.c" "%SRC%\stopwords.c" "%SRC%\document_stats.c" ^
    "%INDEX%" -o "build\benchmark.exe"
if errorlevel 1 (
    echo BUILD FAILED.
    exit /b 1
)
echo Build OK: build\benchmark.exe
endlocal
