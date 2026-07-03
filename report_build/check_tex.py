import re, os
src = open("main.tex", encoding="utf-8").read()
lines = src.splitlines()
code = []
for ln in lines:
    out = ""
    i = 0
    while i < len(ln):
        if ln[i] == '%' and (i == 0 or ln[i-1] != chr(92)):
            break
        out += ln[i]; i += 1
    code.append(out)
code = "\n".join(code)

bal = 0; bad = 0
for ch in code:
    if ch == '{': bal += 1
    elif ch == '}':
        bal -= 1
        if bal < 0: bad += 1; bal = 0
print("花括号净值(应为0):", bal, " 多余右括号:", bad)

begins = re.findall(r'\\begin\{([^}]+)\}', code)
ends = re.findall(r'\\end\{([^}]+)\}', code)
from collections import Counter
cb, ce = Counter(begins), Counter(ends)
print("\n环境配对(仅列不匹配):")
for env in sorted(set(begins) | set(ends)):
    if cb[env] != ce[env]:
        print(f"  !! {env}: begin={cb[env]} end={ce[env]}")

print("\nsection:", len(re.findall(r'\\section\{', code)),
      " subsection:", len(re.findall(r'\\subsection\{', code)))
print("algorithm:", cb['algorithm'], " figure:", cb['figure'], " table:", cb['table'])

imgs = re.findall(r'\\includegraphics(?:\[[^\]]*\])?\{([^}]+)\}', code)
print("\n图片引用:")
for im in imgs:
    p = os.path.join("figures", im)
    print(f"  {im}: {'OK' if os.path.exists(p) else '缺失!'}")

labels = re.findall(r'\\label\{([^}]+)\}', code)
print("\nlabels:", labels)

# 检查潜在未定义命令
for cmd in ['captionsetup', 'heiti', 'songti', 'kaishu']:
    n = len(re.findall(r'\\' + cmd + r'\b', code))
    if n: print(f"  !! 仍存在 \\{cmd}: {n} 处")
print("\n总字符数:", len(src), " 行数:", len(lines))
