# 上传 E 的内容到 GitHub（针对当前仓库）

仓库：`https://github.com/Gsagittarius/COMP1028_Project`（私有，需要 A 把你加为 collaborator）

## 0. 先确认一件事

你发来的 `COMP1028_Project-main.zip` 是 **旧 main**：

- 没有 `d_bridge.c`（A 说的“桥接”文件）；
- 没有 `stopwords.txt`；
- `src/main.c` 里还是 `Index built successfully (Simulated)` 和 `strstr` 线性搜索；
- `d_search.c` 第 297/300 行还有那个无条件 `return D_STATUS_TOKENIZER_ERROR;`。

这和 A 描述的“已全部合并、能运行”不是同一份代码。 上传前先让 A 确认合并后的
分支名（例如 `integration` 或 `dev`），或者让他重新发一份合并后的 zip。 **不要**
把旧 main 当成最终版提交。

## 1. 让 Git 可用

Git 已经以便携版解压在：

```text
C:\Users\User\Tools\PortableGit\cmd\git.exe
```

当前 PowerShell 里临时加入 PATH：

```powershell
$env:PATH = "C:\Users\User\Tools\PortableGit\cmd;" + $env:PATH
git --version
```

想永久生效（可选）：

```powershell
[Environment]::SetEnvironmentVariable(
  "Path",
  [Environment]::GetEnvironmentVariable("Path", "User") + ";C:\Users\User\Tools\PortableGit\cmd",
  "User")
```

然后新开终端。

## 2. 配置提交身份

```powershell
git config --global user.name "你的名字"
git config --global user.email "你的 GitHub 邮箱"
```

如果不想暴露邮箱，可以用 GitHub 的 noreply 地址
（`设置 → Emails → Keep my email addresses private` 里能看到）。

## 3. 克隆合并后的分支

```powershell
cd $HOME\Desktop
git clone -b <合并分支名> https://github.com/Gsagittarius/COMP1028_Project.git
cd COMP1028_Project
git status
```

第一次访问私有仓库会弹出浏览器登录 / Git Credential Manager 授权：

1. 浏览器里登录你的 GitHub 账号；
2. 点 **Authorize Git Credential Manager**；
3. 回到终端，clone 应该继续。

如果提示 403/404，说明 A 还没把你加为 collaborator，或者分支名不对。

## 4. 建 E 的分支

```powershell
git switch -c feature/e-dataset-benchmark-evaluation
```

## 5. 复制 E 的文件

从 `C:\Users\User\Desktop\COMP1028_E_deliverables` 复制：

```text
include\benchmark.h
src\benchmark.c
tools\benchmark_main.c
tools\evaluation_main.c
tools\make_dataset.py
tools\check_dataset.py
tools\prepare_cranfield.py
build_benchmark.bat
build_evaluation.bat
run_benchmark.bat
run_evaluation.bat
stopwords.txt              (仅当 B 同意; 否则以 B 的版本为准)
tests\TEST_PLAN.md
docs\Engineering_Evidence_Log.md
docs\AI_Usage_Log.md
docs\DATASET_INTEGRATION_CN.md
E_REPORT_PACK.md
results\*.csv, results\*.txt, results\README.md
```

数据集：

```powershell
copy C:\Users\User\Desktop\COMP1028_dataset_E\data\*.txt .\data\
copy C:\Users\User\Desktop\COMP1028_dataset_E\data\manifest.csv .\data\
copy C:\Users\User\Desktop\COMP1028_dataset_E\DATASET.md .\DATASET.md
```

**不要复制：**

- `build\`、任何 `*.exe`、`*.o`；
- `20news-bydate.tar.gz`（13.8 MB）；
- `evaluation\cranfield_ready\docs\` 的 1,398 个文件（约 1.7 MB、文件数太多，
  只提交转换脚本和结果 CSV；需要复现时按脚本下载）。

## 6. 提交

```powershell
git status

git add data DATASET.md
git commit -m "feat(dataset): add 52-document 20 Newsgroups corpus (111,874 words)"

git add include/benchmark.h src/benchmark.c tools/benchmark_main.c ^
        build_benchmark.bat run_benchmark.bat
git commit -m "feat(benchmark): add linear-scan vs inverted-index benchmark"

git add tools/evaluation_main.c tools/prepare_cranfield.py ^
        build_evaluation.bat run_evaluation.bat results
git commit -m "feat(evaluation): add Cranfield P@K/R@K/MRR evaluation"

git add tests docs E_REPORT_PACK.md
git commit -m "docs(test): add test plan, evidence log and AI usage log"

git push -u origin feature/e-dataset-benchmark-evaluation
```

（`^` 是 cmd 的续行符；PowerShell 里请写成一行，或用反引号续行。）

## 7. 开 PR

1. 打开仓库页面，点 **Compare & pull request**；
2. base 选合并分支（不是旧 main），compare 选 `feature/e-dataset-benchmark-evaluation`；
3. 标题：`E: dataset (52 docs / 111,874 words) + benchmark + evaluation + report material`；
4. 描述里写：数据集数字、benchmark 结果、evaluation 结果、如何复现、已知限制；
5. Reviewer 选 A；**不要自己 merge**。

## 8. 如果 Git 登录搞不定

用网页版也可以，但注意：

1. 先在 GitHub 上从合并分支新建 `feature/e-dataset-benchmark-evaluation`；
2. 切到新分支后再 `Add file → Upload files`；
3. 拖入 `data`、`tools`、`docs`、`tests`、`results` 等文件夹；
4. 网页上传**不读取 `.gitignore`**，不要选中 `.exe`/`build`；
5. 单次最多 100 个文件；52 个 txt 可以一次传，1,398 个 Cranfield 文件不要传；
6. 上传后开 PR。

## 9. 提交前检查

- [ ] 当前分支不是 `main`
- [ ] `git status` 里没有 `.exe`、`build/`、`20news-bydate.tar.gz`
- [ ] `data/` 有 52 个新 txt + manifest.csv
- [ ] `python tools/check_dataset.py data` → PASS
- [ ] benchmark/evaluation 至少能在本地编译一次
- [ ] PR 描述里写了数字和复现命令
