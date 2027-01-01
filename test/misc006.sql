#!sqlite3
#
# 2026-12-17
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#

------------------------------------------------------------------------------
-- https://sqlite.org/bugs/forumpost/a1e8d302e1
--
-- balance_nonroot() must not write past a parent page when a
-- cell pointer aims at the last three bytes of that page.
-- The image cannot be built by SQL: page 2 is an interior
-- page whose third cell pointer is 509, and the page size
-- is 512.  INSERT balances that page.  .open --hexdb keeps
-- the image in memory, so the script needs no external file.
--
-- Not usable with --safe.  In safe mode .open forces
-- SQLITE_OPEN_READONLY, and a read never reaches the bug.
.mode --reset list
.open --hexdb
| size 132096 pagesize 512 filename t1.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 01 00 00 01 02   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01   ................
|     96: 00 2e 76 89 0d 00 00 00 01 01 c8 00 01 c8 00 00   ..v.............
|    448: 00 00 00 00 00 00 00 00 36 01 06 17 0f 0f 01 5d   ........6......]
|    464: 74 61 62 6c 65 74 74 02 43 52 45 41 54 45 20 54   tablett.CREATE T
|    480: 41 42 4c 45 20 74 28 61 20 69 6e 74 65 67 65 72   ABLE t(a integer
|    496: 20 70 72 69 6d 61 72 79 20 6b 65 79 2c 20 62 29    primary key, b)
| page 2 offset 512
|      0: 05 01 c4 00 04 01 90 04 00 00 00 06 01 90 01 9d   ................
|     16: 01 fd 01 b7 00 00 00 00 00 00 00 00 00 00 00 00   ................
|    400: 00 00 00 ff bf ff ff ff ff ff ff ff f0 00 00 01   ................
|    416: 00 bf ff ff ff ff ff ff ff f1 00 00 01 01 bf ff   ................
|    432: ff ff ff ff ff ff f2 00 00 01 02 bf ff ff ff ff   ................
|    448: ff ff ff f3 00 00 00 38 00 00 00 00 00 00 00 00   .......8........
|    496: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01   ................
| page 6 offset 2560
|      0: 0d 00 00 00 01 01 f3 00 01 f3 00 00 00 00 00 00   ................
|    496: 00 00 00 03 bf ff ff ff ff ff ff ff ff 03 00 08   ................
| page 255 offset 130048
|      0: 0d 00 00 00 02 00 0c 00 01 06 00 0c 81 77 02 04   .............w..
|     16: 00 83 72 00 00 00 00 00 00 00 00 00 00 00 00 00   ..r.............
|    256: 00 00 00 00 00 00 81 77 01 04 00 83 72 00 00 00   .......w....r...
| page 256 offset 130560
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| page 257 offset 131072
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| page 258 offset 131584
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| end t1.db
.testcase 100
INSERT INTO t(b) VALUES('x');
.check --glob '*rror near line *: database disk image is malformed*'
.open --hexdb
| size 132096 pagesize 512 filename t2.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 01 00 00 01 02   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01   ................
|     96: 00 2e 76 89 0d 00 00 00 01 01 c8 00 01 c8 00 00   ..v.............
|    448: 00 00 00 00 00 00 00 00 36 01 06 17 0f 0f 01 5d   ........6......]
|    464: 74 61 62 6c 65 74 74 02 43 52 45 41 54 45 20 54   tablett.CREATE T
|    480: 41 42 4c 45 20 74 28 61 20 69 6e 74 65 67 65 72   ABLE t(a integer
|    496: 20 70 72 69 6d 61 72 79 20 6b 65 79 2c 20 62 29    primary key, b)
| page 2 offset 512
|      0: 05 01 c4 00 04 01 90 04 00 00 00 06 01 90 01 fd   ................
|     16: 00 14 01 b7 00 00 00 06 01 00 00 00 00 00 00 00   ................
|    400: 00 00 00 ff bf ff ff ff ff ff ff ff f0 00 00 01   ................
|    416: 00 bf ff ff ff ff ff ff ff f1 00 00 01 01 bf ff   ................
|    432: ff ff ff ff ff ff f2 00 00 01 02 bf ff ff ff ff   ................
|    448: ff ff ff f3 00 00 00 38 00 00 00 00 00 00 00 00   .......8........
|    496: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01   ................
| page 6 offset 2560
|      0: 0d 00 00 00 01 01 f3 00 01 f3 00 00 00 00 00 00   ................
|    496: 00 00 00 03 bf ff ff ff ff ff ff ff ff 03 00 08   ................
| page 255 offset 130048
|      0: 0d 00 00 00 02 00 0c 00 01 06 00 0c 81 77 02 04   .............w..
|     16: 00 83 72 00 00 00 00 00 00 00 00 00 00 00 00 00   ..r.............
|    256: 00 00 00 00 00 00 81 77 01 04 00 83 72 00 00 00   .......w....r...
| page 256 offset 130560
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| page 257 offset 131072
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| page 258 offset 131584
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| end t2.db
.testcase 110
INSERT INTO t(a, b) VALUES(-1, 'x');
.check --glob '*rror near line *: database disk image is malformed*'

