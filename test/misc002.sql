#!sqlite3
#
# 2026-11-09
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#

# All tests in this module assume virtual tables exist
#
.if NOT capable('vtab')
.exit
.endif

#***********************************************************************
#
# A multi-row VALUES clause on the left of a compound operator should
# not override an explicit COLLATE on the right-hand operand. A
# multi-row VALUES is equivalent to SELECT ... UNION ALL SELECT ...
#
#   https://sqlite.org/bugs/forumpost/b8c24e4914
#
.open :memory:
.mode list

.testcase 100
SELECT 'a' UNION ALL SELECT 'A' EXCEPT SELECT 'A' COLLATE NOCASE;
.check ''

.testcase 110
VALUES('a') EXCEPT SELECT 'A' COLLATE NOCASE;
.check ''

.testcase 120
VALUES('a'),('A') EXCEPT SELECT 'A' COLLATE NOCASE;
.check ''

.testcase 130
VALUES('a'), ('A' COLLATE NOCASE) EXCEPT SELECT 'A';
.check ''

.testcase 140
VALUES('a' COLLATE NOCASE), ('A') EXCEPT SELECT 'A';
.check ''

.testcase 200
SELECT 'a' UNION ALL SELECT 'A' UNION SELECT 'A' COLLATE NOCASE;
.check A

.testcase 210
VALUES('a'),('A') UNION SELECT 'A' COLLATE NOCASE;
.check A

.testcase 220
VALUES('a'), ('A' COLLATE NOCASE) UNION SELECT 'A';
.check A

.testcase 230
VALUES('a' COLLATE NOCASE), ('A') UNION SELECT 'A';
.check A

.open :memory:

.testcase 300
CREATE TABLE t1(a INTEGER PRIMARY KEY, u INT UNIQUE, b INT, c);
INSERT INTO t1 VALUES(1, 1, 0, 'start');
INSERT INTO t1 VALUES(1, 2, '5.0', NULL) ON CONFLICT(a) DO UPDATE SET c=excluded.b;
SELECT typeof(c), c FROM t1;
.check integer|5

.testcase 310
INSERT INTO t1 VALUES(1, 2, '5.0', NULL)
  ON CONFLICT(a) DO UPDATE SET c='matched' WHERE excluded.b=5;
SELECT c FROM t1;
.check matched

.testcase 320
UPDATE t1 SET c='start';
INSERT INTO t1 VALUES(2, 1, '5.0', NULL) ON CONFLICT(u) DO UPDATE SET c=excluded.b;
SELECT typeof(c), c FROM t1;
.check integer|5

.testcase 330
INSERT INTO t1 VALUES(2, 1, '5.0', NULL)
  ON CONFLICT(u) DO UPDATE SET c='matched' WHERE excluded.b=5;
SELECT c FROM t1;
.check matched

# TEXT affinity: integer 5 should become text '5' in excluded.b
.testcase 400
CREATE TABLE t2(a INTEGER PRIMARY KEY, b TEXT, c);
INSERT INTO t2 VALUES(1, 'x', NULL);
INSERT INTO t2 VALUES(1, 5, NULL) ON CONFLICT(a) DO UPDATE SET c=excluded.b;
SELECT typeof(c), c FROM t2;
.check text|5

.if capable('rtree')
# R-Tree: if a node blob exceeds SQLITE_LIMIT_LENGTH, nodeWrite() ignores
# the SQLITE_TOOBIG from sqlite3_bind_blob() and stores a NULL node,
# corrupting the table.
#
#   https://sqlite.org/bugs/forumpost/38492ae5dc
#
.open :memory:

.testcase 500
CREATE VIRTUAL TABLE rt USING rtree(id, x0, x1);
INSERT INTO rt VALUES(1, 0, 10);
.limit length 100
INSERT INTO rt VALUES(2, 5, 6);
.check -glob "*rror near line *: string or blob too big*"

.testcase 510
.limit length 1000000
SELECT nodeno, typeof(data) FROM rt_node;
SELECT * FROM rt;
PRAGMA integrity_check;
.check <<END
1|blob
1|0.0|10.0
ok
END
.endif /* if capable('rtree') */

# The CLI's own text should not be subject to SQLITE_LIMIT_LENGTH.
# That includes the "Error near line N of FILE:" prefix, the .check
# pattern, and heredoc text.  Test 521 uses a 40-character script name
# so that the prefix alone is longer than the 50 byte limit.
#
.open :memory:
.testcase 520
SELECT writefile('misc02-520-xxxxxxxxxxxxxxxxxxxxxxxxx.sql',
                 'SELECT zeroblob(200);');
.check 21
.testcase 521
.limit length 50
.read misc02-520-xxxxxxxxxxxxxxxxxxxxxxxxx.sql
.check -glob "*rror near line 1 of misc02-520-*: string or blob too big*"
.testcase 522
.print xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx+xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
.check xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx+xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
.testcase 523
.print xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx+xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
.check <<END
xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx+xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
END
.limit length 1000000

# An empty heredoc on .read used to crash the CLI.
#
.testcase 530
.read <<END
END
SELECT 42;
.check 42

# Bug 2026-12-05T12:57:03Z sqlite.org/bugs/info/190097530636383a
#
# A heredoc line of 99 bytes or more used to overflow the line buffer
# by one byte.
#
.testcase 540
.read <<END
SELECT length('xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx');
END
.check 80
.testcase 541
.read <<END
SELECT length('xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx');
END
.check 81
.testcase 542
.read <<END
SELECT length('xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx');
END
.check 82

.if capable('geopoly')
# Geopoly: same problem as above for the _shape blob. A 200-vertex polygon is
# 1207 bytes as JSON but 1604 bytes as a blob, so with a 1500 byte limit
# the INSERT succeeds and silently stores a NULL _shape.
#
.open :memory:

.testcase 600
CREATE VIRTUAL TABLE gp USING geopoly();
.limit length 1500
WITH c(i) AS (VALUES(0) UNION ALL SELECT i+1 FROM c WHERE i<199)
INSERT INTO gp(_shape)
  SELECT '[' || group_concat('[' || (i%10) || ',' || (i/10%10) || ']')
             || ',[0,0]]' FROM c;
.check -glob "*rror near line *: string or blob too big*"

.testcase 610
.limit length 1000000
SELECT count(*) FROM gp;
.check 0
.endif /* if capable('geopoly') */



# A declared column type of 16 or more characters that ends in "always"
# (but not "generated always") should be recorded as declared.
#
#   https://sqlite.org/bugs/forumpost/b1d3b87a8c
#
.if capable('vtab')
.open :memory:
.mode list
.testcase 700
CREATE TABLE t7(a longertypealways, b shorttypealways, c generatedalways);
SELECT name, type FROM pragma_table_info('t7');
.check <<END
a|longertypealways
b|shorttypealways
c|generatedalways
END

.testcase 710
CREATE TABLE t8(a integer        always) STRICT;
.check -glob "*rror near line *: unknown datatype for t8.a: \"integer        always\"*"

.testcase 720
CREATE TABLE t9(a integergeneratedalways, b integer generatedalways,
                c xgeneratedalways, d integer xgenerated always,
                e xgenerated always, f integer generated always);
SELECT name, type FROM pragma_table_info('t9');
.check <<END
a|integergeneratedalways
b|integer generatedalways
c|xgeneratedalways
d|integer xgenerated always
e|xgenerated always
f|INTEGER
END

.testcase 730
CREATE TABLE t10(a integergeneratedalways) STRICT;
.check -glob "*rror near line *: unknown datatype for t10.a: \"integergeneratedalways\"*"

# A generated column with no declared type must still have an empty
# type. In a STRICT table it is rejected as missing a datatype.
#
.testcase 740
CREATE TABLE t11(x INT, a generated always as (x+1),
                 b GENERATED    ALWAYS AS (2));
SELECT name, type FROM pragma_table_xinfo('t11');
.check <<END
x|INT
a|
b|
END

.testcase 750
CREATE TABLE t12(x INT, a generated always as (x+1)) STRICT;
.check -glob "*rror near line *: missing datatype for t12.a*"
.endif /* capable('vtab') */

# Forum post 2026-11-09T04:18:04Z sqlite.org/forum/forumpost/f19d79a00a
# Correctly convert ridicuous AI-generated floating point literals.
#
.testcase 800
SELECT CAST( format('0.%.1000000c125e+1000001','0') AS real );
.check 1.25
.testcase 801
SELECT CAST( format('-125%.1000000c1e-1000001','0') AS real );
.check -125.0
.testcase 802
SELECT 1.234e+1000000000000000000000000000000000000000000000000000000000000000000;
.check Inf
.testcase 803
SELECT 1.234e-2000000000000000000000000000000000000000000000000000000000000000000;
.check 0.0
.testcase 804
SELECT 0.0e+4000000000000000000000000000000000000000000000000000000000000000000;
.check 0.0

