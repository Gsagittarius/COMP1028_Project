# COMP1028 Dataset — 20 Newsgroups subset

Prepared for the Document Search & IR System coursework (Member E).

## Headline numbers

| Requirement | Required | This dataset |
|---|---|---|
| Documents | ≥ 50 | **52** |
| Total words | ≥ 100,000 | **111,874** |
| Average words/document | — | 2,151 |
| Shortest / longest | — | 763 / 2,500 |
| Newsgroups covered | — | 14 |

Every file is a real Usenet article from the **20 Newsgroups** dataset
(`20news-bydate`, train + test).  The text is plain UTF-8 with LF line endings.

## Source

- Dataset: 20 Newsgroups
- Download: <http://qwone.com/~jason/20Newsgroups/20news-bydate.tar.gz>
- Also mirrored by scikit-learn: `fetch_20newsgroups`
- The corpus is a standard public benchmark for text classification and IR
  experiments.  Articles remain the work of their original authors and are used
  here for non-commercial coursework only.

## Processing

1. Mail headers are removed.  The `Subject:` line is kept as the document title.
2. Quoted lines (`> ...`), `In article <...>` attribution lines and the
   `-- ` signature block are removed.
3. Binary/uuencoded posts and documents shorter than 80 words are discarded.
4. Each document is capped at **2,500 words** so that a single very long thread
   cannot dominate the corpus; the cap ends on a word boundary.
5. Files are written as `doc_001.txt` … `doc_052.txt`.

## Newsgroup distribution

| Newsgroup | Docs | Newsgroup | Docs |
|---|---:|---|---:|
| comp.graphics | 4 | rec.autos | 4 |
| comp.os.ms-windows.misc | 4 | rec.motorcycles | 4 |
| comp.sys.ibm.pc.hardware | 4 | rec.sport.baseball | 4 |
| comp.sys.mac.hardware | 4 | rec.sport.hockey | 4 |
| comp.windows.x | 4 | sci.crypt | 3 |
| misc.forsale | 4 | sci.electronics | 3 |
| | | sci.med | 3 |
| | | sci.space | 3 |

The six `talk.*` / `alt.atheism` / `soc.religion.christian` groups are excluded
so the demo corpus stays technical/recreational and does not put political or
religious arguments on screen.  This is a documented, deterministic choice; the
generator can include them with `--exclude ""` if the team prefers all 20 groups.

## How to use

Copy the 52 `.txt` files into the project's `data/` folder:

```bat
copy data\*.txt  C:\path\to\COMP1028_Project\data\
```

The loader reads every `*.txt` in `data/` and assigns document IDs at runtime.
The existing `doc01.txt`–`doc03.txt` can stay; the collection will then contain
55 documents.

`manifest.csv` records, for every file, its newsgroup, word count and original
path inside the 20 Newsgroups archive.  This is the evidence trail for the
report.

## Verification

```powershell
python tools\check_dataset.py data
```

Expected output:

```text
files: 52
words: 111874
minimum words in a file: 763
maximum words in a file: 2500
RESULT: PASS (>= 50 documents and >= 100000 words)
```

## Reproducing

```bat
python tools\make_dataset.py ^
  --per-group 20 --max-words 2500 ^
  --exclude "alt.atheism,soc.religion.christian,talk.politics.guns,talk.politics.mideast,talk.politics.misc,talk.religion.misc" ^
  --out data ^
  path\to\20news-bydate-train path\to\20news-bydate-test
```
