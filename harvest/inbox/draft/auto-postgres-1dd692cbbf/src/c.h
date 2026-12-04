// AUTO-DRAFT from postgres/postgres PR #4c6dcb9dcc8257be784530cf70ce6decdfdf6966
#define CppAsString(identifier) #identifier
/* …（同文件无关代码省略）… */
#define StaticAssertExpr(condition, errmessage) \
	((void) sizeof(struct {static_assert(condition, errmessage); char a;}))
/* …（同文件无关代码省略）… */
#define StaticAssertVariableIsOfTypeMacro(varname, typename) \
	(StaticAssertExpr(_Generic((varname), typename: 1, default: 0), \
	 CppAsString(varname) " does not have type " CppAsString(typename)))
/* …（同文件无关代码省略）… */
 * will fail.  In the C++ implementation, const_cast will error for
 * non-pointers.)
 *
 * Please note IT IS NOT SAFE to cast constness away if the result will ever
 * be modified (it would be undefined behaviour). Doing so anyway can cause
 * compiler misoptimizations or runtime crashes (modifying readonly memory).
 * It is only safe to use when the result will not be modified, but API
 * design or language restrictions prevent you from declaring that
 * (e.g. because a function returns both const and non-const variables).
 *
 * unconstify_constexpr is for contexts where a constant expression is
/* …（同文件无关代码省略）… */
 *
 * (An unvolatize_constexpr doesn't seem necessary, but it could be added if
 * required.)
 */
#if defined(__cplusplus)
#define unconstify(underlying_type, expr) const_cast<underlying_type>(expr)
#define unconstify_constexpr(underlying_type, expr) const_cast<underlying_type>(expr)
#define unvolatize(underlying_type, expr) const_cast<underlying_type>(expr)
#else							/* !__cplusplus */
#define unconstify(underlying_type, expr) \
	(StaticAssertVariableIsOfTypeMacro(expr, const underlying_type), \
	 (underlying_type) (expr))
#define unvolatize(underlying_type, expr) \
	(StaticAssertVariableIsOfTypeMacro(expr, volatile underlying_type), \
	 (underlying_type) (expr))
