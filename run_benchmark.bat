@echo off
setlocal
cd /d "%~dp0"

if not exist build\benchmark.exe (
    call build_benchmark.bat .
    if errorlevel 1 exit /b 1
)

if not exist results mkdir results

build\benchmark.exe --data "data" --stopwords "stopwords.txt" --out "results\benchmark_results.csv"
endlocal
