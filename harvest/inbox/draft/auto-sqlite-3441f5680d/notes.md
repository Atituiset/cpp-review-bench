# auto-sqlite-3441f5680d

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | sqlite/sqlite |
| 源 PR | [#a1b17323b4f0330f19d70f2b8371fd55b00d3399](https://github.com/sqlite/sqlite/commit/a1b17323b4f0330f19d70f2b8371fd55b00d3399) |
| 许可证 | Public-Domain |
| 移植策略 | direct（宽松许可，可直接移植） |
| 采集时间 | 2026-12-16 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 30 |
| 编译错误数（gcc syntax-only） | 19（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #a1b17323b4f0330f19d70f2b8371fd55b00d3399 (https://github.com/sqlite/sqlite/commit/a1b17323b4f0330f19d70f2b8371fd55b00d3399)
- 候选初判 scenario: **cwe-476（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: 7（原始 PR diff 行 1234；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

COMMIT a1b17323b4f0330f19d70f2b8371fd55b00d3399 Fix obscure false-positives in json_valid() for JSONB. :: 标题含缺陷信号（fix/leak/overflow/...），未从 diff 定位修复动作

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -1231,7 +1231,7 @@ static int jsonBlobMakeEditable(JsonParse *pParse, u32 nExtra){
   if( pParse->oom ) return 0;
   if( pParse->nBlobAlloc>0 ) return 1;
   aOld = pParse->aBlob;
-  nSize = pParse->nBlob + nExtra;
+  nSize = (u64)pParse->nBlob + (u64)nExtra;
   pParse->aBlob = 0;
   if( jsonBlobExpand(pParse, nSize) ){
     return 0;
@@ -1548,7 +1548,7 @@ static u32 jsonbValidityCheck(
             if( x==JSONB_TEXTJ ) return j+1;
           }else if( NEVER(z[j]!='\\') || j+1>=k ){
             return j+1;
-          }else if( strchr("\"\\/bfnrt",z[j+1])!=0 ){
+          }else if( z[j+1]!=0 && strchr("\"\\/bfnrt",z[j+1])!=0 ){
             j++;
           }else if( z[j+1]=='u' ){
             if( j+5>=k ) return j+1;
@@ -3109,11 +3109,16 @@ static u32 jsonUnescapeOneChar(const char *z, u32 n, u32 *piOut){
         *piOut = JSON_INVALID_CHAR;
         return n;
       }
+      if( !jsonIs4Hex(&z[2]) ){
+        *piOut = JSON_INVALID_CHAR;
+        return 6;
+      }
       v = jsonHexToInt4(&z[2]);
       if( (v & 0xfc00)==0xd800
        && n>=12
        && z[6]=='\\'
        && z[7]=='u'
+       && jsonIs4Hex(&z[8])
        && ((vlo = jsonHexToInt4(&z[8]))&0xfc00)==0xdc00
       ){
         *piOut = ((v&0x3ff)<<10) + (vlo&0x3ff) + 0x10000;
@@ -4645,9 +4650,11 @@ static int jsonMergePatch(
     u32 szPatch;        /* Total size of the patch, header+payload */
     u32 szTarget;       /* Total size of the target, header+payload */
     n = jsonbPayloadSize(pPatch, iPatch, &sz);
+    if( NEVER(n==0) ) return JSON_MERGE_BADPATCH;
     szPatch = n+sz;
     sz = 0;
     n = jsonbPayloadSize(pTarget, iTarget, &sz);
+    if( NEVER(n==0) ) return JSON_MERGE_BADTARGET;
     szTarget = n+sz;
     jsonBlobEdit(pTarget, iTarget, szTarget, pPatch->aBlob+iPatch, szPatch);
     return pTarget->oom ? JSON_MERGE_OOM : JSON_MERGE_OK;  /* Line 03 */
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`assert`
- 外部函数：`sqlite3DbRealloc`
- 外部函数：`strchr`
- 外部函数：`testcase`
- 大写宏：`JSON`
- 大写宏：`NEVER`
- 大写宏：`NO_TEST`
- 大写宏：`NULL`
- 大写宏：`SQLITE_ASCII`
- 大写宏：`SQLITE_EBCDIC`
- 外部类型：`Bytes`
- 外部类型：`Cannot`
- 外部类型：`Index`
- 外部类型：`JsonParse`
- 外部类型：`Lookup`
- 外部类型：`Need`
- 外部类型：`New`
- 外部类型：`No`
- 外部类型：`Os`
- 外部类型：`Overwrite`
- 外部类型：`Quirks`
- 外部类型：`Size`
- 外部类型：`Text`
- 外部类型：`The`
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

1. 完成上面检查清单后评论 `/case accept auto-sqlite-3441f5680d` → 本草稿移入 `cases/defect/auto-sqlite-3441f5680d/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
