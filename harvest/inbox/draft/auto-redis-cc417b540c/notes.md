# auto-redis-cc417b540c

> 本文件是**移植 blueprint**：draft 不是半成品用例，accept = 承诺参照真实案例移植重写一个可编译用例。

## 溯源

| 项 | 值 |
|---|---|
| 源仓 | redis/redis |
| 源 PR | [#16485](https://github.com/redis/redis/pull/16485) |
| 许可证 | RSALv2 |
| 移植策略 | rewrite（只允许参考，必须重写表达） |
| 采集时间 | 2026-12-11 |
| track 方向 | defect 候选（polarity=must_find） |
| 外部依赖数（dep_count） | 143 |
| 编译错误数（gcc syntax-only） | 5（0=切片已达编译地板） |

- 采集工具: pr-mining（GitHub 已合并 fix-PR 爬取）
- 采集信号: 标题/修复 diff 含缺陷特征（fix/leak/overflow/null/...）
- 源 PR: #16485 (https://github.com/redis/redis/pull/16485)
- 候选初判 scenario: **cwe-415（候选猜测，待 LLM/人审定，非真值）**
- 候选初判锚点行: None（原始 PR diff 行 None；PR 修复前的代码，待确认是否为 bug）

## 缺陷描述与触发条件

PR 16485 Redis 8.12.2 :: PR 修复动作推断：修复前释放/双重释放（加释放守卫）

- 触发条件（一句话复述，移植者补写）：

> 移植者须知：accept 前必须能用一句话复述触发条件，并在本文件补写

## 真实修复 diff（PR 改了什么）

```diff
@@ -27,6 +27,11 @@ user *DefaultUser;  /* Global reference to the default user.
                        AUTH or HELLO is used to authenticate with a
                        different user. */
 
+user *UnprivUser;   /* Placeholder user with no permissions.
+                       Clients whose user was deleted are switched to it
+                       until they are freed. It is not linked to the Users
+                       radix tree, so it can't be looked up by name. */
+
 typedef struct aclUserConfigEntry {
     sds *rules;            /* NULL-terminated SDS array: username first, then
                             * ACL rules in ACLSetUser() argument format. */
@@ -46,6 +51,7 @@ static rax *commandId = NULL; /* Command name to id mapping */
 
 static unsigned long nextid = 0; /* Next command id that has not been assigned */
 
+#define ACL_UNPRIV_USERNAME "(unpriv)" /* Name of the UnprivUser. */
 #define ACL_MAX_CATEGORIES 64 /* Maximum number of command categories  */
 
 struct ACLCategoryItem {
@@ -501,7 +507,7 @@ void ACLFreeUserAndKillClients(user *u) {
              * in theory to set a different user is not needed.
              * However if there are bugs in Redis, soon or later
              * this may result in some security hole: it's much
-             * more defensive to set the default user and put
+             * more defensive to set the UnprivUser and put
              * it in non authenticated mode. */
             deauthenticateAndCloseClient(c);
         }
@@ -1453,6 +1459,15 @@ user *ACLCreateDefaultUser(void) {
     return new;
 }
 
+/* Create the UnprivUser placeholder: a user with no permissions that is not
+ * linked into the Users radix tree, so it can't be looked up by name. */
+user *ACLCreateUnprivUser(void) {
+    user *new = ACLCreateUnlinkedUser();
+    sdsfree(new->name);
+    new->name = sdsnew(ACL_UNPRIV_USERNAME);
+    return new;
+}
+
 /* Initialization of the ACL subsystem. */
 void ACLInit(void) {
     Users = raxNew();
@@ -1461,6 +1476,7 @@ void ACLInit(void) {
     listSetMatchMethod(UsersToLoad, ACLListMatchLoadedUser);
     ACLLog = listCreate();
     DefaultUser = ACLCreateDefaultUser();
+    UnprivUser = ACLCreateUnprivUser();
 }
 
 /* Check the username and password pair and return C_OK if they are valid,
```

## 移植要点

before 切片依赖的外部符号（启发式粗判，移植时需补桩/声明）：

- 外部函数：`isspace`
- 外部函数：`listCreate`
- 外部函数：`listSetDupMethod`
- 外部函数：`listSetFreeMethod`
- 外部函数：`listSetMatchMethod`
- 外部函数：`memset`
- 外部函数：`sdscmp`
- 外部函数：`sdsdup`
- 外部函数：`sdsempty`
- 外部函数：`sdsfree`
- 外部函数：`sdsfreegeneric`
- 外部函数：`sdsnewlen`
- 外部函数：`sha256_final`
- 外部函数：`sha256_init`
- 外部函数：`sha256_update`
- 外部函数：`strcasecmp`
- 外部函数：`zfree`
- 外部函数：`zmalloc`
- 大写宏：`ACL`
- 大写宏：`ALLCHANNELS`
- 大写宏：`ALLKEYS`
- 大写宏：`AUTH`
- 大写宏：`C_ERR`
- 大写宏：`C_OK`
- 大写宏：`HELLO`
- 大写宏：`NOT`
- 大写宏：`NULL`
- 大写宏：`PUBLISH`
- 大写宏：`SDS`
- 大写宏：`SELECTOR_FLAG_`
- 大写宏：`SHA256_BLOCK_SIZE`
- 大写宏：`SHA256_CTX`
- 大写宏：`UNSUBSCRIBE`
- 大写宏：`USER_COMMAND_BITS_COUNT`
- 外部类型：`ACLCategoryItem`
- 外部类型：`ACLCommandCategories`
- 外部类型：`ACLListDupKeyPattern`
- 外部类型：`ACLListDupSds`
- 外部类型：`ACLListFreeKeyPattern`
- 外部类型：`ACLListFreeSds`
- 外部类型：`ACLListMatchKeyPattern`
- 外部类型：`ACLListMatchSds`
- 外部类型：`For`
- 外部类型：`If`
- 外部类型：`Maximum`
- 外部类型：`Next`
- 外部类型：`No`
- 外部类型：`Password`
- 外部类型：`Pub`
- 外部类型：`Redis`
- 外部类型：`See`
- 外部类型：`Sub`
- 外部类型：`The`
- 外部类型：`This`
- 外部类型：`When`
- 外部类型：`size_t`
- 外部类型：`uint32_t`
- 外部类型：`uint64_t`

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

1. 完成上面检查清单后评论 `/case accept auto-redis-cc417b540c` → 本草稿移入 `cases/defect/auto-redis-cc417b540c/`（五文件齐备）
2. `ci.yml` 在 PR 合并后对该 case 跑 9 工具（KLEE/CodeQL/Infer/CSA/CppCheck/clang-tidy/CodeChecker/Joern/Cooddy）
3. `tools/eval.py` 对照 golden 判四态（PASS/FN/FP/EXTRA），回流到报告
4. 正式仓由你手动触发 LLM 评审（agent-reviewer）定 scenario 真值，写入 golden
