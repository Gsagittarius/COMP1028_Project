#!/usr/bin/env python3
"""Build a 20 Newsgroups subset for the COMP1028 search engine.

Requirements: at least 50 plain-text documents and at least 100,000 words.
The script strips mail headers (keeping Subject), removes quoted lines and
signatures, and writes balanced per-newsgroup documents as doc_XXX.txt.

To keep this fast, only the largest --per-group files in each newsgroup are
parsed; the final selection is then made by measured word count.
"""
import argparse
import csv
import email.header
import os
import re
import sys

WORD_RE = re.compile(r"[A-Za-z0-9]+")
ATTR_RE = re.compile(r"^In article\s+<", re.IGNORECASE)
UU_RE = re.compile(r"^begin\s+\d{3}\s+")


def decode_subject(value):
    try:
        parts = email.header.decode_header(value)
        out = []
        for data, charset in parts:
            if isinstance(data, bytes):
                out.append(data.decode(charset or "latin-1", errors="replace"))
            else:
                out.append(data)
        return "".join(out).strip()
    except Exception:
        return value.strip()


def parse_article(path):
    raw = open(path, "rb").read()
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        text = raw.decode("latin-1", errors="replace")
    text = text.replace("\r\n", "\n").replace("\r", "\n")

    if "\n\n" in text:
        headers, body = text.split("\n\n", 1)
    else:
        headers, body = "", text

    subject = ""
    for line in headers.split("\n"):
        if line.lower().startswith("subject:"):
            subject = decode_subject(line.split(":", 1)[1].strip())
            break

    if UU_RE.search(body):
        return None

    kept = []
    for line in body.split("\n"):
        stripped = line.strip()
        if stripped.startswith(">"):
            continue
        if stripped == "--" or stripped.startswith("-- "):
            break
        if ATTR_RE.match(stripped):
            continue
        kept.append(line)

    body = "\n".join(kept)
    body = re.sub(r"\n{3,}", "\n\n", body).strip()
    content = (subject + "\n\n" + body).strip() if subject else body
    if len(WORD_RE.findall(content)) < 80:
        return None
    return content


def candidate_paths(source_dirs, per_group, exclude):
    """Return the largest per_group files of every newsgroup (by byte size)."""
    grouped = {}
    for source in source_dirs:
        for newsgroup in sorted(os.listdir(source)):
            if newsgroup in exclude:
                continue
            group_dir = os.path.join(source, newsgroup)
            if not os.path.isdir(group_dir):
                continue
            for name in os.listdir(group_dir):
                path = os.path.join(group_dir, name)
                if os.path.isfile(path):
                    grouped.setdefault(newsgroup, []).append(
                        (os.path.getsize(path), path))

    selected = []
    for newsgroup in sorted(grouped):
        files = sorted(grouped[newsgroup], reverse=True)[:per_group]
        selected.extend((newsgroup, path) for _, path in files)
    return selected


def cap_words(content, max_words):
    """Keep at most max_words tokens, ending at a word boundary."""
    if max_words <= 0:
        return content
    matches = list(WORD_RE.finditer(content))
    if len(matches) <= max_words:
        return content
    return content[:matches[max_words - 1].end()].rstrip() + "\n"


def collect(candidates, max_words):
    docs = []
    total = len(candidates)
    for index, (newsgroup, path) in enumerate(candidates, start=1):
        if index % 50 == 0:
            print("parsed %d/%d candidate files" % (index, total), flush=True)
        content = parse_article(path)
        if content is None:
            continue
        content = cap_words(content, max_words)
        docs.append({
            "group": newsgroup,
            "source": path,
            "text": content,
            "words": len(WORD_RE.findall(content)),
        })
    return docs


def selection_plan(docs, target_words, min_docs):
    by_group = {}
    for doc in docs:
        by_group.setdefault(doc["group"], []).append(doc)
    for group in by_group:
        by_group[group].sort(key=lambda d: d["words"], reverse=True)

    chosen = []
    total = 0
    rank = 0
    groups = sorted(by_group)
    while total < target_words or len(chosen) < min_docs:
        added = False
        for group in groups:
            if rank < len(by_group[group]):
                doc = by_group[group][rank]
                chosen.append(doc)
                total += doc["words"]
                added = True
                if total >= target_words and len(chosen) >= min_docs:
                    break
        if not added:
            break
        rank += 1
    return chosen, total


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", nargs="+", help="20news-bydate-train/test dirs")
    parser.add_argument("--out", default="data", help="output directory")
    parser.add_argument("--target", type=int, default=110000)
    parser.add_argument("--min-docs", type=int, default=50)
    parser.add_argument("--per-group", type=int, default=20)
    parser.add_argument("--max-words", type=int, default=2500,
                        help="cap each document at this many words (0 = no cap)")
    parser.add_argument("--exclude", default="",
                        help="comma-separated newsgroups to skip")
    parser.add_argument("--analyze", action="store_true")
    args = parser.parse_args()

    exclude = {g.strip() for g in args.exclude.split(",") if g.strip()}
    candidates = candidate_paths(args.source, args.per_group, exclude)
    print("candidate files:", len(candidates), flush=True)
    docs = collect(candidates, args.max_words)
    print("parsed documents:", len(docs), flush=True)
    if not docs:
        return 1

    by_group = {}
    for doc in docs:
        by_group.setdefault(doc["group"], []).append(doc)
    print("groups:", len(by_group), flush=True)
    for group in sorted(by_group):
        lengths = sorted((d["words"] for d in by_group[group]), reverse=True)
        print("%-28s n=%4d top=%5d avg=%5.1f" % (
            group, len(lengths), lengths[0],
            sum(lengths) / len(lengths)))

    chosen, total = selection_plan(docs, args.target, args.min_docs)
    print("selected documents:", len(chosen), "words:", total)
    print("per-group:", {
        g: sum(1 for d in chosen if d["group"] == g)
        for g in sorted(by_group)
    })

    if args.analyze:
        return 0

    os.makedirs(args.out, exist_ok=True)
    for old in os.listdir(args.out):
        if re.match(r"^doc_\d+\.txt$", old):
            os.remove(os.path.join(args.out, old))

    chosen.sort(key=lambda d: (d["group"], -d["words"]))
    rows = []
    for index, doc in enumerate(chosen, start=1):
        name = "doc_%03d.txt" % index
        path = os.path.join(args.out, name)
        with open(path, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(doc["text"].rstrip() + "\n")
        rows.append({
            "file": name,
            "newsgroup": doc["group"],
            "words": doc["words"],
            "source": os.path.relpath(
                doc["source"], os.path.commonpath(args.source)),
        })

    with open(os.path.join(args.out, "manifest.csv"), "w", encoding="utf-8",
              newline="") as handle:
        writer = csv.DictWriter(
            handle, fieldnames=["file", "newsgroup", "words", "source"])
        writer.writeheader()
        writer.writerows(rows)

    print("wrote", len(rows), "documents to", args.out)
    print("total words:", sum(r["words"] for r in rows))
    return 0


if __name__ == "__main__":
    sys.exit(main())