# A BINARY index on t2.c must not be used to look up a value carried
# across the NOCASE equivalence t2.b=t2.c from t1.a=t2.b (BINARY).
#
#   https://sqlite.org/bugs/forumpost/f71ffd3ada
#
.open :memory:
CREATE TABLE t1(a TEXT);
CREATE TABLE t2(b TEXT COLLATE NOCASE, c TEXT COLLATE NOCASE);
CREATE INDEX t2x ON t2(c COLLATE BINARY);
INSERT INTO t1 VALUES('abc');
INSERT INTO t2 VALUES('abc','ABC');

.testcase 900
SELECT * FROM t1, t2 WHERE t1.a=t2.b AND t2.b=t2.c;
.check abc|abc|ABC

.testcase 910
SELECT count(*) FROM t1, t2 WHERE t1.a=t2.b AND t2.b=t2.c;
.check 1

.testcase 920
SELECT * FROM t1, t2 NOT INDEXED WHERE t1.a=t2.b AND t2.b=t2.c;
.check abc|abc|ABC

# A BINARY equivalence t2.b=t2.c may still be followed to seek a
# NOCASE index on t2.c.
#
.open :memory:
CREATE TABLE t1(a TEXT);
CREATE TABLE t2(b TEXT, c TEXT);
CREATE INDEX t2z ON t2(c COLLATE NOCASE);
INSERT INTO t1 VALUES('abc');
INSERT INTO t2 VALUES('ABC','ABC'), ('abc','ABC'), ('xyz','xyz');

.testcase 930
SELECT * FROM t1, t2 WHERE t2.b=t2.c AND t2.b=t1.a COLLATE NOCASE;
.check abc|ABC|ABC

# Bug 2026-11-08T07:03:28Z sqlite.org/bugs/info/f1c96924c04b74b1
# Unexpected FULL JOIN Result by Zhaokun Xiang
#
.open :memory:
.mode quote
.testcase 1000
CREATE TABLE rt0(c0 INT);
CREATE TABLE vt1(c1 INT);
INSERT INTO vt1 VALUES(1);
CREATE TABLE v0(c0 INT);
INSERT INTO v0 VALUES(1);
.check
.testcase 1001
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0 = 1
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

# Bug 2026-11-08T01:01:03Z sqlite.org/bugs/info/1dc46f0ed986553a
# RIGHT JOIN Drops a Matching Row After Nested FULL JOIN Flattening
# By Zhaokun Xiang
#
.open :memory:
.mode quote
.testcase 1100
CREATE TABLE h0base(a INT);
INSERT INTO h0base VALUES(0);
CREATE VIEW v1(c0, c1) AS
  SELECT 0, 0
    FROM (
      (SELECT 1 AS a WHERE 0) AS l
      FULL JOIN (SELECT 1 AS c0) AS r ON 0
    ) AS s;
CREATE TABLE h1(c1 INT);
INSERT INTO h1 VALUES(0);
.check

.testcase 1101
.testctrl opt -Flatten -q
SELECT ALL v1.c0
  FROM v1
       CROSS JOIN (SELECT * FROM h0base) AS h0
       RIGHT JOIN h1 ON v1.c1 = h1.c1
 WHERE h0.a = 0;
.check 0

.testcase 1102
.testctrl opt +All -q
SELECT ALL v1.c0
  FROM v1
       CROSS JOIN (SELECT * FROM h0base) AS h0
       RIGHT JOIN h1 ON v1.c1 = h1.c1
 WHERE h0.a = 0;
.check 0

# More tests for the 2026-11-08T07:03:28Z problem above: the term that
# was marked as an ON-clause term of the flattened subquery can be any
# kind of expression.
#
.open :memory:
.mode quote
.testcase 1010
CREATE TABLE rt0(c0 INT);
CREATE TABLE vt1(c1 INT);
INSERT INTO vt1 VALUES(1);
CREATE TABLE v0(c0 INT);
INSERT INTO v0 VALUES(1);
.check

.testcase 1011
.testctrl opt -Flatten -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE CASE WHEN s.c0=1 THEN 1 ELSE 0 END
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1012
.testctrl opt +All -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE CASE WHEN s.c0=1 THEN 1 ELSE 0 END
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1013
.testctrl opt -Flatten -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0 IN (1,2)
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1014
.testctrl opt +All -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0 IN (1,2)
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1015
.testctrl opt -Flatten -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0 BETWEEN 1 AND 2
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1016
.testctrl opt +All -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0 BETWEEN 1 AND 2
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1017
.testctrl opt -Flatten -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE coalesce(s.c0,0)=1
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1018
.testctrl opt +All -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE coalesce(s.c0,0)=1
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1019
.testctrl opt -Flatten -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE (s.c0,1) = (1,1)
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1020
.testctrl opt +All -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE (s.c0,1) = (1,1)
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1021
.testctrl opt -Flatten -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0=1 AND CASE s.c0 WHEN 1 THEN 1 END
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

.testcase 1022
.testctrl opt +All -q
SELECT vt1.c1
  FROM (
    SELECT s.c0
      FROM (
        SELECT v0.c0
          FROM v0 NATURAL FULL JOIN (SELECT NULL AS c0) AS r
      ) AS s
     WHERE s.c0=1 AND CASE s.c0 WHEN 1 THEN 1 END
  ) AS a
    CROSS JOIN vt1 ON 1
    FULL OUTER JOIN (SELECT c0 FROM rt0) AS b ON 0
WHERE vt1.c1 IS NOT NULL;
.check 1

# More tests for the 2026-11-08T01:01:03Z problem above.  When OUTER
# JOIN strength reduction makes the left operand of a RIGHT JOIN a
# plain inner-join operand, the TK_IF_NULL_ROW wrappers that the
# flattener previously added must be removed.
#
.open :memory:
.mode quote
.testcase 1200
CREATE TABLE h0base(a INT);
INSERT INTO h0base VALUES(0);
CREATE TABLE h1(c1 INT);
INSERT INTO h1 VALUES(0);
CREATE VIEW v1(c0, c1) AS
  SELECT 0, 0
    FROM (
      (SELECT 1 AS a WHERE 0) AS l
      FULL JOIN (SELECT 1 AS c0) AS r ON 0
    ) AS s;
CREATE VIEW v2(c0, c1, c2) AS
  SELECT 0, 0, s.c0
    FROM (
      (SELECT 1 AS a WHERE 0) AS l
      FULL JOIN (SELECT 1 AS c0) AS r ON 0
    ) AS s;
.check

.testcase 1201
.testctrl opt -Flatten -q
SELECT v2.c0+1, v2.c1 FROM v2 CROSS JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v2.c1=h1.c1 WHERE h0.a=0;
.check 1,0

.testcase 1202
.testctrl opt +All -q
SELECT v2.c0+1, v2.c1 FROM v2 CROSS JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v2.c1=h1.c1 WHERE h0.a=0;
.check 1,0

.testcase 1203
.testctrl opt -Flatten -q
SELECT v1.c0 FROM v1 JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v1.c1=h1.c1 AND h0.a=0 WHERE h0.a=0;
.check 0

.testcase 1204
.testctrl opt +All -q
SELECT v1.c0 FROM v1 JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v1.c1=h1.c1 AND h0.a=0 WHERE h0.a=0;
.check 0

.testcase 1205
.testctrl opt -Flatten -q
SELECT count(*), max(v1.c0) FROM v1 CROSS JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v1.c1=h1.c1 WHERE h0.a=0;
.check 1,0

.testcase 1206
.testctrl opt +All -q
SELECT count(*), max(v1.c0) FROM v1 CROSS JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v1.c1=h1.c1 WHERE h0.a=0;
.check 1,0

.testcase 1207
.testctrl opt -Flatten -q
SELECT (SELECT v1.c0+1) FROM v1 CROSS JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v1.c1=h1.c1 WHERE h0.a=0;
.check 1

.testcase 1208
.testctrl opt +All -q
SELECT (SELECT v1.c0+1) FROM v1 CROSS JOIN (SELECT * FROM h0base) AS h0 RIGHT JOIN h1 ON v1.c1=h1.c1 WHERE h0.a=0;
.check 1

# A row-value IN whose subquery has DISTINCT and LIMIT/OFFSET must not
# lose rows when only some of its columns can drive an index.
#
#   https://sqlite.org/bugs/forumpost/51d85f8cae
#
.open :memory:
CREATE TABLE t(a INT, b INT, c INT);
INSERT INTO t VALUES(1,2,3),(2,1,3),(3,3,3);
CREATE INDEX i1 ON t(b);
CREATE TABLE s(p, q, r);
INSERT INTO s VALUES(2,2,2),(1,2,3),(2,1,3),(3,3,3);

.testcase 1300
SELECT a,b,c FROM t WHERE (a,b,c) IN (SELECT DISTINCT p,q,r FROM s ORDER BY r, p LIMIT 2 OFFSET 1) ORDER BY a;
.check "1,2,3\n2,1,3"