#-----------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/b8d9de4172
# 2026-12-17
#
# json_each() with a JSONB argument as the right operand of a RIGHT JOIN
# returns content from an unrelated table, because the register holding the
# argument is overwritten while building an automatic index.
#
.if capable('vtab && json')
.open :memory:
.testcase 200
CREATE TABLE t1(x);
CREATE TABLE t2(v, a, b, c, d, e);
INSERT INTO t2(v, d) VALUES(NULL, jsonb('["a"]'));
CREATE TABLE t3(y);
INSERT INTO t3 VALUES(1);
.check
.testcase 210
PRAGMA automatic_index = 0;
SELECT je.value FROM t1
  RIGHT JOIN json_each((SELECT jsonb('["1"]'))) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1
.testcase 220
PRAGMA automatic_index = 1;
SELECT je.value FROM t1
  RIGHT JOIN json_each((SELECT jsonb('["1"]'))) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1

# Same problem, but with text JSON. In this case only the hidden "json"
# column is affected. The JSON must come from a table, not a literal.
#
.testcase 230
CREATE TABLE t4(j);
INSERT INTO t4 VALUES('["1"]');
UPDATE t2 SET d = '["a"]';
PRAGMA automatic_index = 0;
SELECT je.value, je.json FROM t1
  RIGHT JOIN json_each((SELECT j FROM t4)) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1|["1"]
.testcase 240
PRAGMA automatic_index = 1;
SELECT je.value, je.json FROM t1
  RIGHT JOIN json_each((SELECT j FROM t4)) AS je ON 0
  LEFT JOIN t2 ON t2.v=je.value AND concat(a,b,c,d,e)
  RIGHT JOIN t3 ON 1;
.check 1|["1"]
.endif

#-----------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/b331dd6ded
# 2026-12-17
#
# When a value with the JSON subtype is written to a table, the subtype must
# not be visible to json_quote() when it is used in an index expression. The
# subtype is not stored in the table, so the index would be inconsistent.
#
.open :memory:
.testcase 300
CREATE TABLE t1(c0);
CREATE INDEX i1 ON t1(json_quote(c0));
INSERT INTO t1 VALUES(json('[1]'));
PRAGMA integrity_check;
.check ok
.testcase 310
SELECT count(*) FROM t1 WHERE json_quote(c0) = '"[1]"';
.check 1
.testcase 320
CREATE TABLE t2(c0);
CREATE INDEX i2 ON t2(json_quote(c0));
INSERT INTO t2 VALUES(1);
UPDATE t2 SET c0 = json('[1]');
PRAGMA integrity_check;
.check ok

