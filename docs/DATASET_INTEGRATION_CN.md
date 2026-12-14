# 给 A 的数据集接入说明（E）

## 1. 数据集在哪

- 文件夹：`C:\Users\User\Desktop\COMP1028_dataset_E\data`
- 压缩包：`C:\Users\User\Desktop\COMP1028_E_dataset_52docs_111k.zip`
- 说明：`DATASET.md`、`data\manifest.csv`

## 2. 数字（可以直接写进报告）

| 项目 | 数值 |
|---|---:|
| 文档数 | 52（要求 ≥50） |
| 总词数 | 111,874（要求 ≥100,000） |
| 平均每篇 | 2,151 词 |
| 最短 / 最长 | 763 / 2,500 词 |
| 新闻组 | 14 个 |
| 文件大小 | 约 673 KB |

词数统计规则与 tokenizer 一致：`[A-Za-z0-9]+`（不区分大小写）。

## 3. 怎么放

把 `data\*.txt` 复制进项目的 `data\` 目录：

```bat
copy C:\Users\User\Desktop\COMP1028_dataset_E\data\*.txt ^
     C:\path\to\COMP1028_Project\data\
```

原来的 `doc01.txt`、`doc02.txt`、`doc03.txt` 可以保留，也可以删掉；保留的话
程序会加载 55 篇，不影响 111,874 这个词数（那是新增 52 篇的统计）。

**不要改文件名。** 文件名 `doc_001.txt` … `doc_052.txt` 是 manifest 和报告里的
证据编号；程序内部会按目录顺序重新分配 docID，这是正常的。

## 4. 验证

```powershell
python C:\Users\User\Desktop\COMP1028_dataset_E\tools\check_dataset.py ^
       C:\Users\User\Desktop\COMP1028_dataset_E\data
```

输出应为：

```text
files: 52
words: 111874
minimum words in a file: 763
maximum words in a file: 2500
RESULT: PASS (>= 50 documents and >= 100000 words)
```

## 5. 数据来源与处理（报告用）

- 来源：20 Newsgroups，`20news-bydate`（train + test）
- 去除邮件头，保留 `Subject` 行
- 去除引用行（`>`）、`In article <...>` 行和 `-- ` 签名
- 丢弃 uuencode/二进制帖和少于 80 词的帖子
- 每篇最多 2,500 词（按词边界截断）
- 按新闻组轮询选取，避免单一话题占满
- 排除 6 个政治/宗教组，避免演示视频出现不适当内容；这是有记录的选择，
  不是针对某几篇文档的挑选

## 6. 提交到 GitHub 时

- 52 个 `.txt` 约 673 KB，可以直接提交。
- 不要提交 `20news-bydate.tar.gz`（13.8 MB 原始压缩包）。
- 不要提交 `evaluation/cranfield_ready/docs`（1,398 个文件，约 1.7 MB）；
  如果需要复现，提交 `prepare_cranfield.py` 和下载地址即可。
- 提交后把 `data/manifest.csv` 和 `DATASET.md` 一起带上，方便 marker 核对。
