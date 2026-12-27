# auto-sqlite-509c3065f9

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#b9959ed2959f195c9814221e4a714f03e86ddda4](https://github.com/sqlite/sqlite/commit/b9959ed2959f195c9814221e4a714f03e86ddda4) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-27 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 14 |
| 编译错误数（gcc syntax-only） | 18（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #b9959ed2959f195c9814221e4a714f03e86ddda4 (https://github.com/sqlite/sqlite/commit/b9959ed2959f195c9814221e4a714f03e86ddda4)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT b9959ed2959f195c9814221e4a714f03e86ddda4 base64 and base85 extensions: when passed NULL, return NULL instead of raising an error, as per the docs. [bugs:625036a4 :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -34,8 +34,9 @@
 **
 ** This SQLite3 extension creates a function, base64(x), which
 ** either: converts text x containing base64 to a returned blob;
-** or converts a blob x to returned text containing base64. An
-** error will be thrown for other input argument types.
+** or converts a blob x to returned text containing base64. If x
+** is NULL then NULL is returned. An error will be thrown for other
+** input argument types.
 **
 ** This code relies on UTF-8 encoding only with respect to the
 ** meaning of the first 128 (7-bit) codes matching that of USASCII.
@@ -276,6 +277,9 @@ static void base64(sqlite3_context *context, int na, sqlite3_value *av[]){
     nb = (int)(fromBase64(cBuf, nc, bBuf) - bBuf);
     sqlite3_result_blob(context, bBuf, nb, sqlite3_free);
     break;
+  case SQLITE_NULL:
+    sqlite3_result_null(context);
+    break;
   default:
     sqlite3_result_error(context, "base64 accepts only blob or text", -1);
     return;
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`__attribute__`
- 外部函数：`base64`
- 外部函数：`sqlite3_result_blob`
- 外部函数：`sqlite3_result_error`
- 大写宏：`FALLTHRU`
- 大写宏：`USASCII`
- 大写宏：`UTF`
- 外部类型：`An`
- 外部类型：`Dark`
- 外部类型：`Fast`
- 外部类型：`Gather`
- 外部类型：`Not`
- 外部类型：`SQLite3`
- 外部类型：`This`

- **src/ 是原始切片，不可直接编译**；移植时要补全上下文使其独立编译。
- `// <<< BUG ANCHOR` 标记在移植时必须删除，golden anchor 改用重写后真实代码行。
- **依赖重（dep_count≥10）**：可考虑只做 PR/diff 形态评审，不做独立 case。

## accept 检查清单

- [ ] 编译通过（重写后的 src/ 可独立编译）
- [ ] golden anchor 真实存在于 src/
- [ ] 触发条件已用一句话复述（见「缺陷描述与触发条件」）
- [ ] license 策略已遵守（rewrite 仓代码已重写表达）
- [ ] `// <<< BUG ANCHOR` 标记已清除
- [ ] notes 三段式已补全（缺陷描述 / 移植要点 / 契约安全（contract 候选））

## 接受后流程（accept → case）

1. 完成上面检查清单后评论 `/case accept auto-sqlite-509c3065f9` → 本草稿移入 `cases/defect/auto-sqlite-509c3065f9/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
