// AUTO-DRAFT from sqlite/sqlite PR #88f5e5b1e678c0c98621867e763c8f6958593331

/* If SQLITE_EXTRA_BOUNDS_CHECKING is defined, additional bounds checks
** are inserted that help automated theorem provers prove that the code
** is correct.  The code for these extra bounds checks be cannot 100% MC/DC
** tested, since as far as anybody knows, the bounds are never violated.
** The extra code exists purely to assist theorem provers.
**
