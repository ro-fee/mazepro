# MazeGame —— 《计算机学报》(CjC) 格式论文：编译说明

## 目录内容
- `main.tex` —— 论文正文（UTF-8 编码，pdfLaTeX + CJKutf8）
- `LatexTemplet/CjC.cls` —— 官方模板类文件（未改动，版式保持一致）
- `LatexTemplet/` 下其余 `.sty/.cls` —— 官方配套宏包
- `figures/*.pdf` —— 4 张真实实验图（矢量图，由 `../plots.py` 生成）

> 说明：官方示例 `LatexTemplet/CjC_template_tex.tex` 是 **GBK 编码 + `\begin{CJK*}{GBK}` 老式写法**，
> 在 Overleaf 上极易乱码、编译失败。本文的 `main.tex` **沿用官方 `CjC.cls`（版式不变）**，
> 但正文改用 **UTF-8 + `CJKutf8` + `gbsn` 字体**，以保证 Overleaf / 本地 TeX Live 都能直接编译。
> 唯一取舍：标题“黑体”用宋体加粗近似（不影响编译与版式）。

## 方式一：Overleaf（推荐，最省事）
1. 把**整个 `cjc_report/` 目录**打包上传到 Overleaf（新建项目 → Upload Project → 选 zip）。
   必须包含 `main.tex`、`LatexTemplet/`、`figures/` 三者。
2. 菜单 Menu → **Compiler 选 `pdfLaTeX`**（不要选 XeLaTeX）。
3. 设 `main.tex` 为主文件，点 Recompile。
4. 因为 `CjC.cls` 在 `LatexTemplet/` 子目录，若报“找不到 CjC.cls”，
   把 `LatexTemplet/` 里的 `CjC.cls`、`picins.sty`、`captionhack.sty`、`mtpro2.sty`
   复制一份到与 `main.tex` 同级目录即可（或在 Overleaf 里把它们拖到根目录）。

## 方式二：本地 TeX Live
```bash
cd cjc_report
# 让 TeX 能找到 LatexTemplet 里的 cls/sty：
export TEXINPUTS=".//:./LatexTemplet//:"
pdflatex main.tex
pdflatex main.tex     # 第二遍解交叉引用（图/表编号）
```
生成 `main.pdf`。

## 内容对应老师要求（附录·报告撰写要求）
- 格式：使用《计算机学报》官方 `CjC.cls`，双栏、指定字号（`\zihao` 体系）。✔
- 页数：6 节 + 6 个算法（各含伪代码）+ 4 图 + 1 表，双栏密排预计 ≥7 页。✔
- 每个算法均含：① 伪代码（`algorithm` + `algpseudocode`）② 时间/空间复杂度及推导
  ③ 实验数据图或表 ④ 创新点。✔
- 实验数据由 `../bench/bench.cpp` 真实实测、`../plots.py` 绘图，非编造。✔

## 数据/图表如何复现
```bash
cd ../bench && g++ -std=c++17 -O2 bench.cpp -o bench && ./bench   # 生成 data/*.csv
cd ..        && python plots.py                                    # 生成 figures/*.{pdf,png}
```