.testcase 1310
SELECT a,b,c FROM t NOT INDEXED WHERE (a,b,c) IN (SELECT DISTINCT p,q,r FROM s ORDER BY r, p LIMIT 2 OFFSET 1) ORDER BY a;
.check "1,2,3\n2,1,3"

# Bug 2026-12-24T12:23:04Z
# The same for a DISTINCT subquery without LIMIT, if the collating
# sequence of DISTINCT is looser than that of the IN comparison.
#
CREATE TABLE allowed(name TEXT COLLATE NOCASE, role TEXT);
INSERT INTO allowed VALUES('Ann','admin'),('ann','guest');
CREATE TABLE login(name TEXT, role TEXT);
INSERT INTO login VALUES('ann','guest'),('Ann','admin');
CREATE INDEX byname ON login(name);
.testcase 1320
SELECT rowid FROM login
 WHERE (name, role) IN (SELECT DISTINCT name, role FROM allowed) ORDER BY 1;
.check "1\n2"
.testcase 1330
UPDATE allowed SET role='admin';
UPDATE login SET role='admin';
SELECT rowid FROM login
 WHERE (name, role) IN (SELECT DISTINCT name, role FROM allowed);
.check 2

# An empty IN () list on the RHS of IS must evaluate to integer 0/1,
# not be treated as IS FALSE / IS TRUE.
#
#   https://sqlite.org/bugs/forumpost/fb5f5b2dac
#   https://sqlite.org/bugs/forumpost/fb2e7f646b
#
.testcase 1400
SELECT 'one' IS (1 IN ()), 'one' IS (1 IN (SELECT 1 WHERE 0)), 'one' IS 0;
.check 0,0,0

.testcase 1410
SELECT 2 IS (1 NOT IN ()), 2 IS 1;
.check 0,0

.testcase 1420
SELECT '' IS 0, '' IS (0 IN ()), '' IS FALSE;
.check 0,0,1

.testcase 1430
SELECT '' IS NOT 0, '' IS NOT (0 IN ()), '' IS NOT FALSE;
.check 1,1,0

.testcase 1440
SELECT '' IS (length('') IN ()), 0 IS (0 IN ()), typeof(0 IN ());
.check "0,1,'integer'"

.testcase 1450
SELECT (0 IN ()) + 1, (0 IN ()) = 0, CASE WHEN (0 IN ()) THEN 1 ELSE 0 END;
.check 1,1,0

.testcase 1460
SELECT x'' IS (0 IN ()), x'' IS NOT (0 IN ());
.check 0,1

.testcase 1470
SELECT '' IS (0 NOT IN ()), 'x' IS NOT (0 NOT IN ());
.check 0,1

.testcase 1480
CREATE TABLE t1480(c1 TEXT);
INSERT INTO t1480 VALUES('a');
SELECT count(*) FROM t1480 WHERE TRIM(c1,c1) IS (-693048757 IN ());
.check 0

# WHERE-clause constant propagation must not substitute a constant for
# a no-affinity column on the LHS of a comparison whose RHS has TEXT
# affinity. Here x=b compares with TEXT affinity, so x=1.0 must not
# be used to rewrite x=b as 1.0=b.
#
#   https://sqlite.org/bugs/forumpost/e4bbd1c242
#
.testcase 1500
CREATE TABLE t1500a(a INT);
CREATE TABLE t1500b(b TEXT);
INSERT INTO t1500a VALUES(1);
INSERT INTO t1500b VALUES('1.0'),('1');
WITH c AS MATERIALIZED (SELECT a+0 AS x FROM t1500a)
  SELECT x, b FROM c, t1500b WHERE x=b AND x=1.0;
.check 1,'1'

.testcase 1510
WITH c AS MATERIALIZED (SELECT a+0 AS x FROM t1500a)
  SELECT x, b FROM c, t1500b WHERE b=x AND x=1.0;
.check 1,'1'

.testcase 1520
SELECT x, b FROM (SELECT a+0 AS x FROM t1500a LIMIT 5), t1500b
  WHERE x=b AND x=1.0;
.check 1,'1'

# EXISTS(SELECT DISTINCT ... LIMIT ... OFFSET ...) must honor the DISTINCT
# when applying the OFFSET. Here the DISTINCT subquery returns no rows.
#
#   https://sqlite.org/bugs/forumpost/7b2bd78913
#
.testcase 1530
CREATE TABLE t1530(b);
INSERT INTO t1530 VALUES(1),(1);
SELECT EXISTS(SELECT DISTINCT b FROM t1530 LIMIT 1 OFFSET 1);
.check 0

.testcase 1540
SELECT count(*) FROM t1530 
 WHERE EXISTS(SELECT DISTINCT b FROM t1530 LIMIT 1 OFFSET 1);
.check 0

.testcase 1550
CREATE TABLE t1550(b, c);
INSERT INTO t1550 VALUES(1,1),(1,2),(2,3),(NULL,4),(NULL,5);
CREATE INDEX t1550b ON t1550(b);
SELECT EXISTS(SELECT DISTINCT b FROM t1550 LIMIT 1 OFFSET 2),
       EXISTS(SELECT DISTINCT b FROM t1550 LIMIT 1 OFFSET 3),
       EXISTS(SELECT DISTINCT b, c>1 FROM t1550 LIMIT 1 OFFSET 3),
       EXISTS(SELECT DISTINCT b, c>1 FROM t1550 LIMIT 1 OFFSET 4),
       EXISTS(SELECT DISTINCT count(*) FROM t1550 GROUP BY b LIMIT 1 OFFSET 1),
       EXISTS(SELECT DISTINCT count(*) FROM t1550 GROUP BY b LIMIT 1 OFFSET 2);
.check 1,0,1,0,1,0

.testcase 1560
SELECT x.c, EXISTS(
  SELECT DISTINCT c>2 FROM t1550 WHERE t1550.b IS x.b LIMIT 1 OFFSET 1
) FROM t1550 AS x ORDER BY x.c;
.check '1,0 2,0 3,0 4,0 5,0'

# A single-row INSERT ... VALUES that fails an immediate FK constraint
# after a deferred FK on the same row has already been counted must not
# leave the deferred-constraint counter incremented.
#
#   https://sqlite.org/bugs/forumpost/5f8d8118f7
#
.testcase 1570
PRAGMA foreign_keys=ON;
CREATE TABLE p1570(a INTEGER PRIMARY KEY);
CREATE TABLE q1570(a INTEGER PRIMARY KEY);
CREATE TABLE c1570(x REFERENCES p1570,
                   y REFERENCES q1570 DEFERRABLE INITIALLY DEFERRED);
BEGIN;
INSERT INTO c1570 VALUES(1,1);
.check -glob "*rror near line *: FOREIGN KEY constraint failed*"

.testcase 1580
COMMIT;
SELECT count(*), 'ok' FROM c1570;
.check 0,'ok'

.testcase 1590
ROLLBACK;
PRAGMA foreign_keys=OFF;
.check -glob "*"

# A DELETE inside a transaction that fails with an FK error because a
# BEFORE trigger with RAISE(IGNORE) blocks part of an ON DELETE CASCADE
# must be rolled back, as it is in autocommit mode.
#
#   https://sqlite.org/bugs/forumpost/791eb054fd
#
.testcase 1600
PRAGMA foreign_keys=ON;
CREATE TABLE p1600(id INTEGER PRIMARY KEY);
CREATE TABLE c1600(id INTEGER PRIMARY KEY,
                   r REFERENCES p1600(id) ON DELETE CASCADE);
INSERT INTO p1600 VALUES(1),(2),(3),(4);
INSERT INTO c1600 VALUES(1,1),(2,2),(3,3),(4,4);
CREATE TRIGGER t1600 BEFORE DELETE ON c1600 WHEN old.id=3 BEGIN
  SELECT RAISE(IGNORE);
END;
BEGIN;
DELETE FROM p1600;
.check -glob "*rror near line *: FOREIGN KEY constraint failed*"

.testcase 1610
SELECT (SELECT count(*) FROM p1600), (SELECT count(*) FROM c1600);
PRAGMA foreign_key_check;
.check 4,4

.testcase 1620
COMMIT;
.check -glob "*"

# Same again with ON DELETE SET NULL and a BEFORE UPDATE trigger.
.testcase 1630
CREATE TABLE p1630(id INTEGER PRIMARY KEY);
CREATE TABLE c1630(id INTEGER PRIMARY KEY,
                   r REFERENCES p1630(id) ON DELETE SET NULL);
INSERT INTO p1630 VALUES(1),(2),(3),(4);
INSERT INTO c1630 VALUES(1,1),(2,2),(3,3),(4,4);
CREATE TRIGGER t1630 BEFORE UPDATE ON c1630 WHEN old.id=3 BEGIN
  SELECT RAISE(IGNORE);
END;
BEGIN;
DELETE FROM p1630;
.check -glob "*rror near line *: FOREIGN KEY constraint failed*"

.testcase 1640
SELECT (SELECT count(*) FROM p1630), (SELECT count(r) FROM c1630);
PRAGMA foreign_key_check;
.check 4,4

