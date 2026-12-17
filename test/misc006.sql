#!sqlite3
#
# 2026-12-18
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#

#-----------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/b8d9de4172
# 2026-12-17
#
# json_each() with a JSONB argument as the right operand of a RIGHT JOIN
# returns content from an unrelated table, because the register holding the
# argument is overwritten while building an automatic index.
#
.open :memory:
.testcase 100
CREATE TABLE t1(x);
CREATE TABLE t2(v, a, b, c, d, e);
INSERT INTO t2(v, d) VALUES(NULL, jsonb('["a"]'));
CREATE TABLE t3(y);
INSERT INTO t3 VALUES(1);
.check
.testcase 110
PRAGMA automatic_index = 0;
SELECT je.value FROM t1
  RIGHT JOIN json_each((SELECT jsonb('["1"]'))) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1
.testcase 120
PRAGMA automatic_index = 1;
SELECT je.value FROM t1
  RIGHT JOIN json_each((SELECT jsonb('["1"]'))) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1

# Same problem, but with text JSON. In this case only the hidden "json"
# column is affected. The JSON must come from a table, not a literal.
#
.testcase 130
CREATE TABLE t4(j);
INSERT INTO t4 VALUES('["1"]');
UPDATE t2 SET d = '["a"]';
PRAGMA automatic_index = 0;
SELECT je.value, je.json FROM t1
  RIGHT JOIN json_each((SELECT j FROM t4)) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1|["1"]
.testcase 140
PRAGMA automatic_index = 1;
SELECT je.value, je.json FROM t1
  RIGHT JOIN json_each((SELECT j FROM t4)) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1|["1"]
