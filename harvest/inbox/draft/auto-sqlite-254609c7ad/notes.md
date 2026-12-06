# auto-sqlite-254609c7ad

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#e06d075d09412947aa284dcc3fe76f414daf007d](https://github.com/sqlite/sqlite/commit/e06d075d09412947aa284dcc3fe76f414daf007d) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-06 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 41 |
| 编译错误数（gcc syntax-only） | 49（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #e06d075d09412947aa284dcc3fe76f414daf007d (https://github.com/sqlite/sqlite/commit/e06d075d09412947aa284dcc3fe76f414daf007d)
- 候选初判 scenario: **cwe-787（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT e06d075d09412947aa284dcc3fe76f414daf007d Have the session module treat a changeset with an INSERT with an undefined value as corrupt. Report [bugs:/info/2026-12- :: PR 修复动作推断：修复前越界访问（加边界检查）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -3938,6 +3938,14 @@ static int sessionChangesetNextOne(
     if( p->op!=SQLITE_DELETE ){
       p->rc = sessionReadRecord(&p->in, p->nCol, 0, apNew, pbEmpty);
       if( p->rc!=SQLITE_OK ) return p->rc;
+
+      /* All fields of an INSERT record must be defined. If any are not,
+      ** the changeset is corrupt.  */
+      if( p->op==SQLITE_INSERT ){
+        for(i=0; i<p->nCol; i++){
+          if( apNew[i]==0 ) return (p->rc = SQLITE_CORRUPT_BKPT);
+        }
+      }
     }
 
     if( (p->bPatchset || p->bInvert) && p->op==SQLITE_UPDATE ){
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`encoding`
- 外部函数：`getVarint32`
- 外部函数：`memcpy`
- 外部函数：`memmove`
- 外部函数：`memset`
- 外部函数：`sqlite3ValueNew`
- 外部函数：`sqlite3ValueSetStr`
- 外部函数：`sqlite3VdbeMemSetDouble`
- 外部函数：`sqlite3VdbeMemSetInt64`
- 外部函数：`sqlite3_malloc64`
- 外部函数：`value`
- 外部函数：`xInput`
- 大写宏：`NULL`
- 大写宏：`OOM`
- 大写宏：`SQLITE_BLOB`
- 大写宏：`SQLITE_CORRUPT_BKPT`
- 大写宏：`SQLITE_FLOAT`
- 大写宏：`SQLITE_INTEGER`
- 大写宏：`SQLITE_NOMEM`
- 大写宏：`SQLITE_NULL`
- 大写宏：`SQLITE_OK`
- 大写宏：`SQLITE_TEXT`
- 大写宏：`SQLITE_TRANSIENT`
- 大写宏：`SQLITE_UTF8`
- 大写宏：`TEXT`
- 外部类型：`Allocations`
- 外部类型：`Array`
- 外部类型：`Buffer`
- 外部类型：`But`
- 外部类型：`Hence`
- 外部类型：`In`
- 外部类型：`Input`
- 外部类型：`It`
- 外部类型：`Number`
- 外部类型：`SessionBuffer`
- 外部类型：`SessionInput`
- 外部类型：`Set`
- 外部类型：`Size`
- 外部类型：`String`
- 外部类型：`The`
- 外部类型：`Type`
- 外部类型：`Used`
- 外部类型：`Write`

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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-254609c7ad` → 本草稿移入 `cases/defect/auto-sqlite-254609c7ad/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