.testcase 1650
COMMIT;
PRAGMA foreign_keys=OFF;
.check -glob "*"

# Bug 2026-11-04T20:19:36Z sqlite.org/bugs/info/311551f464e58d18
# two-argument substr(X, -9223372036854775808) drops the last character of X
#
.mode quote -quote relaxed
.testcase 1700
SELECT substr('abc',-100), substr('abc',-9223372036854775807);
.check abc,abc
.testcase 1701
SELECT substr('abc',-9223372036854775808), substr(x'616263',-9223372036854775808);
.check abc,x'616263'

# Bug sqlite.org/bugs/forumpost/93e321362f
# A single-row REPLACE that deletes a row to resolve a UNIQUE conflict,
# and then fails while computing a later index key, must roll back the
# deletion when run inside a transaction.
#
.testcase 1800
CREATE TABLE t1800(k INTEGER PRIMARY KEY, a, b);
CREATE INDEX t1800b ON t1800(abs(b));
CREATE UNIQUE INDEX t1800a ON t1800(a);
INSERT INTO t1800 VALUES(1,1,1),(2,2,2);
BEGIN;
REPLACE INTO t1800(a,b) VALUES(1,-9223372036854775807-1);
.check -glob "*rror near line *: integer overflow*"
.testcase 1810
SELECT * FROM t1800;
.check "1,1,1\n2,2,2"
.testcase 1820
INSERT OR IGNORE INTO t1800 VALUES(1,1,1);
UPDATE OR REPLACE t1800 SET a=1, b=-9223372036854775807-1 WHERE k=2;
.check -glob "*rror near line *: integer overflow*"
.testcase 1830
SELECT * FROM t1800;
COMMIT;
.check "1,1,1\n2,2,2"

# Same again, but the error is raised by the WHERE clause of a partial index.
#
.testcase 1840
CREATE TABLE t1840(k INTEGER PRIMARY KEY, a, b);
CREATE INDEX t1840b ON t1840(b) WHERE abs(b)>0;
CREATE UNIQUE INDEX t1840a ON t1840(a);
INSERT INTO t1840 VALUES(1,1,1),(2,2,2);
BEGIN;
REPLACE INTO t1840(a,b) VALUES(1,-9223372036854775807-1);
.check -glob "*rror near line *: integer overflow*"
.testcase 1850
SELECT * FROM t1840;
COMMIT;
.check "1,1,1\n2,2,2"

# Bug sqlite.org/bugs/forumpost/d5684dd903
# A multi-row UPDATE or INSERT that fails inside an aggregate function must
# roll back the rows it has already changed when run inside a transaction.
# The percentile() fraction k*30 is out of range for k=4.
#
.testcase 1900
CREATE TABLE t1900(k INTEGER PRIMARY KEY, b INT);
INSERT INTO t1900 VALUES(1,1),(2,2),(3,3),(4,4);
CREATE TABLE t1900b(k INT, x INT);
INSERT INTO t1900b VALUES(1,100),(2,200),(3,9223372036854775807),(3,1),(4,400);
BEGIN;
UPDATE t1900 SET b=(SELECT percentile(x, t1900b.k*30) FROM t1900b
                    WHERE t1900b.k=t1900.k);
.check -glob "*rror near line *: the fraction argument to percentile()*"
.testcase 1901
SELECT * FROM t1900;
COMMIT;
.check "1,1\n2,2\n3,3\n4,4"

# INSERT ... SELECT with the same correlated aggregate subquery.
.testcase 1902
CREATE TABLE t1900c(k, s);
BEGIN;
INSERT INTO t1900c
  SELECT k, (SELECT percentile(x, t1900b.k*30) FROM t1900b
             WHERE t1900b.k=t1900.k) FROM t1900;
.check -glob "*rror near line *: the fraction argument to percentile()*"
.testcase 1903
SELECT count(*) FROM t1900c;
COMMIT;
.check 0

# INSERT ... SELECT with GROUP BY. The error occurs in the aggregate for
# the last group, after the earlier groups have been inserted.
.testcase 1904
CREATE TABLE t1900d(k, s);
BEGIN;
INSERT INTO t1900d
  SELECT k, percentile(x, k*30) FROM t1900b GROUP BY k ORDER BY k;
.check -glob "*rror near line *: the fraction argument to percentile()*"
.testcase 1905
SELECT count(*) FROM t1900d;
COMMIT;
.check 0

# A window function.  The fraction changes after the first row.
.testcase 1906
CREATE TABLE t1900e(k, s);
BEGIN;
INSERT INTO t1900e SELECT k, percentile(x, k*30) OVER (ORDER BY k) FROM t1900b;
.check -glob "*rror near line *: the fraction argument to percentile()*"
.testcase 1907
SELECT count(*) FROM t1900e;
COMMIT;
.check 0

# Bug sqlite.org/bugs/forumpost/83b29c74b2
# A multi-row UPDATE or INSERT that fails inside json_each() or another
# table-valued function must roll back the rows it has already changed
# when run inside a transaction.
#
.testcase 1950
CREATE TABLE t1950(k INTEGER PRIMARY KEY, j TEXT, n INT);
INSERT INTO t1950 VALUES(1,'[1]',0),(2,'[1,2]',0),(3,'[1,2',0);
BEGIN;
UPDATE t1950 SET n=(SELECT count(*) FROM json_each(t1950.j));
.check -glob "*rror near line *: malformed JSON*"
.testcase 1951
SELECT * FROM t1950;
COMMIT;
.check "1,[1],0\n2,[1,2],0\n3,[1,2,0"

# INSERT ... SELECT from a join with json_each().
.testcase 1952
CREATE TABLE t1950b(v);
BEGIN;
INSERT INTO t1950b SELECT e.value FROM t1950, json_each(t1950.j) e;
.check -glob "*rror near line *: malformed JSON*"
.testcase 1953
SELECT count(*) FROM t1950b;
COMMIT;
.check 0

# json_tree().
.testcase 1954
UPDATE t1950 SET n=0;
BEGIN;
UPDATE t1950 SET n=(SELECT count(*) FROM json_tree(t1950.j));
.check -glob "*rror near line *: malformed JSON*"
.testcase 1955
SELECT * FROM t1950;
COMMIT;
.check "1,[1],0\n2,[1,2],0\n3,[1,2,0"

# pragma_table_info() with an unknown schema argument on the last row.
.testcase 1956
CREATE TABLE t1950c(k INTEGER PRIMARY KEY, s TEXT, n INT);
INSERT INTO t1950c VALUES(1,'main',0),(2,'main',0),(3,'nosuchdb',0);
BEGIN;
UPDATE t1950c SET n=(SELECT count(*) FROM pragma_table_info('t1950c', s));
.check -glob "*rror near line *: unknown database*"
.testcase 1957
SELECT * FROM t1950c;
COMMIT;
.check "1,main,0\n2,main,0\n3,nosuchdb,0"

# Bug sqlite.org/bugs/forumpost/1a7eb564ec
# An "INSERT INTO parent SELECT * FROM" statement must not use the xfer
# optimization if FKs are enabled and "parent" is a parent table.
#
.testcase 1960
PRAGMA foreign_keys=ON;
CREATE TABLE p1960(a INTEGER PRIMARY KEY, b);
CREATE TABLE c1960(x REFERENCES p1960(a) DEFERRABLE INITIALLY DEFERRED);
CREATE TABLE s1960(a INTEGER PRIMARY KEY, b);
INSERT INTO s1960 VALUES(5,'five');
BEGIN;
INSERT INTO c1960 VALUES(5);
INSERT INTO p1960 SELECT * FROM s1960;
COMMIT;
SELECT * FROM p1960, c1960;
.check "5,five,5"

.open :memory:
.testcase 1961
CREATE TABLE p1961(a PRIMARY KEY, b) WITHOUT ROWID;
CREATE TABLE c1961(x REFERENCES p1961(a));
CREATE TABLE s1961(a PRIMARY KEY, b) WITHOUT ROWID;
INSERT INTO s1961 VALUES(5,'five');
PRAGMA foreign_keys=ON;
PRAGMA defer_foreign_keys=ON;
BEGIN;
INSERT INTO c1961 VALUES(5);
INSERT INTO p1961 SELECT * FROM s1961;
COMMIT;
SELECT * FROM p1961, c1961;
.check "5,five,5"
.open :memory:

# INSERT INTO d SELECT * FROM s INDEXED BY no_such_index must fail with
# "no such index", even when the transfer optimization would otherwise
# apply.
#
#   https://sqlite.org/bugs/forumpost/8291e732fa
#
.open :memory:
.testcase 1970
CREATE TABLE s1970(a, b);
CREATE TABLE d1970(a, b);
INSERT INTO s1970 VALUES(1,2);
INSERT INTO d1970 SELECT * FROM s1970 INDEXED BY no_such_index;
.check -glob "*rror near line *: no such index: no_such_index*"
.testcase 1971
SELECT count(*) FROM d1970;
.check 0

