# E deliverables — how to build and reproduce

This folder contains Member E's dataset tooling, benchmark, evaluation harness
and report material.  It is designed to sit next to the merged project:

```text
COMP1028_E_deliverables/
├── include/benchmark.h
├── src/benchmark.c
├── tools/benchmark_main.c
├── tools/evaluation_main.c
├── tools/make_dataset.py
├── tools/check_dataset.py
├── tools/prepare_cranfield.py
├── build_benchmark.bat
├── build_evaluation.bat
├── run_benchmark.bat
├── run_evaluation.bat
├── stopwords.txt
├── results/
├── docs/
├── E_REPORT_PACK.md
└── README_E.md
```

## 1. Dataset

The 52-document, 111,874-word corpus is in `data\` of this repository (the
original three samples may also be present, giving 55 documents in total).
`data\manifest.csv` and `DATASET.md` record the source and word counts.

```powershell
python tools\check_dataset.py data
```

## 2. Benchmark

Build against the project root (the folder containing `include/`, `src/` and
`index.c` or `src/index.c`):

```bat
build_benchmark.bat .
```

Run on the 52-document corpus:

```bat
run_benchmark.bat
```

or manually:

```bat
build\benchmark.exe --data data ^
                    --stopwords stopwords.txt ^
                    --out results\benchmark_results.csv
```

The tool builds the index, times index construction, then compares linear scan
and index lookup over 14 generated queries.  Output:

- console summary (average/P95/max latency, throughput, speed-up, memory);
- `results/benchmark_results.csv` with one row per query and method.

## 3. Evaluation (Cranfield)

Build:

```bat
build_evaluation.bat C:\path\to\COMP1028_Project
```

The ready-to-use collection is generated into
`evaluation\cranfield_ready` by `tools\prepare_cranfield.py` (the 1,398 source
files are not committed to Git):

- `docs/` — 1,398 plain-text documents, file name = qrels document ID;
- `queries.txt` — 225 queries, `query_id<TAB>text`, sequential IDs;
- `qrels.txt` — TREC four-column relevance judgments;
- `query_map.csv` — sequential ID → original topic number.

Run TF-IDF cosine (recommended):

```bat
build\evaluation.exe --docs evaluation\cranfield_ready\docs ^
                     --queries evaluation\cranfield_ready\queries.txt ^
                     --qrels evaluation\cranfield_ready\qrels.txt ^
                     --stopwords stopwords.txt --scoring tfidf ^
                     --out results\evaluation_results_tfidf.csv
```

Use `--scoring tf` for the raw term-frequency baseline.  The console prints
Precision/Recall at 5/10/20 and MRR; the CSV contains per-query metrics.

**Important:** Cranfield `qrels` use sequential query IDs 1…225, while the
topic XML `<num>` values are sparse.  Do not key queries by `<num>`; the
supplied `queries.txt` already uses sequential IDs and `query_map.csv` preserves
the original numbers.

## 4. Reproducing the datasets

20 Newsgroups:

```bat
python tools\make_dataset.py ^
  --per-group 20 --max-words 2500 ^
  --exclude "alt.atheism,soc.religion.christian,talk.politics.guns,talk.politics.mideast,talk.politics.misc,talk.religion.misc" ^
  --out data ^
  path\to\20news-bydate-train path\to\20news-bydate-test
```

Cranfield:

```bat
python tools\prepare_cranfield.py ^
  --xml evaluation\cranfield\cran.all.1400.xml ^
  --queries evaluation\cranfield\cran.qry.xml ^
  --qrels evaluation\cranfield\cranqrel.trec.txt ^
  --out evaluation\cranfield_ready
```

## 5. Integration into the merged project

The benchmark/evaluation drivers are **separate executables** so they do not
conflict with `main()`.  To expose them from the menu, the integrator can call
`benchmark_run()` after `index_build()`, and link `src/benchmark.c`.  The
evaluation driver is intentionally standalone because it uses a different
corpus (Cranfield) and a TF-IDF experiment.

Compiler used for all measurements: `gcc 6.3.0` (MinGW.org), `-std=gnu11 -O2
-Wall -Wextra`.
