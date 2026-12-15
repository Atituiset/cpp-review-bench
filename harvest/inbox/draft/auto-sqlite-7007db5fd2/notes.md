# auto-sqlite-7007db5fd2

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#0b2dd115a6b156c64ae19e3031db3d7f5f7cd316](https://github.com/sqlite/sqlite/commit/0b2dd115a6b156c64ae19e3031db3d7f5f7cd316) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-15 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 26 |
| 编译错误数（gcc syntax-only） | 26（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #0b2dd115a6b156c64ae19e3031db3d7f5f7cd316 (https://github.com/sqlite/sqlite/commit/0b2dd115a6b156c64ae19e3031db3d7f5f7cd316)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 5（原始 PR diff 行 2685；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT 0b2dd115a6b156c64ae19e3031db3d7f5f7cd316 Strict JSONB validation now rejects a \x escape in a TEXT5 string unless both :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -2682,7 +2682,7 @@ static u32 jsonTranslateBlobToText(
             jsonAppendRawNZ(pOut, "\\u000b", 6);
             break;
           case 'x':
-            if( sz2<4 ){
+            if( sz2<4 || !jsonIs2Hex(&zIn[2]) ){
               pOut->eErr |= JSTRING_MALFORMED;
               sz2 = 2;
               break;
@@ -3153,6 +3153,10 @@ static u32 jsonUnescapeOneChar(const char *z, u32 n, u32 *piOut){
         *piOut = JSON_INVALID_CHAR;
         return n;
       }
+      if( !jsonIs2Hex(&z[2]) ){
+        *piOut = JSON_INVALID_CHAR;
+        return 4;
+      }
       *piOut = (jsonHexToInt(z[2])<<4) | jsonHexToInt(z[3]);
       return 4;
     }
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`memcpy`
- 外部函数：`sqlite3RCStrNew`
- 外部函数：`sqlite3RCStrResize`
- 外部函数：`sqlite3RCStrUnref`
- 外部函数：`sqlite3_context_db_handle`
- 外部函数：`sqlite3_result_error_nomem`
- 外部函数：`sqlite3_result_error_toobig`
- 外部函数：`sqlite3_user_data`
- 外部函数：`testcase`
- 大写宏：`BLOB`
- 大写宏：`JSONB`
- 大写宏：`SQLITE_ASCII`
- 大写宏：`SQLITE_EBCDIC`
- 大写宏：`SQLITE_LIMIT_LENGTH`
- 大写宏：`SQLITE_NOINLINE`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_PTR_TO_INT`
- 大写宏：`SQLITE_TOOBIG`
- 外部类型：`Do`
- 外部类型：`Error`
- 外部类型：`JsonString`
- 外部类型：`Keep`
- 外部类型：`Malformed`
- 外部类型：`Out`
- 外部类型：`The`
- 外部类型：`Use`
- 外部类型：`size_t`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-7007db5fd2` → 本草稿移入 `cases/defect/auto-sqlite-7007db5fd2/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