# A CAST() expression used as an ALTER TABLE ADD COLUMN default must
# evaluate to the same value for rows that existed before the ALTER as
# for rows inserted afterwards.
#
#   https://sqlite.org/bugs/forumpost/ef0897eb6f
#
.open :memory:
.testcase 1980
CREATE TABLE t1980(a);
INSERT INTO t1980 VALUES(1);
ALTER TABLE t1980 ADD COLUMN c1 DEFAULT (CAST('1e5' AS INTEGER));
ALTER TABLE t1980 ADD COLUMN c2 DEFAULT (CAST(1.0 AS NUMERIC));
INSERT INTO t1980(a) VALUES(2);
SELECT a, c1, c2, typeof(c2) FROM t1980 ORDER BY a;
.check "1,1,1.0,real 2,1,1.0,real"
.testcase 1981
CREATE TABLE t1981(a);
INSERT INTO t1981 VALUES(1);
ALTER TABLE t1981 ADD COLUMN c1 DEFAULT (CAST('9.2233720368547758e18' AS INTEGER));
INSERT INTO t1981(a) VALUES(2);
SELECT a, c1 FROM t1981 ORDER BY a;
.check "1,9 2,9"

# A RANGE frame with an N FOLLOWING/PRECEDING offset over ORDER BY ... DESC
# must not include the current row when that row holds the smallest
# possible integer (-9223372036854775808).
#
#   https://sqlite.org/bugs/forumpost/83453a3687
#
.open :memory:
.testcase 1990
CREATE TABLE t1990(o INTEGER);
INSERT INTO t1990 VALUES(-9223372036854775808),(-9223372036854775807),(5);
SELECT o, count(*) OVER (
  ORDER BY o DESC RANGE BETWEEN 1 FOLLOWING AND UNBOUNDED FOLLOWING
) FROM t1990 ORDER BY o DESC;
.check "5,2 -9223372036854775807,1 -9223372036854775808,0"
.testcase 1991
SELECT o, count(*) OVER (
  ORDER BY o DESC RANGE BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING
) FROM t1990 ORDER BY o DESC;
.check "5,0 -9223372036854775807,1 -9223372036854775808,2"
.testcase 1992
SELECT o, count(*) OVER (
  ORDER BY o ASC RANGE BETWEEN UNBOUNDED PRECEDING AND 1 PRECEDING
) FROM t1990 ORDER BY o DESC;
.check "5,2 -9223372036854775807,1 -9223372036854775808,0"

# PRAGMA integrity_check must judge the datatype of every column correctly,
# even after problems have been reported for earlier columns of the same row.
#
#   https://sqlite.org/bugs/forumpost/358073c2fa
#
.open :memory:
.dbconfig defensive off
.testcase 2000
CREATE TABLE t2000(a, b, c);
INSERT INTO t2000 VALUES(1, '2', '3');
CREATE TABLE t2001(a, b, c);
INSERT INTO t2001 VALUES(1, '2', 3);
PRAGMA writable_schema=ON;
UPDATE sqlite_schema SET sql='CREATE TABLE t2000(a TEXT, b INT, c INT)'
 WHERE name='t2000';
UPDATE sqlite_schema SET sql='CREATE TABLE t2001(a TEXT, b INT, c INT DEFAULT ''x'')'
 WHERE name='t2001';
PRAGMA writable_schema=RESET;
PRAGMA integrity_check(t2000);
.check <<END
NUMERIC value in t2000.a
TEXT value in t2000.b
TEXT value in t2000.c
END
.testcase 2001
PRAGMA integrity_check(t2001);
.check <<END
NUMERIC value in t2001.a
TEXT value in t2001.b
END

# The integrity_check prefetch of the right-most column must be correct
# when a VIRTUAL generated column precedes the INTEGER PRIMARY KEY.
#
#   https://sqlite.org/bugs/forumpost/a8b0a1e18e
#
.open :memory:
.testcase 2010
CREATE TABLE t2010(v AS (1) VIRTUAL, x INTEGER PRIMARY KEY, c INT DEFAULT 'x');
INSERT INTO t2010(x,c) VALUES(1, 5);
PRAGMA integrity_check(t2010);
.check ok

# On a WITHOUT ROWID table, a PRIMARY KEY column repeated with a different
# collation is stored twice in the record, so the record holds more fields
# than there are non-VIRTUAL columns. The integrity_check prefetch must
# still read the right-most field.
#
.open :memory:
.testcase 2020
CREATE TABLE t2020(a, b INT DEFAULT 'x', PRIMARY KEY(a, a COLLATE nocase))
  WITHOUT ROWID;
INSERT INTO t2020 VALUES('A', 5);
PRAGMA integrity_check(t2020);
.check ok

# A DEFAULT expression of the form "x IS TRUE" or "x IS FALSE" must
# evaluate the left operand as a boolean, as it does in a SELECT.
#
#   https://sqlite.org/bugs/forumpost/236747ce3c
#
.open :memory:
.testcase 2030
CREATE TABLE t2030(k, w DEFAULT (0.5 IS TRUE), y DEFAULT (2 IS TRUE),
                   z DEFAULT ('abc' IS FALSE), v DEFAULT (2 IS NOT TRUE));
INSERT INTO t2030(k) VALUES(1);
SELECT w, y, z, v FROM t2030;
.check 1,1,1,0

# A VALUES view used twice in a self-join. The second reference must not
# reuse a materialization of the first in which unused columns were
# replaced by NULL.
#
#   https://sqlite.org/bugs/forumpost/c227cc0f81
#
.open :memory:
.testcase 2040
.mode list
CREATE VIEW v2040(c0, c1) AS VALUES(-0.5, '0'), (NULL, '1');
SELECT a.c1, b.c1, quote(b.c0) FROM v2040 a, v2040 b;
.check <<END
0|0|-0.5
0|1|NULL
1|0|-0.5
1|1|NULL
END

# Same problem with a UNION ALL view whose head (right-most) SELECT
# has a literal NULL in a column the first reference does not use.
#
.testcase 2041
CREATE TABLE t2041(x, y);
INSERT INTO t2041 VALUES(-0.5, '0');
CREATE VIEW v2041(c0, c1) AS SELECT x, y FROM t2041 UNION ALL SELECT NULL, '1';
SELECT a.c1, b.c1, quote(b.c0) FROM v2041 a, v2041 b;
.check <<END
0|0|-0.5
0|1|NULL
1|0|-0.5
1|1|NULL
END

# Three-way UNION ALL view, literal NULL only in the head SELECT.
#
.testcase 2042
CREATE VIEW v2042(c0, c1) AS
  SELECT x, y FROM t2041 UNION ALL SELECT 7, '2' UNION ALL SELECT NULL, '1';
SELECT a.c1, b.c1, quote(b.c0) FROM v2042 a, v2042 b ORDER BY 1, 2;
.check <<END
0|0|-0.5
0|1|NULL
0|2|7
1|0|-0.5
1|1|NULL
1|2|7
2|0|-0.5
2|1|NULL
2|2|7
END

# https://sqlite.org/bugs/forumpost/e42a88c983
# Row-value comparison with a COLLATE on only its second element.
# The first pair is compared using the column's NOCASE collation, so
# a BINARY index on (a,b) must not be used to answer the constraint.
#
.testcase 2050
CREATE TABLE t2050(a TEXT COLLATE NOCASE, b TEXT COLLATE NOCASE);
INSERT INTO t2050 VALUES('B','a'),('C','a'),('b','c'),('c','B'),('b','A'),('a','z');
SELECT a, b FROM t2050 NOT INDEXED WHERE (a,b) > ('b','B' COLLATE BINARY) ORDER BY 1, 2;
.check <<END
B|a
b|c
C|a
c|B
END

.testcase 2051
CREATE INDEX t2050bin ON t2050(a COLLATE BINARY, b COLLATE BINARY);
SELECT a, b FROM t2050 WHERE (a,b) > ('b','B' COLLATE BINARY) ORDER BY 1, 2;
.check <<END
B|a
b|c
C|a
c|B
END

# Bug 2026-11-05T22:30:27Z sqlite.org/bugs/info/6cb8eb520bc35e73
# Wrong result: base64('QU JD') returns x'4140'; a space inside
# a 4-character group alters the decoded bytes.  By Marius
#
.mode -reset quote
.testcase 2100
SELECT base64('QUJD');
.check "x'414243'"
.testcase 2110
SELECT base64('QU JD');
.check "x'414243'"
.testcase 2120
SELECT base64('Q UJD');
.check "x'414243'"
.testcase 2130
SELECT base64('QUJ D');
.check "x'414243'"
.testcase 2140
SELECT base64('QUJD QUJD');
.check "x'414243414243'"
.testcase 2150
SELECT base64('<QUJD>');
.check "x'414243'"
.testcase 2160
SELECT base64('QUJD*QUJD');
.check "x'414243414243'"