# Same problem with partial indexes, CHECK constraints, generated columns,
# nested expressions and WITHOUT ROWID tables.
#
.testcase 330
CREATE TABLE t3(x);
CREATE INDEX i3 ON t3(x) WHERE json_quote(x)='[1]';
INSERT INTO t3 VALUES(json('[1]'));
PRAGMA integrity_check(t3);
.check ok
.testcase 340
CREATE TABLE t4(x, CHECK( json_quote(x)<>'[1]' ));
INSERT INTO t4 VALUES(json('[1]'));
SELECT count(*) FROM t4;
.check 1
.testcase 350
CREATE TABLE t5(x, g AS (json_quote(x)) STORED);
INSERT INTO t5 VALUES(json('[1]'));
SELECT g=json_quote(x) FROM t5;
.check 1
.testcase 360
CREATE TABLE t6(h AS (g) VIRTUAL, g AS (json(x)) STORED, x, y AS (x) VIRTUAL);
CREATE INDEX i6 ON t6(json_quote(h), json_quote(g), json_quote(y));
INSERT INTO t6 VALUES(json('[1]'));
PRAGMA integrity_check(t6);
.check ok
.testcase 370
CREATE TABLE t7(x, y);
CREATE INDEX i7 ON t7(
  json_array(coalesce(x,json(y)), CASE WHEN y THEN x ELSE +y END)
);
INSERT INTO t7 VALUES(json('[1]'), json('[2]')), (NULL, json('[2]')),
                     (json('[3]'), 1);
PRAGMA integrity_check(t7);
.check ok
.testcase 380
CREATE TABLE t8(x PRIMARY KEY, y) WITHOUT ROWID;
CREATE INDEX i8 ON t8(json_quote(x)) WHERE json_quote(y)<>'[2]';
INSERT INTO t8 VALUES(json('[1]'), json('[2]'));
REPLACE INTO t8 VALUES(json('[1]'), json('[2]'));
UPDATE t8 SET y = json('[2]');
PRAGMA integrity_check(t8);
.check ok
.testcase 390
CREATE TABLE t9(x, g AS (json(x)) VIRTUAL);
CREATE INDEX i9 ON t9(json_quote(g));
INSERT INTO t9 VALUES('[1]');
PRAGMA integrity_check(t9);
.check ok

#-----------------------------------------------------------------------------
# A trigger row in sqlite_schema with a NULL rootpage is a corrupt
# schema.  A read-only database must report it, as a read-write one
# does.  Two attachments of a shared memdb image give the read-write
# and the read-only view without an external file.  This needs ATTACH,
# so the test does not run with --safe.
#
# Reported in sqlite.org/bugs/forumpost/af2938a8e080 bug 43
#
.mode --reset list
.open :memory:
.testcase 400
.dbconfig defensive off
.check defensive off
ATTACH 'file:/bug43?vfs=memdb' AS rw;
CREATE TABLE rw.t1(a);
CREATE TRIGGER rw.r1 AFTER INSERT ON t1 BEGIN SELECT 1; END;
PRAGMA rw.writable_schema=ON;
UPDATE rw.sqlite_schema SET rootpage=NULL WHERE name='r1';
PRAGMA rw.writable_schema=OFF;
.testcase 410
ATTACH 'file:/bug43?vfs=memdb&mode=ro' AS ro;
SELECT count(*) FROM ro.t1;
.check --glob '*rror near line *: malformed database schema (r1)*'
.testcase 420
ATTACH 'file:/bug43?vfs=memdb' AS rw2;
SELECT count(*) FROM rw2.t1;
.check --glob '*rror near line *: malformed database schema (r1)*'

# The .schema command uses shell_add_schema().  Text that starts with
# "create trigger" in lower case must also be cut down to one statement,
# so that a corrupt read-only schema cannot add a dot-command to the
# output of .schema.
#
.testcase 430
SELECT shell_add_schema('create trigger h AFTER INSERT ON t BEGIN SELECT 1;'
       || ' END;' || char(10) || '.print INJECTED' || char(10), NULL, 'h');
