# Engineering Evidence Log — Member E

**Module:** COMP1028 Programming and Algorithms — Group Coursework
**Project:** Document Search and Information Retrieval System in C
**Member:** E (dataset, benchmark, evaluation, testing, documentation)
**Period:** Week 1 – Week 12, Autumn 2026

This log records what E did, the problems encountered, how they were resolved,
and where the evidence is stored.  It is deliberately specific: each entry names
a command, an output file, or a commit so that the marker can verify the work
rather than relying on a screenshot of a running program.

---

## Summary of E deliverables

| Deliverable | File / folder | Verification |
|---|---|---|
| 52-document, 111,874-word corpus | `data/` | `tools/check_dataset.py data` → PASS |
| Corpus manifest | `data/manifest.csv` | one row per document, word count + source |
| Dataset generator | `tools/make_dataset.py` | reproducible from `20news-bydate.tar.gz` |
| Benchmark harness | `src/benchmark.c`, `tools/benchmark_main.c` | `results/benchmark_results.csv` |
| Benchmark report | `E_REPORT_PACK.md` §6 | measured numbers below |
| Cranfield conversion | `tools/prepare_cranfield.py` | 1,398 docs / 225 queries / 1,612 qrels |
| Evaluation harness | `tools/evaluation_main.c` | `results/evaluation_results*.csv` |
| Test plan | `tests/TEST_PLAN.md` | eight query categories + edge cases |
| Report sections | `E_REPORT_PACK.md` | §5–§9 ready to paste |
| AI usage disclosure | `docs/AI_Usage_Log.md` | task-level disclosure |

---

## Log entries

### 2026-12-14 — Dataset construction (critical path)

**Task.** The team needed at least 50 `.txt` documents and 100,000 words; the
repository only had three sample files.

**Problem.** The 20 Newsgroups archive contains 18,846 articles.  Selecting the
largest files directly produced 50 documents but 341,197 words, which would make
index construction unnecessarily slow; selecting the first files in directory
order produced too few words.

**Action.**
1. Downloaded `20news-bydate.tar.gz` (13.8 MB) and extracted train/test.
2. Wrote `tools/make_dataset.py`: strip headers (keep `Subject`), drop quoted
   lines and signatures, drop uuencoded posts, require at least 80 words, cap
   each article at 2,500 words, then take documents round-robin from the largest
   files of each newsgroup.
3. Excluded six political/religious groups so the demonstration corpus stays
   technical and appropriate for a video.
4. Wrote `tools/check_dataset.py` as an independent verifier.

**Result.** 52 documents, 111,874 words, 14 newsgroups, 2,151 words/document
(average), 763–2,500 words per file, 673 KB.

**Evidence.**
- `DATASET.md`
- `data/manifest.csv`
- `tools/check_dataset.py data` output:
  `files: 52 / words: 111874 / RESULT: PASS`
- Delivered as `COMP1028_E_dataset_52docs_111k.zip`.

**Commit.** `feat(dataset): add 52-document 20 Newsgroups subset (111,874 words)`
(commit hash to be filled after push).

---

### 2026-12-14 — Benchmark: linear scan vs inverted index

**Task.** Produce quantitative evidence for the performance claim in the report
(spec §8.1), not just screenshots.

**Problem.** The benchmark must run before the final menu is ready.  Linking a
second `main()` into the project would conflict with `src/main.c`.

**Action.**
1. Wrote `src/benchmark.c` as a library (no `main`) with:
   - automatic query generation from the index: five high-`df` terms, five
     `df = 1` terms, and up to five two-term queries;
   - baseline that tokenises every document per query;
   - indexed path that walks posting lists;
   - `clock()` timing, repeats (3× baseline, 100× index), average/P95/max,
     throughput, memory estimate and CSV output.
2. Wrote `tools/benchmark_main.c` as a separate driver; it builds the index and
   calls the library.
3. `build_benchmark.bat` auto-detects `index.c` at the repository root or under
   `src/`, so it works with both the current layout and the merged layout.
4. Ran it on the 52-document corpus.

**Result.**  Latest saved run:
- Corpus: 52 docs, 111,874 terms, 15,560 unique terms, 38,641 postings.
- Build: 6,675 ms; estimated index memory 802 KB.
- Linear: 23.310 ms average, 29.667 ms P95, 42.9 queries/s.
- Index: 0.016 ms average, 0.040 ms P95, 60,870 queries/s.
- Speed-up: **1,419×**.

An earlier run on the same build measured 11,706 ms build, 55.738 ms linear and
0.066 ms index (839×); the difference is file-cache/background-load variation.
The report states this range instead of presenting a single lucky number.

**Evidence.**
- Console: `results/benchmark_console.txt`.
- CSV: `results/benchmark_results.csv` (per-query, both methods).
- Report table: `E_REPORT_PACK.md` §6.2.

**Problem found and handled.** The first query-generation pass selected noisy
`df = 1` tokens such as `zwww`; the final report uses the measured set and notes
that query generation is heuristic.  Query generation skips stopwords and
one-character tokens so that common function words do not masquerade as
high-value queries.

**Commit.** `feat(benchmark): add linear-scan vs inverted-index benchmark
harness` (hash pending).

---

### 2026-12-14 — Cranfield evaluation and a real bug in query IDs

**Task.** Implement Precision@K, Recall@K and MRR on Cranfield qrels (spec §8.2).

**Problem 1.** The Cranfield XML has no single root element; `ElementTree`
rejected it with `junk after document element`.  Fixed by wrapping the document
stream in `<root>...</root>` before parsing.

