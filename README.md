# COMP1028 Document Search & Information Retrieval System in C

Group coursework, Autumn 2026.

## Build (Windows, MinGW GCC)

Compile the ten core source files explicitly.  `d_search_output.c` was an exact
duplicate of `d_report.c` and has been removed to avoid duplicate symbols.

```bat
if not exist build mkdir build
gcc -std=gnu11 -O2 -Wall -Wextra -Iinclude -I. ^
    src\main.c src\file_loader.c src\tokenizer.c src\stopwords.c ^
    src\document_stats.c index.c persistence.c d_search.c d_report.c bridge.c ^
    -o build\search_engine.exe
```

Run from the repository root so that `data\` and `stopwords.txt` are found:

```bat
build\search_engine.exe
```

## Menu

1. Load Document Collection (`data\*.txt`)
2. Build Inverted Index
3. Show Collection / Index Statistics
4. Search (single- or multi-term query, configurable top-N)
5. View Document
6. Save Last Search Results (`report.csv`)
7. Save Index (`index.txt`)
8. Load Index (`index.txt`)
0. Exit

## Corpus

`data\` contains the 52-document, 111,874-word 20 Newsgroups subset described in
`DATASET.md` plus the three original demonstration files.  `data\manifest.csv`
records the newsgroup and word count of every delivered document.

Verify the dataset independently:

```bat
python tools\check_dataset.py data
```

## Benchmark and evaluation (Member E)

These are standalone tools; they do not add a second `main()` to the search
engine.

```bat
build_benchmark.bat .
build\benchmark.exe --data data --stopwords stopwords.txt --out results\benchmark_results.csv

build_evaluation.bat .
build\evaluation.exe --docs evaluation\cranfield_ready\docs ^
                     --queries evaluation\cranfield_ready\queries.txt ^
                     --qrels evaluation\cranfield_ready\qrels.txt ^
                     --stopwords stopwords.txt --scoring tfidf ^
                     --out results\evaluation_results_tfidf.csv
```

The Cranfield corpus is not committed (1,398 files); use
`tools/prepare_cranfield.py` and the URLs in `README_E.md` to rebuild it.

## Layout

```text
include/        public headers (document, tokenizer, stopwords, stats)
src/            main, loader, tokenizer, stopwords, stats, benchmark
index.c/.h      inverted index (C)
persistence.c   index save/load (C)
d_search.c      query matching, scoring, sorting (D)
d_report.c      printing and CSV output (D)
bridge.c/.h     callbacks between C and D (D)
data/           52-document corpus + 3 samples
tools/          dataset, benchmark and evaluation tools (E)
tests/          test plan (E)
results/        measured benchmark/evaluation output (E)
docs/           evidence log, AI usage log, upload notes (E)
```

## Known limitations

- Production scoring is raw term-frequency; the evaluation harness also
  implements TF-IDF cosine for comparison (see `E_REPORT_PACK.md` §7).
- `index_find_term()` walks a linked list of terms, so build time is
  `O(tokens × unique terms)`; the benchmark quantifies this.
- The stopword list contains 100 entries.
