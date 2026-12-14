#!/usr/bin/env python3
"""Check the document-count and word-count requirements of the dataset."""
import os
import re
import sys

WORD_RE = re.compile(r"[A-Za-z0-9]+")


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else "data"
    files = sorted(f for f in os.listdir(folder) if f.endswith(".txt"))
    counts = []
    for name in files:
        with open(os.path.join(folder, name), encoding="utf-8",
                  errors="replace") as handle:
            counts.append(len(WORD_RE.findall(handle.read())))
    total = sum(counts)
    print("files:", len(files))
    print("words:", total)
    if counts:
        print("minimum words in a file:", min(counts))
        print("maximum words in a file:", max(counts))
    ok = len(files) >= 50 and total >= 100000
    print("RESULT:", "PASS" if ok else "FAIL",
          "(>= 50 documents and >= 100000 words)")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
