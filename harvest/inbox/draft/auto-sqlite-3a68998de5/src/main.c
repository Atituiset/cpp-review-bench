// AUTO-DRAFT from sqlite/sqlite PR #88f5e5b1e678c0c98621867e763c8f6958593331
    ** require, for example, over four billion CREATE TABLE statements
    ** in the schema.)  Even though the limit is unreachable, the code
    ** contains checks for reaching the limit, as having those checks in
    ** place helps static analyzers prove the code correct.  This file-
    ** control exists to reduce the limit to something small so that it
    ** can be tested.
    */
