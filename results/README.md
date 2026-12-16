# Results and evidence

All numbers in `E_REPORT_PACK.md` come from these files.

## Benchmark — 52-document corpus

- `benchmark_console.txt` — full console output of the saved run.
- `benchmark_results.csv` — one row per query per method (`linear` / `index`).

Saved run:

| Metric | Linear scan | Inverted index |
|---|---:|---:|
| Average latency | 23.310 ms | 0.016 ms |
| P95 latency | 29.667 ms | 0.040 ms |
| Throughput | 42.9 q/s | 60,870 q/s |
| Build time | — | 6,675 ms |
| Index size | — | 15,560 terms / 38,641 postings / 802 KB |

Speed-up: 1,419×.  An earlier run measured 55.738 ms / 0.066 ms (839×);
run-to-run variation is discussed in the report.

## Evaluation — Cranfield

- `evaluation_console_tf.txt` — raw-TF run.
- `evaluation_results_tf.csv` — per-query raw-TF metrics.
- `evaluation_console_tfidf.txt` — TF-IDF cosine run.
- `evaluation_results_tfidf.csv` — per-query TF-IDF metrics.

| Metric | Raw TF | TF-IDF cosine |
|---|---:|---:|
| Precision@5 | 0.1760 | **0.2542** |
| Recall@5 | 0.1528 | 0.2264 |
| Precision@10 | 0.1307 | 0.1884 |
| Recall@10 | 0.2158 | 0.3165 |
| Precision@20 | 0.0982 | 0.1289 |
| Recall@20 | 0.3111 | 0.4117 |
| MRR | 0.3751 | **0.4689** |

225 queries, 1,398 documents, 1,612 positive relevance judgments.

## End-to-end reference build

- `integrated_console.txt` — menu 1 → 2 → four searches → save CSV → exit.
- `query_extra_console.txt` — common term and quoted query.
- `rare_console.txt` — `df = 1` query.
- `edge_console.txt` — empty query, punctuation-only, 600-character query,
  non-numeric menu input.
- `reload_console.txt` — load twice, view document.
- `eof_console.txt` — stdin closed at the menu.
- `index_io_console.txt` — save index, load index, statistics.

These were produced with the reference build in
`C:\Users\User\Desktop\COMP1028_DocumentSearch_IR` (same loader, tokenizer,
index and adapter modules).  Re-run the same inputs against the final merged
executable before submission; see `tests/TEST_PLAN.md`.
