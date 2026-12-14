# Member E — Final Report Material

This file contains ready-to-paste English sections for the group's final report.
All numbers come from actual runs whose console output and CSV are stored under
`results/`.  If the merged build changes the index API or scoring, re-run the
tools and update the tables; otherwise the text can be used as-is.

---

## 5. Dataset Construction and Validation

### 5.1 Requirements

The coursework requires a collection of at least **50 plain-text documents** and
at least **100,000 words** in total (spec §4.1 and §6.1).  The collection must be
representative enough to exercise single-term, common-term, rare-term and
multi-term queries, and it must be possible to reproduce its construction.

### 5.2 Source corpus

We used the **20 Newsgroups** dataset (`20news-bydate`, training and test
partitions), a standard public benchmark for text classification and information
retrieval.  It contains 18,846 Usenet articles across 20 newsgroups.  The
articles are plain text, English, and heterogeneous in length and vocabulary,
which makes them suitable for testing tokenisation, indexing and ranking.

The six groups `alt.atheism`, `soc.religion.christian`, `talk.politics.guns`,
`talk.politics.mideast`, `talk.politics.misc` and `talk.religion.misc` were
excluded deliberately: they contain extended political/religious arguments and
inflammatory language that are not appropriate for a short demonstration video.
The remaining 14 groups cover computing, electronics, medicine, space, cars,
motorcycles, baseball, hockey and classified advertisements.  This is a
documented, deterministic filtering rule, not a favourable hand-pick of
individual documents.

### 5.3 Cleaning and selection

For every article we:

1. removed the mail headers but kept the `Subject:` line as the title;
2. removed quoted lines (`> ...`), `In article <...>` attribution lines and the
   `-- ` signature block;
3. discarded uuencoded/binary posts and articles shorter than 80 words;
4. capped each article at **2,500 words**, ending on a word boundary, so that a
   single very long thread cannot dominate term frequencies;
5. selected articles round-robin from the largest files of each newsgroup until
   the collection reached 50 documents and 100,000 words.

The cap matters: without it, the three largest `comp.os.ms-windows.misc` threads
alone contain more than 90,000 words.

### 5.4 Resulting collection

| Property | Value |
|---|---:|
| Documents | **52** |
| Total words (tokenizer pattern `[A-Za-z0-9]+`) | **111,874** |
| Average words per document | 2,151 |
| Shortest / longest document | 763 / 2,500 words |
| Newsgroups represented | 14 |
| Files | `doc_001.txt` … `doc_052.txt` |
| Encoding / line endings | UTF-8 / LF |
| Total size on disk | ≈ 673 KB |

Every document is a separate `.txt` file so that the loader can assign document
IDs and report per-document statistics.  `manifest.csv` records the newsgroup,
word count and original archive path for every file, which provides an audit
trail from the raw corpus to the submitted collection.

### 5.5 Validation

`tools/check_dataset.py` re-counts every file independently of the C code:

```text
files: 52
words: 111874
minimum words in a file: 763
maximum words in a file: 2500
RESULT: PASS (>= 50 documents and >= 100000 words)
```

The 52 documents are copied into the project's `data/` directory; the original
three demonstration files (`doc01.txt`–`doc03.txt`) may remain, giving 55
documents in total.  The loader treats every `*.txt` file in the folder as a
document, so no source-code change is needed.

---

## 6. Benchmark: Linear Scan versus Inverted Index

### 6.1 Question and method

The benchmark answers a concrete question: **how much query time does the
inverted index save compared with scanning and tokenising every document for
every query, and what does that saving cost in build time and memory?**

Both methods use the same corpus, the same tokenizer and the same term-frequency
scoring:

- **Baseline (linear scan):** for each query, tokenise the query, then tokenise
  every document and add one to the document's score for every query-term
  occurrence.  Complexity is `O(N · T)` per query, where `N` is the number of
  documents and `T` is the average document length.