.check 'create trigger h AFTER INSERT ON t BEGIN SELECT 1; END;'

#-----------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/5a205dd1c1
# 2026-12-18
#
# A value read from a VIRTUAL generated column has the same subtype as the
# column expression, even if the column is read from an index. But, as for any
# other expression, the subtype does not cross a subquery boundary, whether or
# not the subquery is flattened. STORED columns never have subtypes.
#
.open :memory:
.testcase 500
CREATE TABLE t1(a, gv AS (json_array(a)) VIRTUAL, gs AS (json_array(a)) STORED);
INSERT INTO t1(a) VALUES(1);
SELECT json_array(gs) FROM t1;
.check ["[1]"]
.testcase 510
SELECT json_array(gv) FROM t1;
.check [[1]]
.testcase 520
CREATE INDEX i1 ON t1(gv);
SELECT json_array(gv) FROM t1 INDEXED BY i1 WHERE gv>'';
.check [[1]]
.testcase 530
SELECT json_array(gv) FROM t1 NOT INDEXED WHERE gv>'';
.check [[1]]
.testcase 540
WITH s(x) AS MATERIALIZED (SELECT gv FROM t1 NOT INDEXED)
SELECT json_array(x) FROM s;
.check ["[1]"]
.testcase 550
WITH s(x) AS NOT MATERIALIZED (SELECT gv FROM t1 NOT INDEXED)
SELECT json_array(x) FROM s;
.check ["[1]"]
.testcase 560
SELECT json_array((SELECT gv FROM t1));
.check ["[1]"]
.testcase 570
SELECT json_array(gv), count(*) OVER () FROM t1;
.check [[1]]|1

# In an aggregate query, all references to a column share a single value. If
# any one of them is an argument to a function that uses subtypes, the value
# must not be read from the index.
#
.testcase 580
SELECT gv, json_array(gv), count(*) FROM t1 INDEXED BY i1 WHERE gv>'';
.check [1]|[[1]]|1
.testcase 590
SELECT gv, json_array(gv) FROM t1 INDEXED BY i1 WHERE gv>'' GROUP BY gv;
.check [1]|[[1]]
.testcase 600
SELECT json_array(gv), gv, count(*) FROM t1 INDEXED BY i1 WHERE gv>'';
.check [[1]]|[1]|1

#-----------------------------------------------------------------------------
# 2026-12-19
#
# The P4 operand of virtual table opcodes shows the module name, not
# the address of the virtual table object.  SQL must not be able to learn
# heap addresses using EXPLAIN or bytecode().
#
.if capable('bytecode')
.open :memory:
.testcase 700
SELECT opcode, p4 FROM bytecode('SELECT * FROM json_each(''[1]'')')
 WHERE opcode='VOpen';
.check VOpen|vtab:json_each
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-25T11:48:14Z https://sqlite.org/bugs/forumpost/2026-12-25T11:48:14Z
#
# CREATE TABLE AS uses the affinity that the declared type of each new
# column gives, so that the stored values are the same as if they had
# been inserted later.  A column of a compound SELECT whose first arm is
# a CAST gets the declared type "NUM", and hence NUMERIC affinity.
#
.open :memory:
CREATE TABLE t AS
  SELECT CAST(0 AS INT) AS a, 0 AS b WHERE 0
  UNION ALL SELECT 1.0, 0;
.testcase 800
SELECT sql FROM sqlite_schema WHERE name='t';
.check CREATE TABLE t(a NUM,b)
.testcase 810
SELECT a, typeof(a) FROM t;
.check 1|integer
CREATE INDEX i ON t(a);
UPDATE t SET b=b;
.testcase 820
SELECT count(*) FROM t INDEXED BY i WHERE a/2>0;
.check 0
.testcase 830
SELECT count(*) FROM t NOT INDEXED WHERE a/2>0;
.check 0
.testcase 840
SELECT a, typeof(a) FROM (
  SELECT CAST(0 AS INT) AS a WHERE 0 UNION ALL SELECT 1.0
);
.check 1.0|real

