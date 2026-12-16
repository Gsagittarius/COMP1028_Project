@echo off
setlocal
cd /d "%~dp0"

if not exist build\evaluation.exe (
    call build_evaluation.bat .
    if errorlevel 1 exit /b 1
)

if not exist results mkdir results

build\evaluation.exe ^
  --docs "evaluation\cranfield_ready\docs" ^
  --queries "evaluation\cranfield_ready\queries.txt" ^
  --qrels "evaluation\cranfield_ready\qrels.txt" ^
  --stopwords "stopwords.txt" ^
  --scoring tfidf ^
  --out "results\evaluation_results_tfidf.csv"
endlocal