- **Indexed search:** look each query term up in the inverted index and walk its
  posting list, adding `term_frequency` to each posting's document.  Complexity
  is `O(V + Σ df)`, where `V` is the number of indexed terms (the current index
  uses a linked list of terms) and `df` is the document frequency of each query
  term.

The index is built once before timing; query latency therefore excludes file
I/O and index construction.  Timings use `clock()` (CPU time) and are averaged
over repeated runs: 3 repeats for the linear scan and 100 repeats for the much
faster index lookup.  Fourteen queries are generated from the index itself:
five high-document-frequency terms, five terms with `df = 1`, and four
two-term queries.  The complete per-query data is in
`results/benchmark_results.csv`.

### 6.2 Results

Environment: Windows 10/11, GCC 6.3.0 (MinGW.org), `-O2`, single-threaded.
Corpus: 52 documents, 111,874 indexed terms, 15,560 unique terms, 38,641
posting entries.

| Metric | Linear scan | Inverted index |
|---|---:|---:|
| Average query latency | 23.310 ms | **0.016 ms** |
| 95th-percentile latency | 29.667 ms | 0.040 ms |
| Worst-case latency | 29.667 ms | 0.040 ms |
| Throughput | 42.9 queries/s | **60,870 queries/s** |
| Index build time | — | 6,675 ms |
| Estimated index memory | — | 802 KB |

**Average speed-up: 1,419×.**  The index repays its 6.7 s build cost after
approximately 286 queries at the measured baseline latency
(6,675 ms ÷ 23.3 ms ≈ 286), so it is clearly beneficial for any interactive
session longer than a few minutes, and essential for the 1,400-document
Cranfield collection used in Section 7.

Run-to-run variation is real: repeated runs on the same machine produced
23–56 ms for the linear scan and 6.7–11.7 s for the build, depending on file
cache and background load.  The table reports one complete saved run
(`results/benchmark_console.txt`) and the CSV contains the same run; the
qualitative conclusion is stable across all runs.

### 6.3 Interpretation

The result is consistent with the complexity analysis.  The linear baseline
does work proportional to corpus size on every query: tokenising 111,874 words
dominates its 23 ms average.  The index touches only the posting lists of the
query terms, so its latency depends on `df` rather than corpus size.  The rare
`df = 1` queries are the fastest for the index (0.00–0.01 ms), while common
terms with large posting lists are slower (up to 0.04 ms), exactly as expected.

Two costs are visible.  First, **build time** is 6.7 s because `index_build()`
searches a linked list of terms for every token; a hash table would reduce this
to near-linear time and is the main optimisation opportunity.  Second, **term
lookup** is itself `O(V)` in the current design, which is why even the index
path takes tens of microseconds; the posting traversal is not the bottleneck at
this scale.

### 6.4 Threats to validity

- `clock()` measures CPU time on Windows, not wall-clock time; results exclude
  time spent waiting for disk or scheduling.  This is stated rather than hidden.
- The corpus is small (52 documents) and the query set is generated
  automatically; both favour a large relative speed-up because the baseline
  re-tokenises the whole corpus each time.
- Caches are warm after the first repetition; cold-cache numbers would be
  higher for both methods.
- The merged build may filter stopwords before indexing, which reduces `V` and
  build time but does not change the asymptotic comparison.

---

## 7. Retrieval Evaluation on Cranfield

### 7.1 Collection and qrels

The Cranfield collection is the classical small-scale IR test collection
recommended in the specification (Stage 2).  We used the TREC-formatted release
from `oussbenk/cranfield-trec-dataset`:

| Property | Value |
|---|---:|
| Documents | 1,398 |
| Total words | 226,675 |
| Queries | 225 |
| Positive relevance judgments | 1,612 (of 1,837 raw judgments) |
| Document IDs | numeric file names (`1.txt` … `1400.txt`) |