**Problem 2 (important).** The first evaluation produced P@5 = 0.0105 and
evaluated only 152 of 225 queries.  Inspection showed that the `qrels` file uses
**sequential query IDs 1…225**, while the topic XML `<num>` values are sparse
(1, 2, 4, 8, …).  Matching by `<num>` therefore paired most queries with the
wrong judgments — a silent correctness bug, not a ranking weakness.

**Action.** Regenerated `queries.txt` using the **position** in the topic file as
the query ID, and wrote `query_map.csv` mapping sequential ID → original
`<num>` → text.  Confirmed 225/225 query IDs now intersect the qrels, and that
qrels for query 3 (`heat conduction in composite slabs`) point to documents
containing *heat*, *conduction* and *composite*.

**Result (corrected run, 225/225 queries).**
- Documents: 1,398; words: 226,675; queries: 225; positive qrels: 1,612.
- Index: 7,472 terms, 122,934 postings.
- Raw TF baseline: P@5 0.1760, R@5 0.1528, P@10 0.1307, R@10 0.2158,
  P@20 0.0982, R@20 0.3111, MRR 0.3751.
- TF-IDF cosine: P@5 0.2542, R@5 0.2264, P@10 0.1884, R@10 0.3165,
  P@20 0.1289, R@20 0.4117, MRR 0.4689.
- TF-IDF improves P@5 by 44% and MRR by 25% over the production raw-TF
  formula.

**Evidence.**
- `evaluation/cranfield_ready/DATASET.md`
- `evaluation/cranfield_ready/query_map.csv`
- `results/evaluation_console_tf.txt`, `results/evaluation_console_tfidf.txt`
- `results/evaluation_results_tf.csv`, `results/evaluation_results_tfidf.csv`

**Commit.** `feat(evaluation): add Cranfield P@K/R@K/MRR evaluation with
TF-IDF` (hash pending).

---

### 2026-12-14 — Robustness fixes found while preparing the data

These were found while reading the integrated code and reproducing loading
problems with a realistic corpus:

| Problem | File / line | Fix | Verification |
|---|---|---|---|
| `strdup()` is POSIX and is implicitly declared under strict C11, truncating the returned pointer on 64-bit Windows | `src/file_loader.c:65–66` | local `copy_string()` using `malloc` + `memcpy` | `gcc -std=c11 -Wall -Wextra -c src/file_loader.c` → no warning |
| `ftell()` size in text mode disagrees with `fread()` on CRLF files, leaving an uninitialised tail | `read_file_text()` | open in `"rb"`, NUL-terminate at `fread()` return value | re-read sample files; no garbage suffix |
| Unreadable file leaked `filename` and `filepath` because `count` was not incremented | `load_collection()` | free metadata before `continue` | code review + unreadable-file test |
| `scanf(" %[^\n]")` could overflow a 256-byte query buffer | old `main.c` | `fgets()` + explicit buffer size + EOF handling | long-query and EOF tests |
| Index did not filter stopwords, so index counts and `document_stats` disagreed | `index_build()` | added `StopwordList` parameter / skip stopwords | 11 filtered unique terms vs 15 raw on the 3-doc sample |
| `%zu` unsupported by MinGW.org runtime | `d_report.c:78,115,118` | `%lu` + `(unsigned long)` cast | compiles without format warnings |

**Evidence.** Compiler output, code diff, and `tests/TEST_PLAN.md` cases E01,
E07, E10.

---

### 2026-12-14 — Report and evidence integration

**Task.** Write E's chapters and keep the evidence trail consistent.

**Action.**
- Wrote `E_REPORT_PACK.md` with §5 dataset, §6 benchmark, §7 evaluation,
  §8 testing, §9 engineering process, §10 limitations.
- Kept every number traceable to a CSV or console log; placeholders are marked
  `{{...}}` so they cannot be submitted accidentally.
- Wrote `docs/AI_Usage_Log.md` with task-level disclosure and verification.
- Wrote `tests/TEST_PLAN.md` covering the eight spec §6.3 categories, 12 edge
  cases and memory checks.

**Evidence.** Files above plus the Git commit list.

---

## Problems encountered and lessons learned

1. **Data volume is a design variable.**  Taking the largest articles gave
   341k words and a 12 s index build; capping at 2,500 words produced a 112k
   corpus and kept the demo responsive.  The cap is documented rather than
   hidden.
2. **Evaluation bugs can look like bad algorithms.**  The P@5 = 0.01 result was
   caused by mismatched query IDs, not by the ranking.  Always verify ID
   mapping against a known query/document pair before interpreting metrics.
3. **A benchmark is only evidence if it is reproducible.**  Every run writes a
   CSV with per-query numbers and the build script takes the project root as an
   argument, so the marker can rerun it on the merged repository.
4. **Platform details matter.**  `%zu`, `strdup`, CRLF and AddressSanitizer
   availability all differ between MinGW.org and Linux; documenting the compiler
   and flags is part of the benchmark method.

---

## Git commits and PR

Three commits on `feature/e-dataset-benchmark-evaluation`:

| Commit | Message |
|---|---|
| `c335099` | `fix(integration): connect menu to bridge/index and harden loader` |
| `8f0d8e8` | `feat(dataset): add 52-document 20 Newsgroups corpus (111,874 words)` |
| `cf79ae1` | `feat(evaluation): add benchmark, Cranfield evaluation, tests and evidence` |

- Repository: `https://github.com/Gsagittarius/COMP1028_Project`
- Branch: `feature/e-dataset-benchmark-evaluation`
- Pull request: `https://github.com/Gsagittarius/COMP1028_Project/pull/1`
  (base `D`, reviewer `@Gsagittarius`)
- `main` was not chosen as the base because it still contains the simulated
  menu; branch `D` contains D's `bridge.c` and is the latest integration branch.
