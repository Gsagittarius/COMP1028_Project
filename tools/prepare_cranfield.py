#!/usr/bin/env python3
"""Convert the Cranfield TREC-XML files into plain text for the C engine.

Outputs (under --out):
  docs/<docno>.txt      one document per file, file name = qrels doc id
  queries.txt           "query_id<TAB>query text"
  qrels.txt             TREC four-column qrels
  DATASET.md            source + statistics
"""
import argparse
import os
import re
import shutil
import sys
import xml.etree.ElementTree as ET

WORD_RE = re.compile(r"[A-Za-z0-9]+")


def clean(value):
    if value is None:
        return ""
    return " ".join(value.split())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--xml", required=True, help="cran.all.1400.xml")
    parser.add_argument("--queries", required=True, help="cran.qry.xml")
    parser.add_argument("--qrels", required=True, help="cranqrel.trec.txt")
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    out_docs = os.path.join(args.out, "docs")
    os.makedirs(out_docs, exist_ok=True)
    for name in os.listdir(out_docs):
        if name.endswith(".txt"):
            os.remove(os.path.join(out_docs, name))

    tree_data = open(args.xml, encoding="utf-8", errors="replace").read()
    tree_data = re.sub(r"^\s*<\?xml[^>]*\?>", "", tree_data)
    root = ET.fromstring("<root>" + tree_data + "</root>")
    docs = 0
    total_words = 0
    for doc in root.findall("doc"):
        docno = clean(doc.findtext("docno"))
        title = clean(doc.findtext("title"))
        text = clean(doc.findtext("text"))
        if not docno or not docno.isdigit():
            continue
        content = text if text else title
        if not content:
            continue
        with open(os.path.join(out_docs, docno + ".txt"), "w",
                  encoding="utf-8", newline="\n") as handle:
            handle.write(content + "\n")
        docs += 1
        total_words += len(WORD_RE.findall(content))

    queries_tree = ET.parse(args.queries)
    queries = []
    mapping = []
    for index, top in enumerate(queries_tree.getroot().findall("top"), start=1):
        num = clean(top.findtext("num"))
        text = clean(top.findtext("title"))
        if text:
            # The qrels use sequential query IDs 1..N, while the topic <num>
            # values contain gaps.  Use the position as the query ID and keep
            # the original number in a mapping file.
            queries.append((index, text))
            mapping.append((index, num, text))
    with open(os.path.join(args.out, "queries.txt"), "w",
              encoding="utf-8", newline="\n") as handle:
        for num, text in queries:
            handle.write(str(num) + "\t" + text + "\n")
    with open(os.path.join(args.out, "query_map.csv"), "w",
              encoding="utf-8", newline="") as handle:
        handle.write("query_id,original_topic_num,text\n")
        for index, original, text in mapping:
            handle.write('%d,%s,"%s"\n' % (index, original, text.replace('"', "'")))

    shutil.copyfile(args.qrels, os.path.join(args.out, "qrels.txt"))

    qrels = []
    for line in open(os.path.join(args.out, "qrels.txt"),
                     encoding="utf-8", errors="replace"):
        fields = line.split()
        if len(fields) == 4 and all(f.lstrip("-").isdigit() for f in fields):
            if int(fields[3]) > 0:
                qrels.append(fields)

    with open(os.path.join(args.out, "DATASET.md"), "w",
              encoding="utf-8", newline="\n") as handle:
        handle.write("# Cranfield collection (TREC format)\n\n")
        handle.write("- Source: https://github.com/oussbenk/cranfield-trec-dataset\n")
        handle.write("- Documents: %d\n" % docs)
        handle.write("- Words (tokenizer pattern [A-Za-z0-9]+): %d\n" % total_words)
        handle.write("- Average words/document: %.1f\n" %
                     (total_words / docs if docs else 0))
        handle.write("- Queries: %d\n" % len(queries))
        handle.write("- Positive qrels: %d\n" % len(qrels))
        handle.write("\nClassic Cranfield collection: 1,400 scientific abstracts, "
                     "225 queries, ~1,800 relevance judgments.\n")
        handle.write("Document file names equal the qrels document IDs.\n")

    print("documents:", docs)
    print("total words:", total_words)
    print("queries:", len(queries))
    print("positive qrels:", len(qrels))
    print("output:", args.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