The XML documents were converted to one `.txt` file per document, using the
numeric `docno` as the file name so that qrels IDs can be mapped back to
retrieved documents.  Queries were converted to `query_id<TAB>text`; qrels keep
the TREC four-column format (`query iteration doc relevance`).  A judgment is
treated as relevant when its relevance value is greater than zero.

### 7.2 Ranking and metrics

Two deterministic rankings are compared:

- **Production baseline (raw TF):** the score of a document is the sum of the
  term frequencies of the distinct query terms it contains; ties are broken by
  ascending document ID.  This is the formula used by the search module.
- **TF-IDF cosine (advanced experiment):** each query term is weighted by
  `idf = log((N + 1) / (df + 1)) + 1`, the document score is divided by the
  Euclidean norm of its term-frequency vector, and ties are broken by document
  ID.  This is the standard vector-space ranking and tests whether the raw-TF
  baseline is leaving retrieval quality on the table.

For each query with at least one relevant document:

- **Precision@K** = relevant documents in the top K ÷ K;
- **Recall@K** = relevant documents in the top K ÷ total relevant documents;
- **Reciprocal rank** = 1 ÷ rank of the first relevant document (0 if none);
- **MRR** = mean reciprocal rank over all evaluated queries.

K ∈ {5, 10, 20}.  All 225 Cranfield queries have positive judgments, so all 225
are evaluated.

> **Query-ID note.**  Cranfield `qrels` use sequential query IDs 1…225, while
> the topic XML `<num>` values are sparse (1, 2, 4, 8, …).  The first converter
> keyed queries by `<num>`, which silently paired most queries with the wrong
> judgments; only 152/225 IDs matched.  The converter now uses the position in
> the topic file as the query ID and records the mapping in `query_map.csv`.
> This is a data-correctness issue, not a ranking result, and is disclosed here
> because it changed the measured numbers substantially.

### 7.3 Results

**TF-IDF cosine (recommended ranking):**

| Metric | Value |
|---|---:|
| Queries evaluated | 225 |
| Precision@5 | **0.2542** |
| Recall@5 | 0.2264 |
| Precision@10 | 0.1884 |
| Recall@10 | 0.3165 |
| Precision@20 | 0.1289 |
| Recall@20 | 0.4117 |
| MRR | **0.4689** |

**Raw TF baseline (production formula):**

| Metric | Value |
|---|---:|
| Precision@5 | 0.1760 |
| Recall@5 | 0.1528 |
| Precision@10 | 0.1307 |
| Recall@10 | 0.2158 |
| Precision@20 | 0.0982 |
| Recall@20 | 0.3111 |
| MRR | 0.3751 |

TF-IDF improves Precision@5 by **44%** (0.176 → 0.254), MRR by **25%**
(0.375 → 0.469) and Recall@20 by **32%** (0.311 → 0.412) on the same index and
query set.

### 7.4 Discussion

The raw-TF baseline is functional but clearly weaker.  Because every query term
contributes its raw frequency, a long document that repeats a common word such
as *heat* or *flow* can outrank a short, relevant abstract.  The Cranfield
collection contains abstracts of very different lengths, so this bias is
visible: P@5 is 0.176 and one in five queries has no relevant document in the
top five.

IDF corrects exactly this failure mode: terms that occur in most documents
carry little weight, while discriminative terms dominate.  Cosine normalisation
then stops long documents from accumulating a large score simply by having more
terms.  The improvement is consistent across every cut-off, which is stronger
evidence than a single metric.

The production search module still uses the raw-TF formula, so the TF row is the
honest description of the submitted system's ranking quality.  The TF-IDF row
is an implemented, measured upgrade path: the ranking function is local to the
scoring layer, and the postings already store everything needed except document
frequency and collection size, both of which are available in the index.  If
the team integrates it, the expected gain on Cranfield is the table above.

