# Test Plan — Final System

**Owner:** Member E
**Build under test:** merged `COMP1028_Project` (fill commit hash / date)
**Corpus:** `data/` with 52 documents + original 3 samples (55 documents)
**Environment:** Windows 10/11, GCC 6.3.0 (MinGW.org), `-std=gnu11`

Status values: `TODO`, `PASS`, `FAIL`, `BLOCKED`.
Evidence: save console output to `tests/evidence/<ID>.txt` and screenshots to
`tests/evidence/<ID>.png`.

## 1. Eight query categories (spec §6.3)

Prerequisite: menu 1 loads the collection, menu 2 builds the index.

| ID | Category | Query | Expected result | Actual | Status |
|---|---|---|---|---|---|
| F01 | Single term | `graphics` | documents containing "graphics", ranked by score | | TODO |
| F02 | Common term | `computer` | many matches; deterministic order | | TODO |
| F03 | Rare term | choose a `df = 1` word | 0 or 1 result, no crash | | TODO |
| F04 | Multiple terms | `computer graphics` | union of matches, multi-term scores | | TODO |
| F05 | No match | `quantumbanana` | "No documents matched", exit code 0 | | TODO |
| F06 | Punctuation | `computer-graphics` | same as `computer graphics` | | TODO |
| F07 | Repeated term | `graphics graphics` | same ranking as `graphics` (dedup) | | TODO |
| F08 | Phrase (optional) | `"computer graphics"` | phrase match or documented unsupported | | TODO |

Ranking checks:

| ID | Check | Expected | Status |
|---|---|---|---|
| R01 | Descending score | `score[i] >= score[i+1]` for all adjacent pairs | TODO |
| R02 | Tie-break | equal scores ordered by ascending document ID | TODO |
| R03 | Top-N | top 5 / top 10 truncates correctly; 0 means all | TODO |
| R04 | Duplicate query terms | `graphics graphics` does not double the score | TODO |
| R05 | Empty query | message, no crash, returns to menu | TODO |

## 2. Edge and robustness cases

| ID | Case | How to reproduce | Expected | Status |
|---|---|---|---|---|
| E01 | Missing `data/` | rename the folder, choose menu 1 | friendly error, no crash | TODO |
| E02 | Empty document | add a 0-byte `doc_empty.txt` | loaded with 0 terms or skipped, no crash | TODO |
| E03 | Whitespace-only document | spaces/newlines only | 0 terms, no crash | TODO |
| E04 | Unreadable file | deny read permission / lock file | warning + skip, no leak | TODO |
| E05 | Empty query | press Enter at the query prompt | documented behaviour, no crash | TODO |
| E06 | Punctuation-only query | `!!! ??? ---` | no match, no crash | TODO |
| E07 | Long query | > 511 characters | truncated safely, no overflow | TODO |
| E08 | Non-numeric menu input | `abc` at the menu | error + re-prompt | TODO |
| E09 | Invalid document ID | `-1`, `999999` | "not found", no crash | TODO |
| E10 | EOF on stdin | Ctrl+Z then Enter | clean exit, no infinite loop | TODO |
| E11 | Load twice | menu 1 twice | old collection/index freed, no crash | TODO |
| E12 | Save to unwritable path | read-only folder / invalid path | error message, no crash | TODO |
| E13 | Repeated spaces | `computer    graphics` | same as single space | TODO |
| E14 | Case folding | `COMPUTER Graphics` | same as lowercase | TODO |
| E15 | Non-ASCII bytes | Latin-1 / random bytes in a doc | no crash; documented behaviour | TODO |
| E16 | 52-doc corpus | `data/` with the delivered files | loads 52 docs; ≥100k words; index builds | TODO |

## 3. Memory / undefined behaviour

MinGW.org GCC 6.3 has no AddressSanitizer.  Use Dr. Memory or manual review.

| ID | Check | Tool | Expected | Status |
|---|---|---|---|---|
| M01 | Load + exit | Dr. Memory | no leaks, no invalid access | TODO |
| M02 | Load + build index + exit | Dr. Memory | all terms/postings freed | TODO |
| M03 | 20 searches + exit | Dr. Memory | results freed each time | TODO |
| M04 | Save + load index | Dr. Memory | no leak on success/failure | TODO |
| M05 | Unreadable file | Dr. Memory | no filename/filepath leak | TODO |
| M06 | Corrupt `index.txt` | hand-edit the file | load fails cleanly, no partial leak | TODO |

## 4. Dataset and tool checks (already executed)

| ID | Check | Command | Result | Status |
|---|---|---|---|---|
| D01 | 52 documents, ≥100k words | `python tools/check_dataset.py data` | 52 / 111,874 | PASS |
| D02 | Benchmark builds | `build_benchmark.bat` | compile OK | PASS |
| D03 | Benchmark matches scan vs index | `build\benchmark.exe ...` | 14/14 queries same match count | PASS |
| D04 | Cranfield converter | `python tools/prepare_cranfield.py ...` | 1,398 docs / 225 queries / 1,612 qrels | PASS |
| D05 | Evaluation query mapping | compare `query_map.csv` / `qrels.txt` | 225/225 IDs intersect | PASS |
| D06 | Evaluation builds | `build_evaluation.bat` | compile OK | PASS |

## 5. Sign-off

| Item | Owner | Done |
|---|---|---|
| F01–F05 pass on merged build | E | ☐ |
| E01–E10 pass | E | ☐ |
| 30-minute random-input session without crash | E | ☐ |
| Benchmark numbers reproduced on merged build | E | ☐ |
| Evaluation numbers reproduced | E | ☐ |
| Evidence log updated | E | ☐ |