# Bug 2026-11-04T00:58:35Z sqlite.org/bugs/forumpost/1ee5d08904
# Wrong result: y='1' AND (x,z) IN (SELECT c,a FROM t1) via index on
# (y,x,z) misses a row if t1.a has a NULL.  By Marius
#
.mode -reset quote
.testcase 2200
CREATE TABLE t2200a(a, c);
INSERT INTO t2200a VALUES('a',1),(NULL,0);
CREATE TABLE t2200b(x, y INT, z, w);
INSERT INTO t2200b VALUES(1,1,'a',2);
CREATE INDEX t2200bi ON t2200b(y,x,z);
SELECT w, x, z FROM t2200b NOT INDEXED
 WHERE y='1' AND (x,z) IN (SELECT c,a FROM t2200a);
.check "2,1,'a'"
.testcase 2210
SELECT w, x, z FROM t2200b
 WHERE y='1' AND (x,z) IN (SELECT c,a FROM t2200a);
.check "2,1,'a'"

# Further cases for bug 2026-11-04T00:58:35Z (forumpost/1ee5d08904).
# A NULL in any column of a row of the IN subquery must not cause the
# OP_IfNoHope early-out to run on prefix registers that have not had
# affinity applied.
#
.mode -reset list
.testcase 2220
CREATE TABLE t2220r1(a, c);
INSERT INTO t2220r1 VALUES('a',1),(NULL,0),(NULL,2);
CREATE TABLE t2220t(x, y INT, z, w, v);
INSERT INTO t2220t VALUES(1,1,'a',2,'v1'),(1,1,'b',3,'v2'),(2,1,'a',4,'v3');
CREATE INDEX t2220t_yxz ON t2220t(y,x,z);
SELECT v FROM t2220t WHERE y='1' AND (x,z) IN (SELECT c,a FROM t2220r1)
 ORDER BY v;
.check v1

# IN loop runs in reverse (OP_Last/OP_Prev) on a DESC index.
.testcase 2230
CREATE TABLE t2230(x, y INT, z, w, v);
INSERT INTO t2230 SELECT * FROM t2220t;
CREATE INDEX t2230_d ON t2230(y, x DESC, z DESC);
SELECT v FROM t2230 WHERE y='1' AND (x,z) IN (SELECT c,a FROM t2220r1);
.check v1

# Three-column row value, NULL in second or third column.
.testcase 2240
CREATE TABLE t2240(x, y INT, z, w, v);
INSERT INTO t2240 SELECT * FROM t2220t;
CREATE INDEX t2240_yxzw ON t2240(y,x,z,w);
CREATE TABLE t2240r3(c, a, d);
INSERT INTO t2240r3 VALUES(1,'a',2),(0,'a',NULL),(0,NULL,5),(1,'b',NULL),(1,'b',3);
SELECT v FROM t2240 WHERE y='1' AND (x,z,w) IN (SELECT c,a,d FROM t2240r3)
 ORDER BY v;
.check <<END
v1
v2
END

# Two nested scalar IN loops on the same index, each with a NULL.
.testcase 2250
CREATE TABLE t2250s1(c); INSERT INTO t2250s1 VALUES(NULL),(1),(2);
CREATE TABLE t2250s2(a); INSERT INTO t2250s2 VALUES(NULL),('a');
SELECT v FROM t2220t
 WHERE y='1' AND x IN (SELECT c FROM t2250s1) AND z IN (SELECT a FROM t2250s2)
 ORDER BY v;
.check <<END
v1
v3
END

# Scalar IN nested outside a row-value IN on the same index.
.testcase 2260
SELECT v FROM t2240
 WHERE y='1' AND x IN (SELECT c FROM t2250s1)
   AND (z,w) IN (SELECT a,d FROM t2240r3)
 ORDER BY v;
.check <<END
v1
v2
END

# LEFT JOIN.
.testcase 2270
CREATE TABLE t2270p(k); INSERT INTO t2270p VALUES(1),(2);
SELECT k, v FROM t2270p LEFT JOIN t2220t
    ON y='1' AND (x,z) IN (SELECT c,a FROM t2220r1)
 ORDER BY k, v;
.check <<END
1|v1
2|v1
END
.testcase 2280
SELECT k, v FROM t2270p LEFT JOIN t2220t
    ON y='1' AND (x,z) IN (SELECT c,a FROM t2220r1 WHERE c=k)
 ORDER BY k, v;
.check <<END
1|v1
2|
END
.testcase 2290
SELECT k, v FROM t2270p LEFT JOIN t2220t
    ON y=k||'' AND (x,z) IN (SELECT c,a FROM t2220r1)
 ORDER BY k, v;
.check <<END
1|v1
2|
END

# No prefix (nPrefix==0, so no OP_IfNoHope).
.testcase 2300
CREATE TABLE t2300(x, z); INSERT INTO t2300 VALUES(1,'a'),(0,NULL);
CREATE INDEX t2300_xz ON t2300(x,z);
SELECT x, z FROM t2300 WHERE (x,z) IN (SELECT c,a FROM t2220r1);
.check 1|a

# Two-column prefix, both needing affinity conversion.
.testcase 2310
CREATE TABLE t2310(x, y INT, z, w INT, v);
INSERT INTO t2310 SELECT * FROM t2220t;
CREATE INDEX t2310_ywxz ON t2310(y,w,x,z);
SELECT v FROM t2310 WHERE y='1' AND w='2' AND (x,z) IN (SELECT c,a FROM t2220r1);
.check v1

# Cases adapted from the patch attached to forumpost/1ee5d08904.
#
# RHS of IN is a VALUES list rather than a subquery.
.testcase 2320
SELECT w, x, z FROM t2200b
 WHERE y='1' AND (x,z) IN (VALUES(1,'a'),(0,NULL));
.check 2|1|a

# No index entry matches the prefix, so the early-out legitimately fires.
.testcase 2330
SELECT w, x, z FROM t2200b
 WHERE y='3' AND (x,z) IN (SELECT c,a FROM t2200a);
.check ""

# Affinity conversion in the other direction: integer probe, TEXT column.
.testcase 2340
CREATE TABLE t2340(x, y TEXT, z, w);
INSERT INTO t2340 VALUES(1,'1','a',2);
CREATE INDEX t2340i ON t2340(y,x,z);
SELECT w, x, z FROM t2340
 WHERE y=1 AND (x,z) IN (SELECT c,a FROM t2200a);
.check 2|1|a

# https://sqlite.org/bugs/forumpost/26213fdfb9
#
# The USING column of a FULL JOIN must not acquire REAL affinity from
# the left-hand table when read back through a non-flattened subquery.
.testcase 2400
CREATE TABLE t2400a(a REAL);
CREATE TABLE t2400b(a);
INSERT INTO t2400b VALUES(9007199254740993);
SELECT a FROM t2400a FULL JOIN t2400b USING(a);
.check 9007199254740993

.testcase 2410
SELECT a FROM (SELECT DISTINCT a FROM t2400a FULL JOIN t2400b USING(a));
.check 9007199254740993

.testcase 2420
WITH c(x) AS MATERIALIZED (SELECT a FROM t2400a FULL JOIN t2400b USING(a))
SELECT x, typeof(x) FROM c;
.check 9007199254740993|integer

.testcase 2430
CREATE TABLE t2430 AS SELECT a FROM t2400a FULL JOIN t2400b USING(a);
SELECT a, typeof(a) FROM t2430;
.check 9007199254740993|integer

# USING column read back through a non-flattened subquery. A value from
# the REAL left-hand table is REAL, values from the right-hand table keep
# their original type.
.testcase 2440
CREATE TABLE t2440a(a REAL);
CREATE TABLE t2440b(a);
INSERT INTO t2440a VALUES(1);
INSERT INTO t2440b VALUES(2), (9007199254740993);
SELECT a, typeof(a) FROM (SELECT DISTINCT a FROM t2440a FULL JOIN t2440b USING(a));
.check <<END
1.0|real
2|integer
9007199254740993|integer
END

# Comparing the USING column with text still finds the matching rows.
.testcase 2450
SELECT a FROM t2440a FULL JOIN t2440b USING(a) WHERE a='2';
.check 2

.testcase 2460
SELECT a FROM t2440a FULL JOIN t2440b USING(a) WHERE a='9007199254740993';
.check 9007199254740993

.testcase 2470
SELECT a FROM t2440a FULL JOIN t2440b USING(a) WHERE a='1';
.check 1.0