# A FLEXNUM column of a subquery on the right of IN gives FLEXNUM affinity
# to the IN comparison.  The REAL value 44.0 then has FLEXNUM affinity
# applied to it, both as the left operand and as an entry of the IN list,
# and stays REAL.
#
.testcase 850
SELECT 44.0+0 IN (SELECT m FROM (
  SELECT CAST(44 AS REAL) AS m UNION ALL SELECT 55
));
.check 1

# The NEW row of an INSTEAD OF UPDATE trigger on a view gets the column
# affinities of the view.  FLEXNUM affinity leaves a REAL value as REAL,
# even when it could be an integer.
#
.testcase 860
CREATE VIEW v1 AS SELECT CAST(44 AS REAL) AS m UNION ALL SELECT 55;
CREATE TABLE log(a, b);
CREATE TRIGGER v1u INSTEAD OF UPDATE ON v1 BEGIN
  INSERT INTO log VALUES(NEW.m, typeof(NEW.m));
END;
UPDATE v1 SET m=m+0.0 WHERE m=44.0;
SELECT * FROM log;
.check 44.0|real

#-----------------------------------------------------------------------------
# Bug b870d8dad8ad0fbf https://sqlite.org/bugs/info/b870d8dad8ad0fbf
#
# When every term of a compound SELECT casts a column to the same type,
# the result column gets that type and its affinity.  Values stay REAL.
#
.open :memory:
CREATE TABLE north(amount INT);
INSERT INTO north VALUES(3);
CREATE TABLE south(amount INT);
INSERT INTO south VALUES(7);
CREATE TABLE r AS
  SELECT CAST(amount AS REAL) AS amount FROM north
  UNION ALL
  SELECT CAST(amount AS REAL) FROM south;
.testcase 900
SELECT sql FROM sqlite_schema WHERE name='r';
.check CREATE TABLE r(amount REAL)
.testcase 910
SELECT amount, typeof(amount), amount/2 FROM r ORDER BY amount;
.check 3.0|real|1.5 7.0|real|3.5
CREATE TABLE r2 AS VALUES(CAST(3 AS REAL)),(CAST(7 AS REAL));
.testcase 920
SELECT sql FROM sqlite_schema WHERE name='r2';
.check CREATE TABLE r2(column1 REAL)
.testcase 930
SELECT column1, typeof(column1) FROM r2 ORDER BY 1;
.check 3.0|real 7.0|real

#-----------------------------------------------------------------------------
# Bug 2026-12-27T04:20:09Z https://sqlite.org/bugs/forumpost/2026-12-27T04:20:09Z
#
# A subquery in an expression can refer to a column of a FROM-clause
# subquery.  Give the FROM-clause subquery its types first, so that the
# column keeps its affinity and collating sequence.
#
.open :memory:
CREATE TABLE t1(a TEXT);
INSERT INTO t1 VALUES('1');
CREATE TABLE t2(b TEXT COLLATE NOCASE);
INSERT INTO t2 VALUES('abc');
.testcase 1000
SELECT count(*) FROM (SELECT a AS x FROM t1)
 WHERE EXISTS(SELECT 1 FROM (SELECT x AS y) WHERE y=1);
.check 1
.testcase 1010
SELECT count(*) FROM (SELECT b AS x FROM t2)
 WHERE EXISTS(SELECT 1 FROM (SELECT x AS y) WHERE y='ABC');
.check 1
.testcase 1020
SELECT count(*) FROM (SELECT x FROM (SELECT a AS x FROM t1))
 WHERE EXISTS(SELECT 1 FROM (SELECT x AS y) WHERE y=1);
.check 1
.testcase 1030
SELECT count(*) FROM (SELECT a AS x FROM t1 UNION ALL SELECT a FROM t1)
 WHERE EXISTS(SELECT 1 FROM (SELECT x AS y) WHERE y=1);
.check 2
