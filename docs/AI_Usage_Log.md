# AI Usage Log — Member E

**Project:** COMP1028 Document Search and IR System in C
**Member:** E
**Log period:** December 2026

The coursework permits AI-assisted work if it is disclosed and verified.  This
log records every task where AI assistance was used, what the AI produced, and
how the output was checked.  AI was **not** used to fabricate results: every
number in the report comes from a program run whose output/CSV is stored in the
repository.

---

## Summary

| # | Date | Task | AI assistance | Verification |
|---|---|---|---|---|
| 1 | 2026-12-14 | Dataset selection and cleaning | Generated the Python generator/validator from a written specification | Ran on the full 20NG archive; independent word count; `RESULT: PASS` |
| 2 | 2026-12-14 | Benchmark harness | Drafted the C benchmark and driver | Compiled with `-Wall -Wextra`; match counts of scan and index agree on all queries |
| 3 | 2026-12-14 | Cranfield evaluation | Drafted the qrels/queries parser and metric code | 225/225 query IDs mapped; spot-checked qrels against document content |
| 4 | 2026-12-14 | Query-ID bug | AI's first version mapped `<num>` directly | Detected by E via 152/225 intersection; corrected to positional IDs; documented |
| 5 | 2026-12-14 | Code review of loader/search | Suggested `strdup`, CRLF, leak and `%zu` fixes | Each fix compiled and/or was reproduced with a test case |
| 6 | 2026-12-14 | Report drafting | Drafted English sections 5–9 from the measured evidence | Numbers cross-checked against CSV/console; placeholders left where data pending |

---

## 1. Dataset generator

**Prompt (summary).** "Write a Python script that builds a 50+ document,
100,000+ word corpus from 20 Newsgroups: strip headers but keep Subject, remove
quoted lines and signatures, reject uuencoded and very short posts, cap each
document at 2,500 words, balance across newsgroups, write UTF-8 LF `.txt` files,
and emit a manifest and a validation script."

**AI output.** `tools/make_dataset.py`, `tools/check_dataset.py`, `DATASET.md`
draft.

**E's modifications / verification.**
- Added a fast candidate pre-filter (largest 20 files per group) because parsing
  all 18,846 articles took minutes.
- Added the `--exclude` option and excluded six political/religious groups after
  reviewing sample content.
- Ran the generator; verified 52 files and 111,874 words with an independent
  regex in `check_dataset.py`.
- Inspected several documents manually for header leakage and encoding.

**Status:** accepted and used.

---

## 2. Benchmark harness

**Prompt (summary).** "Write a benchmark module in C that compares a linear
scan over all documents with inverted-index lookup.  Generate common, rare and
multi-term queries from the index, run repeats, report average/P95/max latency,
throughput, build time and memory, and write a CSV.  It must not define `main`
so it can link with the project."

**AI output.** `src/benchmark.c`, `include/benchmark.h`,
`tools/benchmark_main.c`, build/run scripts.

**E's modifications / verification.**
- Adapted the query generator to skip stopwords and one-character tokens.
- Built it against the actual core modules; fixed `index.c` path detection so it
  works at the repository root or in `src/`.
- Ran it; checked that the linear and indexed methods return the same match count
  for every query (the code prints a warning if not).
- Kept the raw CSV; all numbers in the report are copied from it.

**Status:** accepted and used.

---

## 3. Cranfield evaluation

**Prompt (summary).** "Write a C evaluation driver that reads Cranfield
documents, a `qrels` file and a `queries` file, ranks documents by TF or TF-IDF
cosine, and reports Precision@5/10/20, Recall@5/10/20 and MRR, plus a per-query
CSV."

**AI output.** `tools/evaluation_main.c`, `tools/prepare_cranfield.py`.

**E's modifications / verification.**
- Fixed the XML parse error (multiple root `<doc>` elements) by wrapping the
  stream in a synthetic root.
- **Found and fixed an important AI mistake:** the first version used the topic
  `<num>` as the query ID.  Cranfield qrels use sequential IDs, so only 152 of
  225 queries matched and the metrics were meaningless.  E detected the low
  intersection, compared qrels for query 3 with the text of query 3, and changed
  the converter to positional IDs.  The corrected mapping is stored in
  `evaluation/cranfield_ready/query_map.csv`.
- Verified that qrels for query 3 (heat conduction in composite slabs) point to
  documents containing those terms.
- Ran both raw-TF and TF-IDF modes; results are in separate CSVs.

**Status:** accepted after correction.  The correction is documented in the
evidence log and in the report's evaluation section.

---

## 4. Code review of the integrated project

**Prompt (summary).** "Review these C modules for standard-C portability, memory
leaks, buffer overflows and Windows-specific runtime issues."

**AI output.** A list of findings (POSIX `strdup`, `%zu` on MinGW.org,
`ftell`/`fread` CRLF mismatch, unreadable-file leak, unbounded `scanf`, index
stopword inconsistency).

**E's verification.**
- Reproduced the `strdup` warning with `gcc -std=c11`.
- Built with `-Wall -Wextra`; confirmed the `%zu` warnings.
- Applied the loader fixes and re-ran the load with the 52-document corpus.
- Reported the index/statistics inconsistency to C rather than silently changing
  the index's public behaviour.

**Status:** fixes applied in E's branch / reported to the owner of each module.

---

## 5. Report drafting

**Prompt (summary).** "Turn the measured dataset, benchmark and evaluation
evidence into report sections 5–9, with tables, complexity analysis, threats to
validity and limitations.  Do not invent numbers."

**AI output.** `E_REPORT_PACK.md` draft.

**E's verification.**
- Every numeric cell is traceable to `results/benchmark_results.csv`,
  `results/evaluation_results*.csv` or a console log.
- Placeholders such as `{{P5}}` were left where the final run was not yet
  complete, to prevent accidental submission of stale numbers.
- Rewrote the evaluation discussion after the query-ID bug was found; the first
  draft's interpretation ("TF is weak") was wrong and was removed.

**Status:** draft integrated by E; final wording reviewed by E.

---

## Tools and models

- AI assistant accessed through the DeepSeek Harness coding environment.
- No AI model is part of the submitted search engine: the program uses only
  standard C and the project's own data structures.  This satisfies the
  coursework restriction on pre-trained models, LLM APIs and semantic-search
  services.
- AI was used for code generation, review and drafting only.

## Declaration

I confirm that:

1. every AI-assisted artefact listed above was executed, inspected and, where
   necessary, corrected by me;
2. the reported benchmark and evaluation numbers come from actual runs on the
   stated corpus and compiler, not from the AI;
3. the limitations and the query-ID bug are disclosed rather than hidden;
4. the final submission's AI usage is covered by this log.

Signed: ____________________  (Member E)  Date: 2026-12-14