# Bug 2026-11-05T22:16:57Z sqlite.org/bugs/info/a48742483b6752a9
# Wrong result: json_array_insert() edits an object when the path's
# unquoted key ends in ']'.  By Marius
#
.mode quote -quote off
.testcase 2500
SELECT '{"a]":1,"b":2}' ->> '$.a]';
.check 1
.testcase 2501
SELECT '{"a]":1,"b":2}' ->> '$."a]"';
.check 1
.testcase 2510
SELECT json_valid(jsonb_array_insert('{"a]":1,"b":2}','$.a]',9), 8);
.check --glob "Error*not an array element: '$.a]'"
.testcase 2511
SELECT json_valid(jsonb_array_insert('{"a]":[],"b":2}','$.a][0]',9), 8);
.check 1
.testcase 2520
SELECT json_array_insert('{"k]":"v"}','$.k]','p','$.k]','q');
.check --glob 'Error*not an array element'
.testcase 2521
SELECT json_array_insert('{"k]":[1]}','$.k][0]','p','$.k][0]','q');
.check {"k]":["q","p",1]}
.testcase 2530
SELECT json_array_insert('{"a]":1,"b":2}','$."a]"',9);
.check --glob 'Error*not an array element: ?$."a]"'
.testcase 2531
SELECT json_array_insert('{"a]":[1],"b":2}','$."a]"[0]',9);
.check {"a]":[9,1],"b":2}
.testcase 2540
SELECT json_array_insert('{"a]":1,"b":2}','$.a]',9);
.check --glob "Error*not an array element: '$.a]'"
.testcase 2541
SELECT json_array_insert('{"a]":[1,2,3],"b":2}','$.a][1]',9);
.check {"a]":[1,9,2,3],"b":2}

# Bug 2026-11-05T22:16:10Z sqlite.org/bugs/info/8f2169fa24
# json_array_insert(X,'$',V) returns X unchanged instead of
# raising "not an array element".  By Marius
#
.testcase 2550
SELECT json_array_insert('[1,2,3]','$',99);
.check --glob "Error*not an array element: '$'"

# Bug 2026-11-04T00:57:03Z sqlite.org/bugs/info/f3a7ac5ca8
# json_error_position() returns the wrong position for extra text
# after well-formed JSON.  By Marius
#
.testcase 2600
SELECT json_error_position('[1,2,3] x'), json_error_position('{"a":[1,2]}x');
.check 9,12
.testcase 2601
SELECT json_error_position('[1,[]] x');
.check 8

# Bug 2026-10-28T03:40:05Z sqlite.org/bugs/forumpost/5474c4ba80
# A partial index with "WHERE c0 = 1.0" is used for a query with
# "WHERE c0 = ?1" where ?1 is bound to integer 1.  Values 1 and 1.0
# compare equal but are not interchangeable under TEXT affinity, so
# rows are missed.
#
.open :memory:
.testcase 2700
CREATE TABLE t2(c0 TEXT, c1);
INSERT INTO t2 VALUES(1, 1);
CREATE INDEX t2i ON t2(c1) WHERE c0 = 1.0;
.param init
.param set ?1 1
SELECT count(*) FROM t2 WHERE c0 = ?1;
.check 1
.testcase 2701
SELECT count(*) FROM t2 WHERE c0 = 1;
.check 1
.testcase 2710
CREATE TABLE t3(c0 TEXT, c1);
INSERT INTO t3 VALUES(0, 1);
CREATE INDEX t3i ON t3(c1) WHERE c0 = -0.0;
.param set ?1 0
SELECT count(*) FROM t3 WHERE c0 = ?1;
.check 1
.testcase 2720
CREATE TABLE t4(c0 TEXT, c1);
INSERT INTO t4 VALUES(1, 1);
CREATE INDEX t4i ON t4(c1) WHERE c0 = 1e0;
.param set ?1 1
SELECT count(*) FROM t4 WHERE c0 = ?1;
.check 1

# Real 0.0 and -0.0 do not cause a problem, as they both convert
# to text value "0.0".
#
.testcase 2730
CREATE TABLE t5(c0 TEXT, c1);
INSERT INTO t5 VALUES(0.0, 0.0);
CREATE INDEX t5i ON t5(c1) WHERE c0 = 0.0;
.param init
.param set ?1 -0.0
SELECT count(*) FROM t5 WHERE c0 = ?1;
.check 1
.testcase 2731
SELECT count(*) FROM t5 WHERE c0 = -0.0;
.check 1
.param clear



# Bug 2026-11-04T01:00:55Z sqlite.org/bugs/forumpost/329495bf8c
# Adding a COLLATE term to the ORDER BY of a UNION causes another
# ORDER BY term to use BINARY instead of the NOCASE collation taken
# from a later (non-leftmost) SELECT of the compound.  By Marius
#
.open :memory:
.mode list
.testcase 2800
CREATE TABLE t1(c0 TEXT COLLATE NOCASE, c1 TEXT);
INSERT INTO t1 VALUES('a','1'),('B','2'),('c','3');
SELECT 'D','x' UNION SELECT c0,c1 FROM t1 ORDER BY 1 DESC;
.check 'D|x c|3 B|2 a|1'
.testcase 2801
SELECT 'D','x' UNION SELECT c0,c1 FROM t1 ORDER BY 1 DESC, 2 COLLATE BINARY;
.check 'D|x c|3 B|2 a|1'
.testcase 2802
SELECT 'D','x' UNION SELECT 'e','y' UNION SELECT c0,c1 FROM t1
  ORDER BY 1 DESC, 2 COLLATE BINARY;
.check 'e|y D|x c|3 B|2 a|1'
.testcase 2803
SELECT 'D','x' UNION SELECT c0,c1 FROM t1 EXCEPT SELECT 'q','q'
  ORDER BY 1, 2 COLLATE BINARY;
.check 'a|1 B|2 c|3 D|x'
.testcase 2804
SELECT 'D','x' INTERSECT SELECT c0,c1 FROM t1 ORDER BY 1, 2 COLLATE BINARY;
.check ''
# An explicit COLLATE on the ORDER BY term still takes precedence.
.testcase 2805
SELECT 'D','x' UNION SELECT c0,c1 FROM t1 ORDER BY 1 COLLATE BINARY DESC;
.check 'c|3 a|1 D|x B|2'
# Left-most component is a multi-row VALUES clause.
.testcase 2806
VALUES('D','x'),('e','y') UNION SELECT c0,c1 FROM t1 ORDER BY 1;
.check 'a|1 B|2 c|3 D|x e|y'
.testcase 2807
VALUES('D','x'),('e','y') UNION SELECT c0,c1 FROM t1 ORDER BY 1, 2 COLLATE BINARY;
.check 'a|1 B|2 c|3 D|x e|y'
# No component has a collating sequence for column 1 (c0||'' does not
# inherit the NOCASE collation of c0), so BINARY is used throughout.
.testcase 2808
SELECT 'D','x' UNION SELECT c0||'',c1 FROM t1 ORDER BY 1 DESC;
.check 'c|3 a|1 D|x B|2'
.testcase 2809
SELECT 'D','x' UNION SELECT c0||'',c1 FROM t1 ORDER BY 1 DESC, 2 COLLATE BINARY;
.check 'c|3 a|1 D|x B|2'
.testcase 2810
VALUES('D','x'),('e','y') UNION SELECT c0||'',c1 FROM t1
  ORDER BY 1, 2 COLLATE BINARY;
.check 'B|2 D|x a|1 c|3 e|y'

# Bug 2026-11-04T20:26:34Z sqlite.org/bugs/info/f72488b20be0fe
# pragma_page_count('two') and pragma_journal_mode('two') report
# NULL in their schema column
.open :memory:
.mode --reset quote --quote relaxed
CREATE TEMP TABLE t1(x);
.testcase 2900
SELECT schema, page_count FROM pragma_page_count('temp');
.check -glob temp,[23]
.testcase 2910
SELECT page_count FROM pragma_page_count('temp') WHERE schema IS NOT NULL;
.check -glob [23]
.testcase 2920
SELECT schema, journal_mode FROM pragma_journal_mode('temp');
.check -glob temp,*
.testcase 2930
SELECT schema, journal_mode FROM pragma_journal_mode('main');
.check main,memory
.testcase 2940
SELECT schema, page_count FROM pragma_page_count;
.check NULL,0
.testcase 2950
SELECT schema, name FROM pragma_table_info('t1','temp');
.check temp,x

# Bug sqlite.org/bugs/forumpost/64e9d45f6f
# A DELETE inside a transaction whose self-referencing ON DELETE CASCADE
# chain fails with "triggers nested too deep" must be rolled back, as
# it is in autocommit mode.
#
.open :memory:
.mode list
.testcase 3000
PRAGMA foreign_keys=ON;
CREATE TABLE t1(id INTEGER PRIMARY KEY, parent REFERENCES t1(id) ON DELETE CASCADE);
INSERT INTO t1 VALUES(1,NULL);
WITH RECURSIVE s(i) AS (SELECT 2 UNION ALL SELECT i+1 FROM s WHERE i<1200)
  INSERT INTO t1 SELECT i, i-1 FROM s;
BEGIN;
DELETE FROM t1 WHERE id=1;
.check -glob "*rror near line *: triggers nested too deep*"

.testcase 3010
SELECT count(*), min(id) FROM t1;
PRAGMA foreign_key_check(t1);
.check 1200|1

.testcase 3020
COMMIT;
.check -glob "*"