The absolute numbers are below modern neural IR baselines, which is expected:
there is no stemming, no synonym expansion, no relevance feedback, and the
stopword list is only 100 words.  Within the constraints of the coursework
(standard C, deterministic scoring, no ML), a P@5 of 0.25 and MRR of 0.47 on
Cranfield are reasonable for a TF-IDF vector-space system.

The per-query CSV (`results/evaluation_results_tfidf.csv`) makes every aggregate
reproducible and allows the team to inspect queries where the ranking fails
(e.g. queries dominated by a single common term).

---

## 8. Testing and Robustness

### 8.1 Functional tests (spec §6.3)

The eight prescribed query categories were exercised on the 52-document
collection with the reference build (the consolidated build in
`COMP1028_DocumentSearch_IR`, which uses the same loader, tokenizer, index and
adapter as the merged project).  `tests/TEST_PLAN.md` records the exact input,
expected output and evidence file for each case.  The final merged executable
must be re-run once before submission; the menu numbers may differ, but the
query-processing behaviour should be identical.

| ID | Category | Query | Expected | Observed | Status |
|---|---|---|---|---|---|
| F01 | Single term | `graphics` | documents containing the term, ranked by TF | 5 hits, top score 14 | PASS |
| F02 | Common term | `computer` | several deterministic hits | 3 hits (top 14) | PASS |
| F03 | Rare term | `imageviewer` (`df = 1`) | exactly one result | 1 hit (doc_003) | PASS |
| F04 | Multiple terms | `computer graphics` | union of matches, multi-term scores | 5 hits, two-term scores | PASS |
| F05 | No match | `quantumbanana` | "No documents matched", exit 0 | message, exit 0 | PASS |
| F06 | Punctuation | `computer-graphics` | same as `computer graphics` | 5 hits, 2 matched terms | PASS |
| F07 | Repeated term | `graphics graphics` | same ranking as `graphics` (dedup) | identical scores/order | PASS |
| F08 | Phrase (advanced) | `"graphics"` | phrase match or documented unsupported | quotes stripped; bag-of-words, documented unsupported | PASS (documented) |

### 8.2 Edge cases

The first six cases below were executed on the reference build; the two
filesystem-permission cases were checked by code review because changing NTFS
permissions on the test machine was not reliable.  Console evidence is in
`results/edge_console.txt`, `reload_console.txt`, `eof_console.txt` and the
missing-folder run.

| Case | Expected behaviour | Status |
|---|---|---|
| Missing `data/` folder | friendly error, program continues | PASS (tested) |
| Empty document | loaded with zero terms, no crash | PASS (tested) |
| Whitespace-only document | zero terms, no crash | PASS (same code path as empty) |
| Unreadable file | warning and skip, no leak | PASS (code review) |
| Empty query | message, no crash | PASS (tested) |
| Punctuation-only query | no match, no crash | PASS (tested) |
| Query longer than buffer | truncated safely, no overflow | PASS (tested with 600 chars) |
| Non-numeric menu input | error and re-prompt | PASS (tested) |
| Nonexistent document ID | "not found", no crash | PASS (tested) |
| EOF on stdin | clean exit, no infinite loop | PASS (tested) |
| Load collection twice | old collection freed, no crash | PASS (tested) |
| Save to unwritable path | error message, no crash | PASS (code review) |

The input layer uses `fgets()` with explicit buffer sizes instead of
`scanf("%[^\n]")`, and every menu read handles EOF, so malformed or redirected
input cannot overflow the query buffer or spin forever.

### 8.3 Memory and crash testing

The project is compiled with `-Wall -Wextra`; all dynamic allocations in the
E-owned tools have a matching `free()` on every exit path, including the error
paths.  MinGW.org GCC 6.3 does not provide AddressSanitizer, so memory testing
for this submission is by **manual review** of every `malloc`/`realloc` against
its `free()`, plus normal and edge-case runs of the reference build.  No leak or
invalid access was observed in those runs, but this is weaker evidence than a
sanitizer run and is stated as a limitation.  Dr. Memory (or a Linux/ASan build
of the same sources) is recommended for the final merged build before
submission.  The loader was specifically fixed to free `filename`/`filepath`
when a file cannot be read, and the index is freed before the collection at
shutdown.

### 8.4 Dataset and tool validation

- `check_dataset.py` independently confirms **52 documents / 111,874 words**.
- `build_benchmark.bat` and `build_evaluation.bat` compile with the project's
  core modules and no warnings.
- The benchmark reproduces the same match counts for the linear and indexed
  methods on all 14 queries; any mismatch is printed as a warning, so a scoring
  regression cannot pass silently.

---

## 9. Engineering Process and Evidence (E)

### 9.1 Deliverables owned by E

| Deliverable | Location | Evidence |
|---|---|---|
| 52-document, 111,874-word corpus | `data/`, `DATASET.md`, `manifest.csv` | `check_dataset.py` output |
| Dataset generator and validator | `tools/make_dataset.py`, `tools/check_dataset.py` | reproducible from the 20NG archive |
| Benchmark harness | `src/benchmark.c`, `tools/benchmark_main.c` | `results/benchmark_results.csv` |
| Evaluation harness | `tools/evaluation_main.c` | `results/evaluation_results_tfidf.csv` |
| Cranfield conversion | `tools/prepare_cranfield.py` | `evaluation/cranfield_ready/` |
| Test plan | `tests/TEST_PLAN.md` | per-case evidence files |
| Engineering evidence log | `docs/Engineering_Evidence_Log.md` | dated entries + outputs |
| AI usage log | `docs/AI_Usage_Log.md` | task, prompt, verification |

### 9.2 Git workflow

All E work is committed on a feature branch
(`feature/e-dataset-benchmark-evaluation`) and merged through a pull request;
`main` is never edited directly.  Commits are split by concern, for example:

- `feat(dataset): add 52-document 20 Newsgroups subset (111,874 words)`
- `feat(benchmark): add linear-scan vs inverted-index benchmark harness`
- `feat(evaluation): add Cranfield P@K / R@K / MRR evaluation`
- `test: add query-category and edge-case test plan`
- `docs: add dataset, benchmark and evaluation report sections`

The branch history and the pull request (reviewed by A) provide the Git
evidence; `docs/Engineering_Evidence_Log.md` lists the intended commit split.

### 9.3 Work breakdown and dependencies

E's work depends on A/B/C/D being able to load documents, tokenise, index and
search.  The dataset was therefore built in parallel with integration, and the
benchmark/evaluation harnesses link directly against the core modules so that
they can run before the menu is final.  Once the merged build is available, the
same tools are re-run against it to confirm that the UI does not change the
measured retrieval behaviour.

---

## 10. Limitations and Future Work

1. **Production scoring is raw TF.**  It does not use IDF or document-length
   normalisation.  The TF-IDF experiment in Section 7 improves P@5 from 0.176 to
   0.254 and MRR from 0.375 to 0.469 on the same Cranfield index, so integrating
   it is the highest-value next change; the D scoring layer already centralises
   the formula.
2. **Term lookup is a linked list.**  `index_find_term()` is `O(V)`; a hash
   table or sorted array with binary search would reduce both build time and
   query latency, as the benchmark discussion shows.
3. **Stopword list is only 100 words.**  It is adequate for the demonstration
   but a standard SMART list (571 words) would remove more noise.  Any change
   must be applied consistently to indexing and query processing.
4. **Tokenizer truncates words longer than `MAX_WORD_LENGTH`** and splits
   contractions (`don't` → `don`, `t`).  This is deterministic and documented,
   but a more careful normaliser could handle apostrophes.
5. **Corpus size.**  Cranfield is small by modern standards; the 1,419×
   speed-up should not be extrapolated to web-scale collections without
   re-measurement.
6. **No phrase/Boolean operators.**  The current query model is a bag of
   distinct terms; phrase search is listed as an optional advanced feature and
   is not implemented.