# Same again, but with a recursive AFTER DELETE trigger instead of an
# ON DELETE CASCADE foreign key action.
#
.testcase 3100
PRAGMA recursive_triggers=ON;
CREATE TABLE t2(id INTEGER PRIMARY KEY, parent);
INSERT INTO t2 VALUES(1,NULL);
WITH RECURSIVE s(i) AS (SELECT 2 UNION ALL SELECT i+1 FROM s WHERE i<1200)
  INSERT INTO t2 SELECT i, i-1 FROM s;
CREATE TRIGGER t2d AFTER DELETE ON t2 BEGIN
  DELETE FROM t2 WHERE parent=old.id;
END;
BEGIN;
DELETE FROM t2 WHERE id=1;
.check -glob "*rror near line *: triggers nested too deep*"

.testcase 3110
SELECT count(*), min(id) FROM t2;
.check 1200|1

.testcase 3120
COMMIT;
PRAGMA recursive_triggers=OFF;
.check -glob "*"

# Multi-write statements that use the first_value() window function.
# sqlite3WindowCodeInit() calls sqlite3MayAbort(), but first_value() is
# coded without OP_AggStep or any other opcode that sqlite3VdbeAssertMayAbort()
# recognizes as able to abort, so the assert() in sqlite3FinishCoding()
# fails in SQLITE_DEBUG builds.
#
.open :memory:
.mode list
.testcase 3200
CREATE TABLE w1(a INTEGER PRIMARY KEY, b, c);
INSERT INTO w1 VALUES(1,2,3),(4,5,6);
CREATE TABLE w2(x, y);
INSERT INTO w2 SELECT first_value(b) OVER (ORDER BY a), 1 FROM w1;
SELECT * FROM w2;
.check '2|1 2|1'

.testcase 3210
INSERT INTO w2 SELECT first_value(b) OVER (PARTITION BY c), 2 FROM w1;
SELECT * FROM w2 WHERE y=2 ORDER BY x;
.check '2|2 5|2'

.testcase 3220
UPDATE w1 SET c = (SELECT first_value(b) OVER () FROM w1 LIMIT 1);
SELECT c FROM w1;
.check '2 2'

.testcase 3230
DELETE FROM w1 WHERE a IN (SELECT first_value(a) OVER (ORDER BY b) FROM w1);
SELECT a FROM w1;
.check 4

# Bug 2026-11-05T22:14:37Z sqlite.org/bugs/info/cb31fbe4045ed
# Incorrect amount of padding in format() when both "#" and "0"
# flags are used.
#
.testcase 3300
SELECT format('%#010x,%#010X,%#010o,%#010d',255,255,255,255);
.check 0x000000ff,0X000000FF,0000000377,0000000255

# Bug 2026-11-04T20:26:34Z sqlite.org/bugs/info/7e102e0e60dd6227
# Bug 2026-11-04T21:09:58Z sqlite.org/bugs/info/113506a561057568
#
# dbstat did not honor a non-BINARY collation on the name column, and
# took pgsize and pgoffset from the wrong database when the schema is
# chosen by a "schema=" constraint.
#
.open :memory:
.mode list
CREATE TABLE ds1(x);
CREATE TABLE dsn(k TEXT COLLATE NOCASE);
INSERT INTO dsn VALUES('DS1');

.testcase 3400
SELECT name FROM dbstat WHERE name='DS1' COLLATE NOCASE;
.check ds1

.testcase 3410
SELECT name FROM dbstat WHERE 'DS1' COLLATE NOCASE = name;
.check ds1

.testcase 3420
SELECT name FROM dbstat WHERE name='ds1  ' COLLATE RTRIM;
.check ds1

-- Both terms must hold.
.testcase 3430
SELECT name FROM dbstat WHERE name='ds1' AND name='DS1' COLLATE NOCASE;
.check ds1

.testcase 3440
SELECT name FROM dbstat WHERE name='ds1' AND name='DS2' COLLATE NOCASE;
.check ''

-- A BINARY comparison is still exact.
.testcase 3450
SELECT count(*) FROM dbstat WHERE name='DS1';
.check 0

.testcase 3460
SELECT name FROM dbstat WHERE name='ds1';
.check ds1

.testcase 3470
SELECT name FROM dbstat WHERE name='ds1' COLLATE BINARY;
.check ds1

.testcase 3480
SELECT name FROM dbstat WHERE name=+'DS1';
.check ''

-- The collation of a joined column applies.
.testcase 3490
SELECT k, name FROM dsn JOIN dbstat ON k=name;
.check DS1|ds1

.testcase 3500
SELECT k, name FROM dsn LEFT JOIN dbstat ON k=name;
.check DS1|ds1

.testcase 3510
SELECT k, name FROM dsn JOIN dbstat ON name=k;
.check ''

-- Page size and offset come from the database being read.  Give the
-- TEMP database a different page size from MAIN.
PRAGMA temp.page_size=1024;
CREATE TEMP TABLE ts1(x);
INSERT INTO ts1 VALUES(zeroblob(3000));

.testcase 3600
SELECT name, pageno, pgoffset, pgsize FROM dbstat
 WHERE schema='temp' AND pageno<=2 ORDER BY pageno;
.check sqlite_schema|1|0|1024 ts1|2|1024|1024

-- This includes the overflow pages.
.testcase 3610
SELECT DISTINCT pgsize FROM dbstat WHERE schema='temp';
.check 1024

.testcase 3620
SELECT count(*) FROM dbstat
 WHERE schema='main' AND pgsize<>(SELECT page_size FROM pragma_page_size);
.check 0

.testcase 3630
SELECT name, pgsize FROM dbstat WHERE schema='temp' AND aggregate=1
 ORDER BY name;
.check sqlite_schema|1024 ts1|3072 

-- A dbstat table made on TEMP can still read MAIN correctly.
CREATE VIRTUAL TABLE st USING dbstat(temp);

.testcase 3640
SELECT count(*) FROM st
 WHERE schema='main' AND pgsize<>(SELECT page_size FROM pragma_page_size);
.check 0

.testcase 3650
SELECT DISTINCT pgsize FROM st WHERE schema='temp';
.check 1024

#***********************************************************************
#
# A row-value comparison against a virtual table must not pass the
# virtual table a constraint on the first field that is incompatible
# with that field's collation. Here the NOCASE collation from b.bound
# applies to the first field, so 'BBB' must be returned.
#
#   https://sqlite.org/bugs/forumpost/34befe5871
#
.if capable('fts5')
.open :memory:
.mode list
CREATE TABLE bounds(bound TEXT COLLATE NOCASE, tie TEXT);
INSERT INTO bounds VALUES('bbb', 'body');
CREATE TABLE ordinary(term TEXT, col TEXT);
INSERT INTO ordinary VALUES
  ('BBB', 'body'), ('bbb', 'body'), ('ccc', 'body');
CREATE VIRTUAL TABLE docs
USING fts5(body, tokenize='trigram case_sensitive 1');
INSERT INTO docs(body) VALUES('BBB'),('bbb'),('ccc');
CREATE VIRTUAL TABLE vocab USING fts5vocab(docs, 'col');

.testcase 3700
SELECT o.term FROM bounds AS b CROSS JOIN ordinary AS o
 WHERE (b.bound, b.tie) <= (o.term, o.col COLLATE BINARY)
 ORDER BY o.term;
.check BBB bbb ccc

.testcase 3710
SELECT v.term FROM bounds AS b CROSS JOIN vocab AS v
 WHERE b.bound <= v.term
 ORDER BY v.term;
.check BBB bbb ccc

.testcase 3720
SELECT v.term FROM bounds AS b CROSS JOIN vocab AS v
 WHERE (b.bound, b.tie) <= (v.term, v.col COLLATE BINARY)
 ORDER BY v.term;
.check BBB bbb ccc

# A vector IN constraint passed to a virtual table has no right-hand
# vector. sqlite3_vtab_collation() must not try to read one.
#
.testcase 3730
SELECT term FROM vocab WHERE (term, col) IN (SELECT 'bbb', 'body');
.check bbb

.testcase 3740
SELECT term FROM vocab WHERE (col, term) IN (SELECT 'body', 'BBB');
.check BBB
.endif /* capable('fts5') */

# https://sqlite.org/bugs/forumpost/6af70eefef
# fts4aux does not know about the order=DESC option of the FTS4 table
# it reads, so it decodes the doclists as ascending and miscounts.
#
.if capable('fts4aux')
.open :memory:
CREATE VIRTUAL TABLE ft USING fts4(x, order=DESC);
CREATE VIRTUAL TABLE fa USING fts4aux(ft);
INSERT INTO ft(docid,x) VALUES(42,'a c'),(11,'a c'),(7,'b');
INSERT INTO ft(ft) VALUES('optimize');
DELETE FROM ft WHERE docid=11;
UPDATE ft SET x='a' WHERE docid=42;
.testcase 3800
SELECT group_concat(term||','||documents||','||occurrences, ' ')
  FROM fa WHERE col='*';
.check "a,1,1 b,1,1"
.endif /* capable('fts4aux') */
