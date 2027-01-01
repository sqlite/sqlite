#!sqlite3
#
# 2026-11-24
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#

# Enhancement to tryeval() so that if any argument is "FAIL" then an
# error in the argument that follows is propagated back up to the
# caller of tryeval().
#
.open :memory:
.mode list -null NULL
.testcase 100
CREATE TABLE t1(a,b,c);
INSERT INTO t1 VALUES(1,2,3),(4,5,6),(7,8,9);
SELECT a,b,c,if(a=4,tryeval('FAIL','DROP TABLE t1')) FROM t1;
.check --glob '1|2|3|NULL*database table is locked'
.testcase 110
SELECT a,b,c,if(a=4,tryeval('FAIL','SELECT count(*) FROM t2')) FROM t1;
.check --glob '1|2|3|NULL*no such table: t2'

# Bug 2026-11-20T00:59:12Z sqlite.org/bugs/info/2485e1ff59de3ded
# ALTER TABLE ADD COLUMN, ADD CHECK and SET NOT NULL must fail if another
# statement that is already running can write the table, since that
# statement will not enforce the new constraint.
#
.if capable('unsafe')
.open :memory:
.mode --reset list
CREATE TABLE t1(a INTEGER PRIMARY KEY, b INT);
INSERT INTO t1 VALUES(1,10),(2,20);
UPDATE t1 SET b=NULL
 WHERE a=2 OR tryeval('ALTER TABLE t1 ALTER COLUMN b SET NOT NULL') IS NULL;
.testcase 200
PRAGMA integrity_check(t1);
.check ok
.testcase 201
SELECT count(*) FROM t1 WHERE b IS NULL;
.check 2
CREATE TABLE t2(c INTEGER PRIMARY KEY, d INT);
INSERT INTO t2
  VALUES(1, coalesce(tryeval('ALTER TABLE t2 ADD CHECK(d>0)'),5)), (2, -7);
.testcase 202
PRAGMA integrity_check(t2);
.check ok
CREATE TABLE t3(e INTEGER PRIMARY KEY, f INT);
CREATE TABLE t4(g);
INSERT INTO t4 VALUES(1),(2);
INSERT INTO t3(e)
  SELECT g + 0*length(coalesce(tryeval('ALTER TABLE t3 ADD n INT NOT NULL'),''))
    FROM t4;
.testcase 203
PRAGMA integrity_check(t3);
.check ok
.endif /* capable('unsafe') */

# Bug 2026-11-20T00:58:56Z sqlite.org/bugs/info/9e0321d2e6b03dc3
# CREATE INDEX run by a function while a statement is writing the same
# table must not leave the new index incomplete.  The tryeval() function
# ignores the SQLITE_LOCKED error that CREATE INDEX returns.
#
.if capable('unsafe')
.open :memory:
.mode --reset list
.testcase 210
CREATE TABLE t1(a INTEGER PRIMARY KEY, b);
INSERT INTO t1 VALUES(1,'x'),(2,'y');
.check
.testcase 211
UPDATE t1 SET b='z'
 WHERE if(a=1,tryeval('FAIL','CREATE INDEX i1 ON t1(b)')) IS NULL;
.check --glob 'database table is locked'
.testcase 212
SELECT * FROM t1;
.check 1|x 2|y
.testcase 213
UPDATE t1 SET b='z'
 WHERE tryeval(iif(a=1,'CREATE INDEX i1 ON t1(b)',NULL)) IS NULL;
.check
.testcase 214
PRAGMA integrity_check;
.check ok
.testcase 215
SELECT count(*) FROM t1 WHERE b='z';
.check 2
DROP TABLE t1;
CREATE TABLE t1(a INTEGER PRIMARY KEY, b);
INSERT INTO t1 VALUES(1,'x'),(2,'y');
INSERT INTO t1 SELECT a+10, 'w' FROM t1
 WHERE tryeval(iif(a=1,'CREATE INDEX i1 ON t1(b)',NULL)) IS NULL;
.testcase 216
PRAGMA integrity_check;
.check ok
.testcase 217
SELECT count(*) FROM t1 WHERE b='w';
.check 2
DROP TABLE t1;
CREATE TABLE t1(a INTEGER PRIMARY KEY, b);
INSERT INTO t1 VALUES(1,'x'),(2,'y'),(3,'x');
DELETE FROM t1
 WHERE tryeval(iif(a=1,'CREATE INDEX i1 ON t1(b)',NULL)) IS NULL;
.testcase 218
PRAGMA integrity_check;
.check ok
.testcase 219
SELECT count(*) FROM t1 WHERE b='x';
.check 0
DROP TABLE t1;
# Only a trigger program of the running statement writes the indexed table.
CREATE TABLE t1(a INTEGER PRIMARY KEY);
CREATE TABLE t2(x INTEGER PRIMARY KEY, y);
CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN
  INSERT INTO t2 VALUES(new.a, 'w');
END;
INSERT INTO t1 SELECT column1 FROM (VALUES(1),(2))
 WHERE tryeval(iif(column1=1,'CREATE INDEX i2 ON t2(y)',NULL)) IS NULL;
.testcase 220
PRAGMA integrity_check;
.check ok
.testcase 221
SELECT count(*) FROM t2 WHERE y='w';
.check 2

# The OP_OpenWrite of CREATE TABLE AS names a new root page in a register
# (OPFLAG_P2ISREG).  It must not be mistaken for a write cursor on the
# existing table whose root page equals the register number, here page 2.
.open :memory:
CREATE TABLE t1(a INTEGER PRIMARY KEY, b);
INSERT INTO t1 VALUES(1,'x'),(2,'y');
CREATE TABLE t3 AS SELECT a, b FROM t1
 WHERE tryeval(iif(a=1,'CREATE INDEX t1b ON t1(b)',NULL)) IS NULL;
.testcase 230
SELECT count(*) FROM sqlite_schema WHERE name='t1b';
.check 1
.testcase 231
SELECT count(*) FROM t3;
.check 2
.endif /* capable('unsafe') */

# Bug 2026-11-23T10:18:04Z sqlite.org/bugs/info/e3c6cf1958519524
# PRAGMA quick_check must detect WITHOUT ROWID rows that are out of
# PRIMARY KEY order, just as PRAGMA integrity_check does.
#
.open :memory:
.dbconfig defensive off
.mode --reset list
CREATE TABLE t1(k TEXT COLLATE BINARY PRIMARY KEY, v) WITHOUT ROWID;
INSERT INTO t1 VALUES('Z','upper'),('a','lower');
PRAGMA writable_schema=ON;
UPDATE sqlite_schema SET sql=replace(sql,'COLLATE BINARY','COLLATE NOCASE')
 WHERE type='table' AND name='t1';
PRAGMA writable_schema=RESET;
.testcase 240
PRAGMA integrity_check;
.check row not in PRIMARY KEY order for t1
.testcase 250
PRAGMA quick_check;
.check row not in PRIMARY KEY order for t1

# Bug 2026-10-26T16:29:54Z sqlite.org/bugs/info/8ca14621a38e3a0b
# A window-function sum() whose frame sum fits in 64 bits must not fail with
# an integer overflow just because adding a new row to the frame overflowed
# before the old rows were removed.
#
.open :memory:
.mode --reset list
CREATE TABLE t(a, c);
INSERT INTO t VALUES(1, 9223372036854775807), (10, 1);
.testcase 300
SELECT a, sum(c) OVER (ORDER BY a RANGE BETWEEN 5 PRECEDING AND 0 PRECEDING)
  FROM t;
.check <<END
1|9223372036854775807
10|1
END
DELETE FROM t;
INSERT INTO t VALUES(1,9223372036854775807),(10,1),(20,9223372036854775807),
                    (30,-1),(40,-9223372036854775807-1),(50,-5);
.testcase 310
SELECT a, sum(c) OVER (ORDER BY a RANGE BETWEEN 5 PRECEDING AND 0 PRECEDING)
  FROM t;
.check <<END
1|9223372036854775807
10|1
20|9223372036854775807
30|-1
40|-9223372036854775808
50|-5
END

# Sums that really overflow 64 bits return the nearest floating point
# value.  Sums that overflow only temporarily are exact.
#
DELETE FROM t;
INSERT INTO t VALUES(1,9223372036854775807),(2,9223372036854775807);
.testcase 320
SELECT sum(c) OVER (ORDER BY a ROWS BETWEEN 1 PRECEDING AND CURRENT ROW)
  FROM t;
.check <<END
9223372036854775807
1.8446744073709552e+19
END
.testcase 330
SELECT sum(c) FROM (SELECT 9223372036854775807 AS c UNION ALL SELECT 1
                    UNION ALL SELECT -1);
.check 9223372036854775807

# The frame sum is still out of range after the inverse step, in both
# directions, so sum() returns a floating point value.
#
DELETE FROM t;
INSERT INTO t VALUES(1,-9223372036854775807),(4,9223372036854775807),
                    (8,9223372036854775807);
.testcase 340
SELECT sum(c) OVER (ORDER BY a RANGE BETWEEN 5 PRECEDING AND 0 PRECEDING)
  FROM t;
.check <<END
-9223372036854775807
0
1.8446744073709552e+19
END
DELETE FROM t;
INSERT INTO t VALUES(1,9223372036854775807),(4,-9223372036854775807),
                    (8,-9223372036854775807);
.testcase 350
SELECT sum(c) OVER (ORDER BY a RANGE BETWEEN 5 PRECEDING AND 0 PRECEDING)
  FROM t;
.check <<END
9223372036854775807
0
-1.8446744073709552e+19
END

# Bug 2026-10-26T16:31:22Z sqlite.org/bugs/info/b9dfb3ca9dfc0438
# Rows that are in no window frame must not be passed to xStep or xInverse
# when the frame starts with "<expr> FOLLOWING".
#
.open :memory:
.mode --reset list
CREATE TABLE t(a, c);
INSERT INTO t VALUES(1, 'x'), (2, x''), (3, 'y');
.testcase 400
SELECT a, json_group_array(c)
  OVER (ORDER BY a ROWS BETWEEN 2 FOLLOWING AND 3 FOLLOWING) FROM t;
.check <<END
1|["y"]
2|[]
3|[]
END
.testcase 410
SELECT a, json_group_array(c)
  OVER (ORDER BY a ROWS BETWEEN 5 FOLLOWING AND UNBOUNDED FOLLOWING) FROM t;
.check <<END
1|[]
2|[]
3|[]
END
.testcase 420
SELECT a, json_group_array(c)
  OVER (ORDER BY a ROWS BETWEEN 1 FOLLOWING AND UNBOUNDED FOLLOWING) FROM t;
.check --glob '*JSON cannot hold BLOB values*'

# Leading rows are skipped separately in each partition.
#
CREATE TABLE u(p, a, c);
INSERT INTO u VALUES(1,1,'x'),(1,2,x''),(1,3,'y'),(2,1,'z'),(2,2,x''),(2,3,'w');
.testcase 430
SELECT p, a, json_group_array(c) OVER (
    PARTITION BY p ORDER BY a ROWS BETWEEN 2 FOLLOWING AND 3 FOLLOWING
  ) FROM u;
.check <<END
1|1|["y"]
1|2|[]
1|3|[]
2|1|["w"]
2|2|[]
2|3|[]
END

# Bug 2026-12-24T11:17:00Z - A regression caused by check-in 0f9391edaa66e27d
# which was a fix to 2026-10-26T16:31:22Z (test cases 400 through 430 above)
#
# Rows that fail the FILTER clause still count toward the leading rows
# to be skipped.  Window functions that share a frame skip the same rows.
#
.testcase 440
CREATE TABLE sales(day INTEGER, kind TEXT, amount INT);
INSERT INTO sales VALUES (1,'shop',10),(2,'web',20),(3,'shop',30),(4,'web',40);
SELECT day, sum(amount) FILTER (WHERE kind='web')
  OVER (ORDER BY day ROWS BETWEEN 1 FOLLOWING AND UNBOUNDED FOLLOWING)
  FROM sales;
.check 1|60 2|40 3|40 4|
.testcase 450
SELECT count(*) FILTER (WHERE column1=2)
  OVER (ORDER BY column1 ROWS BETWEEN 1 FOLLOWING AND 1 FOLLOWING)
  FROM (VALUES(1),(2));
.check 1 0
.testcase 460
SELECT a, json_group_array(c) OVER w, count(*) OVER w FROM t
  WINDOW w AS (ORDER BY a ROWS BETWEEN 2 FOLLOWING AND 3 FOLLOWING);
.check 1|["y"]|1 2|[]|0 3|[]|0 

# Bug 2026-11-23T10:03:39Z sqlite.org/bugs/info/a8ad4f0ac1ec7999
# ALTER TABLE RENAME COLUMN refuses to rename a column that appears in a
# USING clause or in a NATURAL join of a view or trigger, since the
# rename could change the meaning of the join.
#
.if capable('vtab')  /* vtab required for ALTER TABLE */
.open :memory:
.mode --reset list
CREATE TABLE t(c INTEGER, v INTEGER);
INSERT INTO t VALUES(1, 7);
CREATE VIEW v1 AS
  SELECT a.v AS av, b.v AS bv FROM t AS a JOIN t AS b USING(c);
.testcase 500
ALTER TABLE t RENAME COLUMN c TO c_new;
.check --glob 'cannot rename c because it appears in a USING clause of VIEW v1'
.testcase 510
SELECT name FROM pragma_table_info('t') ORDER BY cid;
.check <<EOT
c
v
EOT
.testcase 520
SELECT av+bv FROM v1;
.check 14

# The same check applies to a SELECT in a trigger.
#
DROP VIEW v1;
CREATE TABLE sink(out);
CREATE TABLE fire(x);
CREATE TRIGGER tr AFTER INSERT ON fire BEGIN
  INSERT INTO sink SELECT a.v+b.v FROM t AS a JOIN t AS b USING(c);
END;
.testcase 530
ALTER TABLE t RENAME COLUMN c TO c_new;
.check --glob 'cannot rename c because it appears in a USING clause within TRIGGER tr'
.testcase 540
ALTER TABLE t RENAME COLUMN v TO v_new;
.check
DROP TRIGGER tr;

# Renaming the column on either side of a join between different tables.
#
CREATE TABLE p(k, a);
CREATE TABLE q(k, b);
CREATE VIEW vpq AS SELECT a, b FROM p JOIN q USING(k);
.testcase 550
ALTER TABLE p RENAME COLUMN k TO kk;
.check --glob 'cannot rename k because it appears in a USING clause of VIEW vpq'
.testcase 560
ALTER TABLE q RENAME COLUMN k TO kk;
.check --glob 'cannot rename k because it appears in a USING clause of VIEW vpq'

# A table that does not have the USING column is not part of the join.
#
CREATE TABLE r(k);
.testcase 570
ALTER TABLE r RENAME COLUMN k TO kk;
.check
.testcase 580
SELECT sql FROM sqlite_schema WHERE name='vpq';
.check CREATE VIEW vpq AS SELECT a, b FROM p JOIN q USING(k)

# An earlier table in the FROM clause that does not have the column is
# passed over when looking for the left side of the USING.
#
CREATE TABLE o1(k, m);
CREATE TABLE o2(z);
CREATE VIEW vo AS SELECT 1 AS x FROM o2 JOIN o1 AS a JOIN o1 AS b USING(k);
.testcase 590
ALTER TABLE o1 RENAME COLUMN k TO kk;
.check --glob 'cannot rename k because it appears in a USING clause of VIEW vo'

# The left side of the USING can be a table after another one that lacks
# the column.
#
CREATE TABLE u0(z);
CREATE TABLE u1(k);
CREATE TABLE u2(k);
CREATE VIEW vu AS SELECT 1 AS x FROM u0 JOIN u1 JOIN u2 USING(k);
.testcase 595
ALTER TABLE u1 RENAME COLUMN k TO kk;
.check --glob 'cannot rename k because it appears in a USING clause of VIEW vu'

# Only the first earlier table that has the column is on the left side
# of the USING.  The middle table can be renamed.
#
CREATE TABLE l0(k);
CREATE TABLE l1(k);
CREATE TABLE l2(k);
CREATE VIEW vl AS SELECT 1 AS x FROM l0 JOIN l1 JOIN l2 USING(k);
.testcase 600
ALTER TABLE l1 RENAME COLUMN k TO kk;
.check
.testcase 610
ALTER TABLE l0 RENAME COLUMN k TO kk;
.check --glob 'cannot rename k because it appears in a USING clause of VIEW vl'

# Joins with an ON clause are not affected.  Only the names in the USING
# list matter.
#
CREATE TABLE w1(k, m, z, u);
CREATE VIEW vw AS
  SELECT 1 AS x FROM w1 AS a JOIN w1 AS b ON a.k=b.k JOIN w1 AS c USING(m,z);
.testcase 620
ALTER TABLE w1 RENAME COLUMN k TO kk;
.check
.testcase 630
ALTER TABLE w1 RENAME COLUMN u TO uu;
.check
.testcase 640
ALTER TABLE w1 RENAME COLUMN z TO zz;
.check --glob 'cannot rename z because it appears in a USING clause of VIEW vw'

# A subquery with its own USING clause after another one has been found.
#
CREATE TABLE s1(k);
CREATE VIEW vsq AS SELECT 1 AS x FROM s1 AS a JOIN s1 AS b USING(k)
  JOIN (SELECT 1 FROM s1 AS c JOIN s1 AS d USING(k)) AS e;
.testcase 650
ALTER TABLE s1 RENAME COLUMN k TO kk;
.check --glob 'cannot rename k because it appears in a USING clause of VIEW vsq'

# NATURAL joins, in a view and in a trigger.
#
CREATE TABLE m1(c, x);
CREATE TABLE m2(c, y);
CREATE VIEW nv AS SELECT x, y FROM m1 NATURAL JOIN m2;
.testcase 660
ALTER TABLE m1 RENAME COLUMN c TO cc;
.check --glob 'cannot rename c because it participates in a NATURAL JOIN in VIEW nv'
.testcase 670
ALTER TABLE m2 RENAME COLUMN c TO cc;
.check --glob 'cannot rename c because it participates in a NATURAL JOIN in VIEW nv'
.testcase 680
ALTER TABLE m1 RENAME COLUMN x TO xx;
.check
DROP VIEW nv;
CREATE TRIGGER ntr AFTER INSERT ON fire BEGIN
  INSERT INTO sink SELECT y FROM m1 NATURAL JOIN m2;
END;
.testcase 690
ALTER TABLE m1 RENAME COLUMN c TO cc;
.check --glob 'cannot rename c because it participates in a NATURAL JOIN within TRIGGER ntr'

# A CTE that refers to itself has no columns when the rename checks the
# USING clause.  This used to cause an assertion fault.
#
CREATE TABLE c1(x);
CREATE VIEW vc AS
  WITH t3 AS (SELECT (SELECT 1 FROM t3 JOIN c1 USING(x))) SELECT 1;
.testcase 695
ALTER TABLE c1 RENAME x TO y;
.check

# The ON clause of an UPDATE-FROM trigger step does not see the UPDATE
# target.  Unqualified "p" in the ON clause is ua.p, not ut.p.
#
CREATE TABLE ut(p, q);
CREATE TABLE ua(p, k);
CREATE TABLE ub(y);
CREATE TABLE uz(c);
CREATE TRIGGER utr AFTER INSERT ON ub BEGIN
  UPDATE ut SET q = ua.k FROM ua JOIN ub ON ub.y = p WHERE ut.p = ua.k;
END;
INSERT INTO ut VALUES(1, 0);
INSERT INTO ua VALUES(1, 1);
INSERT INTO ub VALUES(1);
.testcase 700
SELECT q FROM ut;
.check 1
.testcase 710
ALTER TABLE uz RENAME COLUMN c TO d;
.check
.testcase 720
ALTER TABLE uz RENAME TO uz2;
.check
# Renaming ua.p changes the ON clause.  Renaming ut.p does not.
.testcase 730
ALTER TABLE ua RENAME COLUMN p TO pa;
.check
.testcase 740
SELECT sql FROM sqlite_schema WHERE name='utr';
.check <<EOT
CREATE TRIGGER utr AFTER INSERT ON ub BEGIN
  UPDATE ut SET q = ua.k FROM ua JOIN ub ON ub.y = pa WHERE ut.p = ua.k;
END
EOT
.testcase 750
ALTER TABLE ut RENAME COLUMN p TO pt;
.check
.testcase 760
SELECT sql FROM sqlite_schema WHERE name='utr';
.check <<EOT
CREATE TRIGGER utr AFTER INSERT ON ub BEGIN
  UPDATE ut SET q = ua.k FROM ua JOIN ub ON ub.y = pa WHERE ut.pt = ua.k;
END
EOT

# USING and NATURAL joins in an UPDATE-FROM step ignore the target too.
#
CREATE TABLE vt(p, q);
CREATE TABLE va(p, k);
CREATE TABLE vb(p);
CREATE TABLE vs(x);
CREATE TRIGGER vtr1 AFTER INSERT ON vs BEGIN
  UPDATE vt SET q = va.k FROM va JOIN vb USING(p) WHERE vt.p = va.k;
END;
CREATE TRIGGER vtr2 AFTER DELETE ON vs BEGIN
  UPDATE vt SET q = va.k FROM va NATURAL JOIN vb WHERE vt.p = va.k;
END;
CREATE TRIGGER vtr3 AFTER UPDATE ON vs BEGIN
  UPDATE vt SET q = 5 WHERE p=new.x;
  INSERT INTO vb SELECT x FROM vs;
  DELETE FROM vb WHERE p=old.x;
END;
.testcase 770
ALTER TABLE vs RENAME TO vs2;
.check
.testcase 780
ALTER TABLE vt RENAME COLUMN q TO qq;
.check
.testcase 790
INSERT INTO vt VALUES(2,0);
INSERT INTO va VALUES(2,2);
INSERT INTO vb VALUES(2);
INSERT INTO vs2 VALUES(0);
SELECT qq FROM vt;
.check 2
.endif /* capable('vtab') */

# Bug 321efb6baaa6d6b3: ALTER TABLE RENAME COLUMN rewrites references
# in the arguments of a table-valued function in the FROM clause of an
# UPDATE-FROM trigger step.  The arguments can see the target table, the
# earlier FROM terms, and OLD and NEW.
#
.if capable('vtab')
CREATE TABLE tg(id INTEGER, payload TEXT);
CREATE TABLE tf(x INTEGER);
CREATE TRIGGER tgr AFTER INSERT ON tf BEGIN
  UPDATE tg SET id=tg.id FROM json_each(tg.payload) AS j WHERE j.value=new.x;
END;
.testcase 800
ALTER TABLE tg RENAME COLUMN payload TO payload2;
.check
.testcase 810
SELECT sql FROM sqlite_schema WHERE name='tgr';
.check <<EOT
CREATE TRIGGER tgr AFTER INSERT ON tf BEGIN
  UPDATE tg SET id=tg.id FROM json_each(tg.payload2) AS j WHERE j.value=new.x;
END
EOT
CREATE TABLE sg(j);
CREATE TABLE dg(y);
CREATE TRIGGER sgr AFTER INSERT ON sg BEGIN
  UPDATE dg SET y=je.value FROM json_each(new.j) AS je;
END;
.testcase 820
ALTER TABLE sg RENAME COLUMN j TO jj;
.check
.testcase 830
SELECT sql FROM sqlite_schema WHERE name='sgr';
.check <<EOT
CREATE TRIGGER sgr AFTER INSERT ON sg BEGIN
  UPDATE dg SET y=je.value FROM json_each(new.jj) AS je;
END
EOT
.testcase 840
INSERT INTO dg VALUES(0);
INSERT INTO sg VALUES('[5,6]');
SELECT y FROM dg;
.check 6

# The arguments can also name an earlier FROM term.
#
CREATE TABLE ag(x);
CREATE TABLE bg(y);
CREATE TRIGGER agr AFTER DELETE ON ag BEGIN
  UPDATE bg SET y=je.value FROM ag AS q, json_each(q.x) AS je;
END;
.testcase 850
ALTER TABLE ag RENAME COLUMN x TO xx;
.check
.testcase 860
SELECT sql FROM sqlite_schema WHERE name='agr';
.check <<EOT
CREATE TRIGGER agr AFTER DELETE ON ag BEGIN
  UPDATE bg SET y=je.value FROM ag AS q, json_each(q.xx) AS je;
END
EOT
.endif /* capable('vtab') - for json_each */

# https://sqlite.org/bugs/forumpost/77e28e924c
# A child key that matches its parent only under the parent key's
# affinity and "decimal" collation is accepted on INSERT, but the
# parent may then be deleted, leaving an orphan child row.
#
.if capable('vtab')
.open :memory:
.mode --reset list
PRAGMA foreign_keys=ON;
CREATE TABLE p900(k TEXT COLLATE decimal PRIMARY KEY);
CREATE TABLE c900(k BLOB REFERENCES p900(k));
INSERT INTO p900 VALUES('1x2y3');
INSERT INTO c900 VALUES(123);
.testcase 900
SELECT count(*) FROM pragma_foreign_key_check;
.check 0

.testcase 910
DELETE FROM p900;
.check -glob "*rror near line *: FOREIGN KEY constraint failed*"

.testcase 920
SELECT (SELECT count(*) FROM p900), (SELECT count(*) FROM c900),
       (SELECT count(*) FROM pragma_foreign_key_check);
.check 1|1|0

CREATE TABLE p930(k TEXT COLLATE decimal PRIMARY KEY);
CREATE TABLE c930(k INTEGER REFERENCES p930(k) ON DELETE CASCADE);
CREATE INDEX c930k ON c930(k COLLATE decimal);
INSERT INTO p930 VALUES('x3');
INSERT INTO c930 VALUES(3);
.testcase 930
DELETE FROM p930 WHERE k='x3';
SELECT (SELECT count(*) FROM c930),
       (SELECT count(*) FROM pragma_foreign_key_check WHERE "table"='c930');
.check 0|0

# Same problem with a composite foreign key.
#
CREATE TABLE p940(a TEXT COLLATE decimal, b TEXT, PRIMARY KEY(a,b));
CREATE TABLE c940(a BLOB, b TEXT, FOREIGN KEY(a,b) REFERENCES p940(a,b));
INSERT INTO p940 VALUES('1x2y3','z');
INSERT INTO c940 VALUES(123,'z');
.testcase 940
DELETE FROM p940;
.check -glob "*rror near line *: FOREIGN KEY constraint failed*"

.testcase 950
SELECT (SELECT count(*) FROM p940), (SELECT count(*) FROM c940),
       (SELECT count(*) FROM pragma_foreign_key_check WHERE "table"='c940');
.check 1|1|0
.endif /* capable('vtab') - for pragma_* */

# Bugs f0f9b448c47ae1b0 and b262313c7e78437a: A datatype error on a STRICT
# table in the middle of a multi-row INSERT or UPDATE inside a transaction
# rolls back the statement, but not the entire transaction.
#
.open :memory:
.mode --reset list
CREATE TABLE s1(a INTEGER) STRICT;
CREATE TABLE s2(b);
INSERT INTO s2 VALUES(1), ('x');
BEGIN;
.testcase 1000
INSERT INTO s1 SELECT b FROM s2 ORDER BY rowid;
.check --glob '*cannot store TEXT value in INTEGER column s1.a*'
.testcase 1010
SELECT count(*) FROM s1;
.check 0
COMMIT;
CREATE TABLE s3(c INTEGER) STRICT;
INSERT INTO s3 VALUES(1), (2);
BEGIN;
.testcase 1020
UPDATE s3 SET c = iif(c=1, 10, 'x');
.check --glob '*cannot store TEXT value in INTEGER column s3.c*'
.testcase 1030
SELECT group_concat(c) FROM s3;
.check 1,2
COMMIT;

# A multi-row write to one table that reads a virtual generated column of
# a STRICT table needs a statement journal, since the type check of the
# column can raise an error.  This case checks the debugging assert() that
# compares Parse.mayAbort against the generated code.
#
CREATE TABLE s4(a INTEGER, b INTEGER AS (a+1) VIRTUAL) STRICT;
INSERT INTO s4(a) VALUES(1),(3);
CREATE TABLE s5(x);
BEGIN;
INSERT INTO s5 SELECT b FROM s4 ORDER BY a;
.testcase 1040
SELECT group_concat(x) FROM s5;
.check 2,4
COMMIT;

# Bug 2026-11-25T23:49:29Z  sqlite.org/bugs/info/5d0bc13581e5cbc6
# XSS via BLOB content (regression from 3.51.0)
#
.open :memory:
.testcase 1100
PRAGMA encoding=UTF8;
CREATE TABLE t1(p);
INSERT INTO t1 VALUES('xyzzy');
.check
.testcase 1101
.mode html
SELECT p, CAST('<script>document.body.dataset.xss="executed"</script>' AS BLOB) AS q
  FROM t1;
.check <<END
<tr>
<th>p
<th>q
</tr>
<tr>
<td>xyzzy
<td>&lt;script&gt;document.body.dataset.xss=&quot;executed&quot;&lt;/script&gt;
</tr>
END

# Bug 2026-11-26  sqlite.org/bugs/info/4c331d636710d5c8
# Recovery from a journal that names a missing super-journal must truncate
# or zero the journal in TRUNCATE and PERSIST modes.  Otherwise a later
# ROLLBACK can be silently skipped.  Simulate the crash by saving a journal
# in mid-transaction, committing, and appending a super-journal name to the
# saved journal.
#
.if capable('unix')
.mode list
.open --new misc004-pj.db
PRAGMA journal_mode=PERSIST;
CREATE TABLE t1(id INTEGER PRIMARY KEY, k TEXT, val TEXT);
CREATE INDEX t1k ON t1(k);
WITH c(x) AS (VALUES(1) UNION ALL SELECT x+1 FROM c WHERE x<25)
  INSERT INTO t1 SELECT x, printf('k%03d',x), hex(zeroblob(750)) FROM c;
PRAGMA cache_size=5;
BEGIN;
UPDATE t1 SET k=printf('c%03d',id), val='COMMITTED'||hex(zeroblob(750));
.system cp misc004-pj.db-journal misc004-pj.saved
COMMIT;
.open :memory:
.testcase 1200
SELECT writefile('misc004-pj.saved', readfile('misc004-pj.saved')
  || unhex('00040001'
           || hex(CAST('misc004-pj.db-mj1234569AB' AS BLOB))
           || '0000001900000730d9d505f920a163d7'))>0;
.check 1

.open misc004-pj.db
PRAGMA journal_mode=PERSIST;
.system cp misc004-pj.saved misc004-pj.db-journal
.testcase 1210
SELECT count(*) FROM t1 WHERE val LIKE 'COMMITTED%';
.check 25
.testcase 1211
SELECT length(readfile('misc004-pj.db-journal'))>0;
.check 0
.testcase 1212
BEGIN IMMEDIATE;
UPDATE t1 SET k=printf('D%03d',id), val='DIRTY'||hex(zeroblob(750))
 WHERE id%2==0;
ROLLBACK;
SELECT count(*) FROM t1 WHERE val LIKE 'DIRTY%';
.check 0
.testcase 1213
PRAGMA integrity_check;
.check ok

.open misc004-pj.db
PRAGMA journal_mode=TRUNCATE;
.system cp misc004-pj.saved misc004-pj.db-journal
.testcase 1220
SELECT count(*) FROM t1 WHERE val LIKE 'COMMITTED%';
.check 25
.testcase 1221
SELECT count(*) FROM t1 WHERE length(readfile('misc004-pj.db-journal'))>0;
.check 0
.testcase 1222
BEGIN IMMEDIATE;
UPDATE t1 SET k=printf('D%03d',id), val='DIRTY'||hex(zeroblob(750))
 WHERE id%2==0;
ROLLBACK;
SELECT count(*) FROM t1 WHERE val LIKE 'DIRTY%';
.check 0
.testcase 1223
PRAGMA integrity_check;
.check ok
.open :memory:
.system rm -f misc004-pj.db misc004-pj.db-journal misc004-pj.saved
.endif

# Bug 8abc8ee9f75e296a: An SQLITE_TOOBIG error in the middle of a write
# that has no statement transaction rolls back the entire transaction.
# If the statement does have a statement transaction, or if it is read-only,
# then the transaction survives.
#
.open :memory:
.mode --reset list
.testcase 1300
CREATE TABLE t1(a);
CREATE TABLE t2(b);
INSERT INTO t2 VALUES('x'), ('abcdefghijklmnopqrst');
CREATE TABLE t3(c);
INSERT INTO t3 VALUES('x'), ('abcdefghijklmnopqrst');
.check
.testcase 1301
BEGIN;
INSERT INTO t1 VALUES('first');
.limit length 30
INSERT INTO t1 SELECT b||b FROM t2 ORDER BY rowid;
.limit length 1000
.check --glob string or blob too big
.testcase 1310
COMMIT;
.check --glob cannot commit - no transaction is active
.testcase 1320
SELECT count(*) FROM t1;
.check 0
.testcase 1330
BEGIN;
.limit length 30
UPDATE t3 SET c = c||c;
.limit length 1000
.check --glob string or blob too big
.testcase 1340
COMMIT;
.check --glob cannot commit - no transaction is active
.testcase 1350
SELECT c FROM t3 ORDER BY rowid;
.check x abcdefghijklmnopqrst

# The following has a statement transaction (zeroblob() may abort) so only
# the statement is rolled back.
#
.testcase 1360
BEGIN;
INSERT INTO t1 VALUES('first');
.limit length 30
INSERT INTO t1 SELECT CASE WHEN b='x' THEN 'x' ELSE zeroblob(40) END FROM t2
  ORDER BY rowid;
.limit length 1000
.check --glob string or blob too big
.testcase 1370
SELECT a FROM t1;
.check first
.testcase 1380
COMMIT;
SELECT count(*) FROM t1;
.check 1

# A single-row write can fail after some of its changes are made.  Here the
# key for the second index is too big, after the first index was changed.
#
.testcase 1390
CREATE TABLE t4(a);
CREATE INDEX t4x ON t4(a||a);
CREATE INDEX t4a ON t4(a);
INSERT INTO t4 VALUES('x'), ('abcdefghijklmnopqrst');
BEGIN;
INSERT INTO t1 VALUES('second');
.limit length 30
DELETE FROM t4 WHERE rowid=2;
.limit length 1000
.check --glob string or blob too big
.testcase 1391
COMMIT;
.check --glob cannot commit - no transaction is active
.testcase 1392
SELECT count(*) FROM t1;
PRAGMA integrity_check;
.check 1 ok

# A read-only statement does not roll back the transaction.
#
.testcase 1395
BEGIN;
INSERT INTO t1 VALUES('third');
.limit length 30
SELECT zeroblob(40) FROM t1;
.limit length 1000
.check --glob '*string or blob too big*'
.testcase 1396
COMMIT;
SELECT count(*) FROM t1;
.check 2

# Bug 2026-11-26  sqlite.org/bugs/info/530c18f4029ff03f
# An automatic index on a WITHOUT ROWID table must keep rows distinct that
# the PRIMARY KEY distinguishes.  The PRIMARY KEY here uses column "a" twice,
# with different collations.
#
.open :memory:
.mode --reset list
CREATE TABLE p(c TEXT COLLATE NOCASE);
INSERT INTO p VALUES('one');
CREATE TABLE w1(
  x INTEGER, a TEXT, v,
  PRIMARY KEY(x, a COLLATE NOCASE, a COLLATE BINARY)
) WITHOUT ROWID;
INSERT INTO w1 VALUES(1,'one','lower'),(1,'ONE','upper');
.testcase 1400
SELECT count(*) FROM p CROSS JOIN w1 ON p.c=w1.a;
.check 2
.testcase 1401
PRAGMA automatic_index=OFF;
SELECT count(*) FROM p CROSS JOIN w1 ON p.c=w1.a;
PRAGMA automatic_index=ON;
.check 2
.if capable('bytecode')
# Column "a" is repeated in the PRIMARY KEY with a different collation, so
# it must be added to the automatic index a second time.
.testcase 1410
SELECT p4 FROM bytecode('SELECT count(*) FROM p CROSS JOIN w1 ON p.c=w1.a')
 WHERE opcode='OpenAutoindex';
.check 'k(3,NOCASE,,)'
# The PRIMARY KEY uses the same collation for "a" as the join.
CREATE TABLE w2(
  x INTEGER, a TEXT, v, PRIMARY KEY(x, a COLLATE NOCASE)
) WITHOUT ROWID;
.testcase 1411
SELECT p4 FROM bytecode('SELECT count(*) FROM p CROSS JOIN w2 ON p.c=w2.a')
 WHERE opcode='OpenAutoindex';
.check 'k(2,NOCASE,)'
# Every appearance of "a" in the PRIMARY KEY uses the join collation.  The
# third key column is "v".
CREATE TABLE w3(
  x INTEGER, a TEXT, v,
  PRIMARY KEY(x, a COLLATE NOCASE, v, a COLLATE NOCASE)
) WITHOUT ROWID;
.testcase 1412
SELECT p4 FROM bytecode('SELECT count(*) FROM p CROSS JOIN w3 ON p.c=w3.a')
 WHERE opcode='OpenAutoindex';
.check 'k(3,NOCASE,,)'
# A BINARY join never needs the extra column.
CREATE TABLE p2(c TEXT);
INSERT INTO p2 VALUES('one');
.testcase 1413
SELECT p4 FROM bytecode('SELECT count(*) FROM p2 CROSS JOIN w1 ON p2.c=w1.a')
 WHERE opcode='OpenAutoindex';
.check 'k(2,B,)'
.endif

# Bug sqlite.org/bugs/forumpost/06d73d7f72
# With secure_delete=ON, content of deleted rows must not remain on any
# database page.  rebuildPage() (called from balance_nonroot()) was leaving
# stale cell content in the unallocated gap of the rebuilt page.
#
.open :memory:
PRAGMA page_size=4096;
PRAGMA secure_delete=ON;
CREATE TABLE t(id INTEGER PRIMARY KEY, s TEXT);
WITH RECURSIVE c(x) AS (VALUES(1) UNION ALL SELECT x+1 FROM c WHERE x<14)
INSERT INTO t SELECT 1000 + x*10, printf('%0360d', 0) FROM c;
DELETE FROM t WHERE id < 1100;
WITH RECURSIVE c(x) AS (VALUES(1) UNION ALL SELECT x+1 FROM c WHERE x<24)
INSERT INTO t
SELECT CASE WHEN x%2=1 THEN ((x+1)/2)*10 ELSE (13 + x/2)*10 END,
       'TOPSECRET_REBUILD_LEAK_' || printf('%093d', 0) || '_END'
FROM c;
INSERT INTO t VALUES(130, 'TOPSECRET_REBUILD_LEAK_' || printf('%093d', 0) || '_END');
INSERT INTO t VALUES(5, replace(hex(zeroblob(800)), '00', 'BB'));
WITH RECURSIVE c(x) AS (VALUES(1) UNION ALL SELECT x+1 FROM c WHERE x<16)
INSERT INTO t SELECT 2000 + x*10, printf('%0360d', 0) FROM c;
DELETE FROM t WHERE id BETWEEN 10 AND 999;
.testcase 1500
SELECT count(*) FROM t WHERE s LIKE '%TOPSECRET%';
.check 0
.if capable('sqlite_dbpage')
.testcase 1510
SELECT count(*) FROM sqlite_dbpage
 WHERE instr(data, CAST('TOPSECRET' AS BLOB))>0;
.check 0
.endif

# Bug 2026-11-26T18:23:58Z sqlite.org/bugs/info/ec17b810d2a0bfce
# Large integer constraints on an rtree must be rechecked by the VDBE,
# because converting them to double can round in either direction.
.if capable('rtree')
.open :memory:
.mode --reset list
.testcase 1600
CREATE VIRTUAL TABLE rt USING rtree(id, minX, maxX);
INSERT INTO rt VALUES(1, 9007199254740992.0, 9007199254740992.0);
INSERT INTO rt VALUES(2, 18014398509481984.0, 18014398509481984.0);
.check
.testcase 1601
SELECT count(*) FROM rt WHERE minX>=9007199254740993;
.check 1
.testcase 1602
SELECT id FROM rt WHERE minX>=9007199254740993 ORDER BY id;
.check 2
.testcase 1603
SELECT count(*) FROM rt
 WHERE minX>=9007199254740993 AND minX<=9007199254740993;
.check 0
.testcase 1604
SELECT id FROM rt WHERE minX<=18014398509481983;
.check 1
.testcase 1605
SELECT id FROM rt WHERE minX<=18014398509481985 ORDER BY id;
.check 1 2
# The same constraints must not delete a row that fails the predicate.
.testcase 1606
DELETE FROM rt WHERE minX>=9007199254740993 AND minX<=9007199254740993;
.check
.testcase 1607
SELECT count(*) FROM rt;
.check 2
.endif

# Bug 2026-11-26T21:50:53Z sqlite.org/bugs/info/9119ccb20b2a6a6c
# A window function in an omitted ORDER BY must not be rewritten, because an
# outer aggregate might refer to expressions inside of it.
.open :memory:
.mode --reset quote
.testcase 1700
CREATE TABLE t1(a);
INSERT INTO t1 VALUES(1),(2);
.check
.testcase 1701
SELECT EXISTS(SELECT 1 ORDER BY json_group_array(avg(a)) OVER ()) FROM t1;
.check 1
.testcase 1702
SELECT (SELECT count(*)
          FROM (SELECT 1 ORDER BY json_group_array(avg(a)) OVER ()), t1 AS x)
  FROM t1;
.check 2
# The window function is in the second ORDER BY term.
.testcase 1703
SELECT EXISTS(SELECT 1 ORDER BY 1, json_group_array(avg(a)) OVER ()) FROM t1;
.check 1
.testcase 1704
SELECT (SELECT count(*)
          FROM (SELECT 1 ORDER BY 1, json_group_array(avg(a)) OVER ()),
               t1 AS x)
  FROM t1;
.check 2

#-----------------------------------------------------------------------------
# Bug 2026-11-27T11:17:09Z  sqlite.org/bugs/info/90010c3c79eea57b
# Unreasonable reserve= query parameters in VACUUM
#
.if capable('unix')
.system rm -f test0.db test1.db test2.db
.open test0.db
.testcase 1800
.filectrl reserve_bytes 17
.check 17
.testcase 1810
PRAGMA page_size=1024;
CREATE TABLE t(x TEXT);
INSERT INTO t VALUES(printf('%.*c', 3000, 'x'));
VACUUM;
VACUUM INTO 'file:test1.db?reserve=4294967296';
VACUUM INTO 'file:test2.db?reserve=23';
ATTACH 'file:test1.db' AS wrapped;
ATTACH 'file:test2.db' AS valid;
.filectrl --schema main reserve_bytes
.check 17
.testcase 1820
.filectrl --schema wrapped reserve_bytes
.check 17
.testcase 1830
.filectrl --schema valid reserve_bytes
.check 23
.endif

#-----------------------------------------------------------------------------
# Bug 2026-11-27T13:26:18Z sqlite.org/bugs/forumpost/2cd58f54e9
# Chained finite `geopoly_xform()` overflows `float` vertices to `Inf`/`NaN`,
# yielding invalid JSON and silent indexed row loss
#
.if capable('geopoly')
.open :memory:
.mode -reset list -colsep ' '
.testcase 1900
CREATE VIRTUAL TABLE g USING geopoly();
INSERT INTO g(_shape)
  SELECT geopoly_xform(
     geopoly_xform(
       geopoly_xform(geopoly_regular(0,0,1,4), 1e25,0,0,1e25, 0,0),
       1e20,0,0,1e20, 0,0
     ),
     0,0,0,0, 0,0
  );
SELECT rowid, geopoly_json(_shape), json_valid(geopoly_json(_shape)) FROM g;
.check 1 [[null,null],[null,null],[null,null],[null,null],[null,null]] 1
.testcase 1910
DELETE FROM g;
INSERT INTO g(_shape)
  SELECT geopoly_xform(
     geopoly_xform(geopoly_regular(0,0,1,4), 1e25,0,0,1e25, 0,0),
     1e20,0,0,1e20, 0,0
  );
SELECT geopoly_json(_shape) FROM g;
.check [[9.0e+999,0.0],[0.0,9.0e+999],[-9.0e+999,0.0],[0.0,-9.0e+999],[9.0e+999,0.0]]
.endif

#------------------------------------------------------------------------------
# Bug 2026-11-27T14:15:41Z sqlite.org/bugs/info/d93fc2b55977c3b2
# Values near infinity can cause floating-point overflow in the
# median() and similar functions.
#
.open :memory:
.mode -reset list -colsep ,
.testcase 2000
CREATE TABLE t1(x REAL);
INSERT INTO t1 VALUES(-1e308),(+1e308);
SELECT percentile(x,0) FROM t1;
.check -1.0e+308
.testcase 2001
SELECT percentile(x,100) FROM t1;
.check 1.0e+308
.testcase 2002
SELECT percentile(x,51) FROM t1;
.check -allglob 2.0*e+306
.testcase 2003
SELECT percentile(x,50) FROM t1;
.check 0.0
.testcase 2004
SELECT percentile(x,49) FROM t1;
.check -allglob -2.0*e+306

#------------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/6b41f8e351
# A single-row write to a virtual table that fails partway through inside
# an explicit transaction leaves the module's partial shadow-table writes
# in place (there is no statement journal), and COMMIT keeps them.
#
.if capable('rtree')
.open file:misc004rt?mode=memory&cache=shared
.mode --reset list
CREATE VIRTUAL TABLE rt USING rtree(id, x0, x1);
INSERT INTO rt VALUES(1, 0, 1);
.connection 1
.open file:misc004rt?mode=memory&cache=shared
BEGIN;
SELECT count(*) FROM rt_rowid;
.connection 0
BEGIN;
.testcase 2100
INSERT INTO rt VALUES(2, 5, 6);
.check --glob '*database table is locked*'
COMMIT;
.connection 1
COMMIT;
.connection 0
.testcase 2110
SELECT * FROM rt;
.check '1|0.0|1.0'
.testcase 2120
SELECT rtreecheck('rt');
.check 'ok'
.endif

# Bug 2026-11-27T18:01:07Z sqlite.org/bugs/info/24eddaab200d59d6
# An empty b-tree page on a database with 65536-byte pages and no reserved
# bytes stores 0 as the offset to its cell content, which means 65536.
# DROP TABLE of a table whose sqlite_schema entry is on a child page of the
# sqlite_schema root failed with SQLITE_CORRUPT in editPage().  The same
# misreading in copyNodeContent() then overwrote the database header.
#
.open :memory:
.mode --reset list
PRAGMA page_size=65536;
SELECT tryeval(format('CREATE TABLE t_big(x TEXT DEFAULT ''%.65400c'')','x'));
.testcase 2200
SELECT count(*) FROM sqlite_schema;
.check '1'
.testcase 2210
PRAGMA integrity_check;
.check 'ok'
.testcase 2220
DROP TABLE t_big;
SELECT count(*) FROM sqlite_schema;
.check '0'
.testcase 2230
PRAGMA integrity_check;
.check 'ok'
.testcase 2240
CREATE TABLE t2(a);
INSERT INTO t2 VALUES(1),(2);
SELECT sum(a) FROM t2;
PRAGMA integrity_check;
.check '3' 'ok'

# 2026-11-28 https://sqlite.org/bugs/info/ce48820b7df53cea
# A subquery nested inside a RETURNING subquery that reads the target table
# must be re-evaluated for each row.
#
.open :memory:
.mode --reset list
.testcase 2300
CREATE TABLE t(a INTEGER);
INSERT INTO t VALUES(1),(2),(3);
UPDATE t SET a=a+100
 RETURNING (SELECT (SELECT sum(a) FROM t));
.check '106' '206' '306'
.testcase 2310
DELETE FROM t;
INSERT INTO t VALUES(1),(2),(3);
UPDATE t SET a=a+100
 RETURNING (SELECT sum(a) FROM t UNION ALL SELECT -1);
.check '106' '206' '306'
.testcase 2320
DELETE FROM t;
INSERT INTO t VALUES(1),(2),(3);
UPDATE t SET a=a+100
 RETURNING (SELECT (SELECT (SELECT sum(a) FROM t)));
.check '106' '206' '306'
.testcase 2330
DELETE FROM t;
INSERT INTO t VALUES(1),(2),(3);
UPDATE t SET a=a+100
 RETURNING (SELECT x FROM (SELECT sum(a) AS x FROM t));
.check '106' '206' '306'
.testcase 2340
DELETE FROM t;
INSERT INTO t VALUES(1),(2),(3);
UPDATE t SET a=a+100
 RETURNING (SELECT (SELECT 5)), a, (SELECT (SELECT sum(a) FROM t));
.check '5|101|106' '5|102|206' '5|103|306'
.testcase 2350
CREATE TABLE u(b);
INSERT INTO u VALUES(1),(2),(3);
DELETE FROM t RETURNING (SELECT (SELECT sum(b) FROM u));
.check '6' '6' '6'

# 2026-11-28 https://sqlite.org/bugs/info/afcf40411e128731
# ALTER TABLE DROP CONSTRAINT must not strand the deferred FK counters.
# The tryeval() function ignores errors, so check the schema instead.
#
.if capable('vtab')  /* vtab required for ALTER TABLE */
.open :memory:
.mode --reset list
PRAGMA foreign_keys=ON;
CREATE TABLE p(id INTEGER PRIMARY KEY);
CREATE TABLE c(
  id INTEGER PRIMARY KEY,
  pid INT CONSTRAINT fk_pid REFERENCES p(id) DEFERRABLE INITIALLY DEFERRED,
  z INT CONSTRAINT ck_z CHECK( z IS NULL OR z>0 )
);
.testcase 2400
BEGIN;
INSERT INTO c VALUES(1,999,1);
SELECT tryeval('ALTER TABLE c DROP CONSTRAINT fk_pid');
SELECT sql LIKE '%fk_pid%' FROM sqlite_schema WHERE name='c';
.check '' '1'
.testcase 2410
SELECT tryeval('ALTER TABLE c DROP CONSTRAINT ck_z');
SELECT sql LIKE '%ck_z%', sql LIKE '%fk_pid%' FROM sqlite_schema WHERE name='c';
.check '' '0|1'
.testcase 2420
DELETE FROM c;
COMMIT;
SELECT count(*) FROM c;
.check '0'
.testcase 2430
BEGIN;
INSERT INTO c VALUES(1,999,NULL);
INSERT INTO p VALUES(999);
SELECT tryeval('ALTER TABLE c DROP CONSTRAINT fk_pid');
COMMIT;
SELECT sql LIKE '%fk_pid%' FROM sqlite_schema WHERE name='c';
.check '' '0'
.testcase 2440
CREATE TABLE c2(
  id INTEGER PRIMARY KEY,
  pid INT,
  CONSTRAINT fk2 FOREIGN KEY(pid) REFERENCES p(id) DEFERRABLE INITIALLY DEFERRED
);
BEGIN;
INSERT INTO c2 VALUES(1,5);
SELECT tryeval('ALTER TABLE c2 DROP CONSTRAINT fk2');
SELECT sql LIKE '%fk2%' FROM sqlite_schema WHERE name='c2';
DELETE FROM c2;
SELECT tryeval('ALTER TABLE c2 DROP CONSTRAINT fk2');
SELECT sql LIKE '%fk2%' FROM sqlite_schema WHERE name='c2';
COMMIT;
.check '' '1' '' '0'
.testcase 2450
CREATE TABLE c3(
  id INTEGER PRIMARY KEY,
  pid INT CONSTRAINT fk3 REFERENCES p(id)
);
BEGIN;
PRAGMA defer_foreign_keys=ON;
INSERT INTO c3 VALUES(1,5);
SELECT tryeval('ALTER TABLE c3 DROP CONSTRAINT fk3');
SELECT sql LIKE '%fk3%' FROM sqlite_schema WHERE name='c3';
DELETE FROM c3;
COMMIT;
PRAGMA defer_foreign_keys=OFF;
.check '' '1'
.endif /* capable('vtab') */

#------------------------------------------------------------------------------
# Bug 2026-11-27T14:08:29Z sqlite.org/bugs/info/9339356082c2140b
# The coordinates of a geopoly are floats.  Differences between them can
# be larger than FLT_MAX and must be computed using doubles.
#
.if capable('geopoly')
.open :memory:
.mode --reset list
.testcase 2500
WITH p(b) AS (
  SELECT '[[-2e38,-2e38],[2e38,-2e38],[2e38,2e38],[-2e38,-2e38]]'
)
SELECT geopoly_area(b) BETWEEN 7.9e76 AND 8.1e76,
       geopoly_overlap(b, b)
  FROM p;
.check '1|4'
.testcase 2510
WITH p(a, b) AS (
  SELECT '[[-1e38,-1e38],[1e38,-1e38],[1e38,1e38],[-1e38,1e38],[-1e38,-1e38]]',
         '[[-2e38,-2e38],[2e38,-2e38],[2e38,2e38],[-2e38,-2e38]]'
)
SELECT geopoly_overlap(a, b), geopoly_overlap(b, a), geopoly_within(a, b)
  FROM p;
.check '1|1|0'
.testcase 2520
WITH p(a, b) AS (
  SELECT '[[-1e38,-1e38],[1e38,-1e38],[1e38,1e38],[-1e38,1e38],[-1e38,-1e38]]',
         '[[-3e38,-3e38],[3e38,-3e38],[3e38,3e38],[-3e38,3e38],[-3e38,-3e38]]'
)
SELECT geopoly_area(a) BETWEEN 3.9e76 AND 4.1e76,
       geopoly_area(b) BETWEEN 3.5e77 AND 3.7e77,
       geopoly_within(a, b), geopoly_overlap(a, b)
  FROM p;
.check '1|1|1|2'
.testcase 2530
WITH p(b) AS (
  SELECT '[[2e38,2e38],[-2e38,2e38],[-2e38,-2e38],[2e38,-2e38],[2e38,2e38]]'
)
SELECT geopoly_area(b) BETWEEN 1.5e77 AND 1.7e77
  FROM p;
.check '1'
.testcase 2540
WITH p(b) AS (
  SELECT '[[-1e38,2e38],[-1e38,-2e38],[1e38,-2e38],[1e38,2e38],[-1e38,2e38]]'
)
SELECT geopoly_area(b) BETWEEN 7.9e76 AND 8.1e76
  FROM p;
.check '1'
.endif

#------------------------------------------------------------------------------
# Bug 2026-11-27T14:33:07Z sqlite.org/bugs/info/e67f8e3c1adf1b8d
# The strftime() %F, %G, %g and %Y formats must write negative years in the
# same format as date() does.
#
.open :memory:
.mode --reset list
.testcase 2600
SELECT strftime('%F', '0000-01-01', '-1 day'),
       strftime('%Y', '0000-01-01', '-1 day'),
       date(strftime('%F', '0000-01-01', '-1 day')),
       date('0000-01-01', '-1 day');
.check '-0001-12-31|-0001|-0001-12-31|-0001-12-31'
.testcase 2610
SELECT strftime('%G-%g-%V', '0000-01-01');
.check '-0001-01-52'
.testcase 2620
SELECT strftime('%G-%g %F %Y', '-0123-06-15');
.check '-0123-23 -0123-06-15 -0123'
.testcase 2630
SELECT strftime('%F %Y %G %g', '2026-11-28'),
       strftime('%F %Y %G %g', '0000-01-01', '+3 days'),
       strftime('%F %Y', '0099-06-15');
.check '2026-11-28 2026 2026 26|0000-01-04 0000 0000 00|0099-06-15 0099'

#------------------------------------------------------------------------------
# Bug 2026-11-27T14:46:31Z sqlite.org/bugs/info/52724e5de4db4cd8
# The key of the first row of json_tree(X,ROOT) must be the array index or
# the decoded object label that ROOT resolves to.
#
.if capable('vtab')
.open :memory:
.mode --reset list
.testcase 2700
SELECT key, typeof(key), value FROM json_tree('[10,20,30]', '$[#-1]');
.check '2|integer|30'
.testcase 2710
SELECT key, typeof(key), value FROM jsonb_tree('[10,20,30]', '$[#-2]');
.check '1|integer|20'
.testcase 2720
SELECT path, key, value FROM json_tree('[[10,20,30]]', '$[0][#-1]');
.check '$[0]|2|30'
.testcase 2730
SELECT key, value FROM json_tree('{"a\"b": 1}', '$."a\"b"');
.check 'a"b|1'
.testcase 2740
SELECT key, value FROM json_tree('{"aAb": 1}', '$."aAb"');
.check 'aAb|1'
.testcase 2750
SELECT key, value FROM json_tree('[10,[20,21],30]', '$[1]');
.check '1|[20,21]' '0|20' '1|21'
.testcase 2760
SELECT key, value, fullkey FROM json_tree('{"a":[5,6,{"b":7}]}', '$.a[#-1]');
.check '2|{"b":7}|$.a[#-1]' 'b|7|$.a[#-1].b'
.testcase 2770
SELECT key, typeof(key), value FROM json_tree('{"a":1}', '$');
.check '|null|{"a":1}' 'a|text|1'
.testcase 2780
SELECT key, typeof(key), value FROM json_each('[10,20,30]', '$[#-1]');
SELECT key, typeof(key), value FROM json_each('{"a":1}', '$.a');
.check '|null|30' '|null|1'
.endif /* capable('vtab') */

#------------------------------------------------------------------------------
# Bug 2026-11-27T14:35:03Z sqlite.org/bugs/info/9a659623806514ee
# UPDATE ... FROM on a view that sets "rowid" must read the new rowid from
# the correct column of the ephemeral table.
#
.open :memory:
.mode --reset list --colsep ','
.testcase 2800
CREATE TABLE t1(a TEXT);
INSERT INTO t1(rowid, a) VALUES(1, 'hello');
CREATE TABLE t2(id INTEGER, new_id INTEGER, val TEXT);
INSERT INTO t2 VALUES(1, 99, 'world');
CREATE VIEW v AS SELECT a, rowid AS rid FROM t1;
CREATE TRIGGER v_upd INSTEAD OF UPDATE ON v BEGIN
  UPDATE t1 SET a = NEW.a WHERE rowid = OLD.rid;
END;
CREATE VIEW v3 AS SELECT rowid AS rid, a FROM t1;
CREATE TRIGGER v3_upd INSTEAD OF UPDATE ON v3 BEGIN
  UPDATE t1 SET a = NEW.a WHERE rowid = OLD.rid;
END;
.check
.testcase 2801
UPDATE v SET rowid = t2.new_id, a = t2.val FROM t2 WHERE v.rid = t2.id;
SELECT rowid, a FROM t1;
.check 1,world
.testcase 2810
UPDATE v3 SET rowid = t2.val, a = 'zzz' FROM t2 WHERE v3.rid = t2.id;
.check --glob datatype mismatch
.testcase 2811
SELECT rowid, a FROM t1;
.check 1,world
.testcase 2820
UPDATE t1 SET rowid = t2.new_id, a = t2.val||'2' FROM t2 WHERE t1.rowid=t2.id;
SELECT rowid, a FROM t1;
.check 99,world2

# https://sqlite.org/bugs/forumpost/1346907a2a
# FTS4 offsets() leaves the cursor unpositioned (and the row is later
# returned a second time) if the first matching row has docid=0 and the
# query uses a deferred/MSR phrase such as a NOT operand.
#
.if capable('fts4')
.open :memory:
CREATE VIRTUAL TABLE ft USING fts4(x);
INSERT INTO ft(docid,x) VALUES(0,'apple cherry'),(1,'apple banana'),
                              (2,'apple date');
.if capable('ENABLE_FTS3_PARENTHESIS')
.parameter set :q 'apple NOT banana'
.else
.parameter set :q 'apple -banana'
.endif
.testcase 2900
SELECT docid, offsets(ft) FROM ft WHERE ft MATCH :q ORDER BY docid;
.check <<END
0,0 0 0 5
2,0 0 0 5
END
.testcase 2910
SELECT docid, offsets(ft) FROM ft WHERE ft MATCH :q;
.check <<END
0,0 0 0 5
2,0 0 0 5
END
.parameter clear
.endif /* capable('fts4') */

# 2026-11-29 dbsqlfuzz finds
#
.if capable('vtab')  /* vtab required for ALTER TABLE */
.open :memory:
.testcase 3000
CREATE TABLE t1(c);
CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN UPDATE t1 SET c=max(c) OVER ();END;
ALTER TABLE t1 RENAME TO t2;
.check
.open :memory:
.testcase 3010
CREATE TABLE t1(x);
CREATE VIEW v1 AS WITH t3 AS(SELECT 1 FROM t2 WHERE(SELECT 1 FROM t1 JOIN t1 USING(x)))SELECT 1;
ALTER TABLE t1 RENAME x TO y;
.check
.endif /* capable('vtab') */

#-----------------------------------------------------------------------------
# Bug 2026-11-29T00:13:40Z sqlite.org/bugs/info/dc9a77b6bec5f510
# A subtype must not cross the boundary of a scalar subquery, even when the
# row comes from an arm of a compound SELECT other than the last one.
#
.testcase 3100
SELECT subtype(json('[]')), subtype((SELECT json('[]'))),
       subtype((SELECT json('[]') UNION ALL SELECT 'plain'));
.check 74,0,0
.testcase 3110
SELECT subtype((SELECT 'x' WHERE 0 UNION ALL SELECT json('[]')
                UNION ALL SELECT 'plain')),
       subtype((SELECT json('[]') UNION SELECT 'plain')),
       subtype((SELECT json('[]') EXCEPT SELECT 'plain'));
.check 0,0,0

#-----------------------------------------------------------------------------
# Bug 2026-11-29T00:09:37Z sqlite.org/bugs/info/b41be8d6b25fc313
# A compound SELECT with a COLLATE on its ORDER BY is converted into a
# subquery so that the COLLATE does not change which rows the compound
# operator keeps.  This conversion was skipped inside a recursive CTE.
#
CREATE TABLE ct1(a TEXT);
CREATE TABLE ct2(a TEXT);
INSERT INTO ct1 VALUES('def');
INSERT INTO ct2 VALUES('DEF');
.testcase 3200
WITH RECURSIVE c(x) AS (
  SELECT a FROM (
    SELECT a FROM ct1 EXCEPT SELECT a FROM ct2 ORDER BY a COLLATE nocase
  )
  UNION ALL
  SELECT x FROM c WHERE 0
)
SELECT x FROM c;
.check def
.testcase 3210
WITH RECURSIVE c(x) AS (
  SELECT 1 WHERE 'def' IN (
    SELECT a FROM ct1 EXCEPT SELECT a FROM ct2 ORDER BY a COLLATE nocase
  )
  UNION ALL
  SELECT x FROM c WHERE 0
)
SELECT count(*) FROM c;
.check 1
.testcase 3220
WITH RECURSIVE c(x) AS (
  SELECT 1
  UNION ALL
  SELECT x+1 FROM c WHERE x<2 AND 'def' IN (
    SELECT a FROM ct1 EXCEPT SELECT a FROM ct2 ORDER BY a COLLATE nocase
  )
)
SELECT count(*) FROM c;
.check 2

# The ORDER BY of the recursive compound itself is not converted.  It
# orders the queue.
#
.testcase 3230
WITH RECURSIVE c(x) AS (
  SELECT 'b' AS x
  UNION
  SELECT x||'a' AS x FROM c WHERE length(x)<3 ORDER BY x COLLATE nocase DESC
)
SELECT group_concat(x) FROM c;
.check b,ba,baa

#-----------------------------------------------------------------------------
# Bugs 2026-11-29T00:20:32Z sqlite.org/bugs/info/d857900bc9835e5d and
#      2026-11-29T00:28:21Z sqlite.org/bugs/info/e6a0253f0afd5ae5
# An ON CONFLICT target must be rejected if one of its terms does not
# match any column of the unique index.  This check also applies to a
# target with 64 terms.  A target that is the same set of columns as the
# index, though with different repetition counts, is accepted, because it
# names the same uniqueness constraint.
#
CREATE TABLE ut(c0, c1, v);
CREATE UNIQUE INDEX ui ON ut(
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0
);
INSERT INTO ut VALUES(1,1,0);
.testcase 3300
INSERT INTO ut VALUES(1,2,5) ON CONFLICT(
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c1
) DO UPDATE SET v=99;
.check --glob '*ON CONFLICT clause does not match any PRIMARY KEY*'
.testcase 3310
INSERT INTO ut VALUES(1,2,5) ON CONFLICT(
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0
) DO UPDATE SET v=99;
SELECT v FROM ut;
.check 99
CREATE TABLE ut1(a, b, marker);
CREATE UNIQUE INDEX ut1_idx ON ut1(a, a, b);
INSERT INTO ut1 VALUES(1, 2, 0);
.testcase 3320
INSERT INTO ut1 VALUES(1, 2, 9) ON CONFLICT(a, b, b) DO UPDATE SET marker=101;
SELECT marker FROM ut1;
.check 101

#-----------------------------------------------------------------------------
# Bug 2026-11-29T00:31:53Z sqlite.org/bugs/info/a86f5a363d1c49c2
# A JSON5-style floating-point value in a JSONB blob (type 6) must not have
# a leading zero, just like a JSON-style floating-point value (type 5).
#
.testcase 3400
SELECT json_valid(x'4630312e32',8),     -- float5 01.2
       json_valid(x'562d30312e32',8),   -- float5 -01.2
       json_valid(x'4630306535',8),     -- float5 00e5
       json_valid(x'26302e',8),         -- float5 0.
       json_valid(x'362d302e',8),       -- float5 -0.
       json_valid(x'4530312e32',8),     -- float  01.2
       json_valid(x'45302e3535',8);     -- float  0.55
.check 0,0,0,1,1,0,1
.testcase 3410
SELECT json_error_position(x'4630312e32')>0, json_error_position(x'26302e');
.check 1,0
# An exponent must be preceded by a significand, even if the number is
# negative.  Bug 2026-11-30T11:41:30Z sqlite.org/bugs/info/39df41426d582f06
#
.testcase 3420
SELECT json_valid(x'256531',8),        -- float   e1
       json_valid(x'352d6531',8),      -- float   -e1
       json_valid(x'452d316531',8),    -- float   -1e1
       json_valid(x'35316531',8),      -- float   1e1
       json_valid(x'266531',8),        -- float5  e1
       json_valid(x'362d6531',8),      -- float5  -e1
       json_valid(x'462d316531',8),    -- float5  -1e1
       json_valid(x'36316531',8),      -- float5  1e1
       json_valid(x'562d312e6531',8);  -- float5  -1.e1
.check 0,0,1,1,0,0,1,1,1
.testcase 3430
SELECT json_error_position(x'352d6531')>0, json_error_position(x'362d6531')>0,
       json_error_position(x'452d316531');
.check 1,1,0


#-----------------------------------------------------------------------------
# Bug 2026-11-30T11:48:23Z sqlite.org/bugs/info/238f87fc799b1a1e
# An expression index on json(a) must not be used in place of json(a)
# when the argument of a function that reads subtypes is wrapped in
# a CAST or COLLATE operator, since the value read from the index has no
# subtype.
#
.testcase 3500
DROP TABLE IF EXISTS l;
DROP TABLE IF EXISTS r;
CREATE TABLE l(a TEXT);
CREATE TABLE r(a TEXT);
INSERT INTO l VALUES('[]');
INSERT INTO r VALUES('[]');
CREATE INDEX li ON l(json(a));
.check
.testcase 3501
SELECT count(*) FROM l FULL OUTER JOIN r
  ON json_array(CAST(json(l.a) AS TEXT)) = json_array(CAST(json(r.a) AS TEXT));
.check 1
.testcase 3510
SELECT count(*) FROM l JOIN r
  ON json_array(json(l.a) COLLATE binary) = json_array(json(r.a) COLLATE binary);
.check 1
.testcase 3520
SELECT json_array(CAST(CAST(json(a) AS TEXT) COLLATE nocase AS TEXT)),
       json_array(json(a)) FROM l;
.check [[]],[[]]

#-----------------------------------------------------------------------------
# Bug 2026-11-30T11:44:55Z https://sqlite.org/bugs/info/d06659c8fb71cb3a
#
# Comments between GENERATED and ALWAYS (or before GENERATED) are ignored
# and do not become part of the declared type of a generated column.
#
.open :memory:
.testcase 3600
CREATE TABLE g1(x INT, g GENERATED ALWAYS AS ('01'));
CREATE TABLE g2(x INT, g GENERATED /* gap */ ALWAYS AS ('01'));
CREATE TABLE g3(x INT, g TEXT /* a */ GENERATED -- b
  ALWAYS AS ('01'));
CREATE TABLE g4(x INT, g VARCHAR(10) GENERATED /* a */ ALWAYS /* b */ AS ('01'));
CREATE TABLE g5(x INT, g generated always always AS ('01'));
CREATE TABLE g6(x INT, g generated xalways AS ('01'));
INSERT INTO g1(x) VALUES(1);
INSERT INTO g2(x) VALUES(1);
.check
.testcase 3601
SELECT typeof(g1.g), quote(g1.g), typeof(g2.g), quote(g2.g) FROM g1, g2;
.check text,'01',text,'01'
.if capable('vtab')
.testcase 3610
SELECT group_concat(format('[%s]', type), ' ') FROM pragma_table_xinfo
 WHERE schema='main' AND arg IN ('g1','g2','g3','g4','g5','g6') AND name='g';
.check [] [] [TEXT] [VARCHAR(10)] [generated always always] [generated xalways]
.endif

#-----------------------------------------------------------------------------
# Bug 2026-11-27T17:55:01Z https://sqlite.org/bugs/forumpost/6ca2c31b54
#
# ON DELETE CASCADE with an AFTER DELETE trigger on the child table that
# does RAISE(FAIL) causes the parent DELETE to fail with "FOREIGN KEY
# constraint failed", but the statement is not rolled back. The parent
# row is left deleted along with only some of the child rows.
#
.open :memory:
.testcase 3700
PRAGMA foreign_keys = ON;
CREATE TABLE p(id INT PRIMARY KEY);
CREATE TABLE c(id INT PRIMARY KEY, pid INT REFERENCES p(id) ON DELETE CASCADE);
CREATE TRIGGER c_ad AFTER DELETE ON c BEGIN
  SELECT RAISE(FAIL, 'stop');
END;
INSERT INTO p VALUES(1);
INSERT INTO c VALUES(1, 1), (2, 1);
BEGIN;
.check
.testcase 3701
DELETE FROM p WHERE id = 1;
.check --glob '*FOREIGN KEY constraint failed*'
.testcase 3702
COMMIT;
SELECT count(*) FROM p;
SELECT count(*) FROM c;
PRAGMA foreign_key_check;
.check 1 2

#-----
# Bug 2026-11-30T15:07:45Z sqlite.org/bugs/info/9ce8ee00221a03d7
.if capable('fts5')
.testcase 3800
.open :memory:
CREATE VIRTUAL TABLE vt_vcheck USING fts5(c0);
EXPLAIN PRAGMA integrity_check;
.check --glob '*VCheck*vt_vcheck*'
.endif

#---------------------------------------------------------------
# Bug 2026-11-30T15:06:34Z sqlite.org/bugs/info/a62ee291957dba1d
#
# Do not allow CREATE INDEX on a shadow table with defensive on.
#
.if capable('rtree')
.open -new test.db
.testcase 3900
CREATE VIRTUAL TABLE rt USING rtree(id, x0, x1);
.dbconfig defensive on
.check defensive on
.testcase 3910
CREATE INDEX rt_i1 ON rt_node(data);
.check --glob table rt_node may not be indexed
.testcase 3911
CREATE TEMP TABLE t1(a);
CREATE INDEX t1a ON t1(a);
CREATE TABLE main.t2(a UNIQUE, b);
CREATE INDEX t2b ON t2(b);
SELECT count(*) FROM sqlite_schema WHERE type='index';
.check 2
.testcase 3912
.dbconfig defensive off
CREATE INDEX rt_i1 ON rt_node(data);
SELECT name FROM sqlite_schema WHERE name='rt_i1';
.check defensive off rt_i1
.open test.db
.testcase 3913
.dbconfig defensive on
SELECT count(*) FROM rt;
SELECT name FROM sqlite_schema WHERE name='rt_i1';
.check defensive on 0 rt_i1
.testcase 3914
DROP INDEX rt_i1;
SELECT count(*) FROM sqlite_schema WHERE name='rt_i1';
.check 0
.open :memory:
.endif /* capable('rtree') */

#-----------------------------------------------------------------------
# Bug 2026-11-30T15:10:39Z sqlite.org/bugs/forumpost/167d037d55
#
# Heap use-after-free in fts3SegReaderNext() if a view that replaces the
# %_stat shadow table runs optimize() on the same FTS4 table while a
# MATCH query is reading pending terms.
#
.if capable('unsafe') AND capable('fts4') AND capable('rtree')
.open :memory:
.testcase 4000
.dbconfig defensive off
.check defensive off
.testcase 4001
PRAGMA trusted_schema=ON;
CREATE TABLE flag(go INT);
INSERT INTO flag VALUES(0);
CREATE VIRTUAL TABLE rt USING rtree(id, x1, x2);
DROP TABLE rt_node;
CREATE VIEW rt_node AS
  SELECT 1 AS nodeno,
         CASE WHEN (SELECT optimize(ft) FROM ft LIMIT 1) IS NOT NULL
              THEN X'00000000' ELSE X'00000000' END AS data;
CREATE VIRTUAL TABLE ft USING fts4(x);
INSERT INTO ft VALUES(replace(hex(zeroblob(5000)), '00', 'z'));
INSERT INTO ft_segments(blockid, block)
  SELECT 1, root FROM ft_segdir WHERE level = 0 AND idx = 0;
UPDATE ft_segdir SET start_block = 1, leaves_end_block = 1, end_block = 1,
       root = X'0101' WHERE level = 0 AND idx = 0;
DROP TABLE ft_stat;
CREATE VIEW ft_stat AS
  SELECT 0 AS id,
         CASE WHEN (SELECT go FROM flag) THEN
           CASE WHEN rtreecheck('rt') IS NOT NULL THEN X'0204' ELSE X'0204' END
         ELSE X'0204' END AS value;
CREATE TRIGGER tr_stat INSTEAD OF INSERT ON ft_stat BEGIN
  UPDATE flag SET go = 1;
END;
BEGIN;
INSERT INTO ft VALUES('aaaa bbbb');
.check
.testcase 4010
SELECT * FROM ft WHERE ft MATCH 'aaaa bbbb';
COMMIT;
SELECT 'ok';
.check --glob '*ok'
.endif /* capable('unsafe') AND capable('fts4') AND capable('rtree') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 12
--
-- balance_nonroot() must have room for four divider cells that
-- overflow the parent page.  With 65536-byte pages, four such
-- cells can be larger than one page.  In the image below, the
-- root page of a WITHOUT ROWID table under-reports its free space,
-- so all four new dividers overflow it.  The image cannot be built
-- by SQL.  .open --hexdb keeps the image in memory, so the script
-- needs no external file.
--
.mode --reset list
.open --hexdb
| size 655360 pagesize 65536 filename t1.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 00 01 01 01 00 40 20 20 00 00 00 01 00 00 00 0a   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01   ................
|     96: 00 2e 95 cc 0d 00 00 00 01 ff bd 00 ff bd 00 00   ................
|  65456: 00 00 00 00 00 00 00 00 00 00 00 00 00 41 01 06   .............A..
|  65472: 17 0f 0f 04 6d 74 61 62 6c 65 74 74 00 00 00 02   ....mtablett....
|  65488: 43 52 45 41 54 45 20 54 41 42 4c 45 20 74 28 61   CREATE TABLE t(a
|  65504: 20 42 4c 4f 42 20 50 52 49 4d 41 52 59 20 4b 45    BLOB PRIMARY KE
|  65520: 59 29 20 57 49 54 48 4f 55 54 20 52 4f 57 49 44   Y) WITHOUT ROWID
| page 2 offset 65536
|      0: 02 00 00 00 03 00 12 00 00 00 00 06 bf d3 7f a6   ................
|     16: 7f 9a 00 00 00 00 00 00 00 00 00 00 00 00 00 00   ................
|  32656: 00 00 00 00 00 00 00 00 00 00 00 00 00 05 07 02   ................
|  32672: 16 00 00 00 1b cd 00 00 00 04 81 80 26 04 82 80   ............&...
|  32688: 50 00 00 00 17 00 00 00 00 00 00 00 00 00 00 00   P...............
|  49104: 00 00 00 00 00 00 03 81 80 26 04 82 80 50 00 00   .........&...P..
|  49120: 00 13 00 00 00 00 00 00 00 00 00 00 00 00 00 00   ................
| page 3 offset 131072
|      0: 02 00 00 00 04 00 14 00 00 00 00 0a ff f4 ff e8   ................
|     16: bf bb 9f b7 00 00 00 00 00 00 00 00 00 00 00 00   ................
|  40880: 00 00 00 00 00 00 00 00 00 00 0a bf 7e 04 81 80   ............~...
|  40896: 00 00 00 00 11 00 00 00 00 00 00 00 00 00 00 00   ................
|  49072: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 09 81   ................
|  49088: 80 26 04 82 80 50 00 00 00 0f 00 00 00 00 00 00   .&...P..........
|  65504: 00 00 00 00 00 00 00 00 00 00 00 08 07 02 16 00   ................
|  65520: 00 00 0a cd 00 00 00 07 07 02 16 00 00 00 05 cd   ................
| page 4 offset 196608
|      0: 02 00 00 00 01 00 0e 00 00 00 00 0a c1 7c 00 00   .............|..
|  49520: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 0a   ................
|  49536: fc 7e 04 81 fa 00 00 00 00 15 00 00 00 00 00 00   .~..............
| page 5 offset 262144
|      0: 02 00 00 00 01 00 0e 00 00 00 00 0a d1 1c 00 00   ................
|  53520: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 0a   ................
|  53536: dd 5e 04 81 bb 40 00 00 00 19 00 00 00 00 00 00   .^...@..........
| page 6 offset 327680
|      0: 02 00 00 00 01 ff f4 00 00 00 00 0a ff f4 00 00   ................
|  65520: 00 00 00 00 00 00 00 0a 07 02 16 00 00 00 1d cd   ................
| page 7 offset 393216
|      0: 0a 00 00 00 04 00 10 00 c0 8b 80 62 40 39 00 10   ...........b@9..
|     16: 81 80 26 04 82 80 50 00 00 00 04 00 00 00 00 00   ..&...P.........
|  16432: 00 00 00 00 00 00 00 00 00 81 80 26 04 82 80 50   ...........&...P
|  16448: 00 00 00 03 00 00 00 00 00 00 00 00 00 00 00 00   ................
|  32864: 00 00 81 80 26 04 82 80 50 00 00 00 02 00 00 00   ....&...P.......
|  49280: 00 00 00 00 00 00 00 00 00 00 00 fe 73 04 81 fd   ............s...
|  49296: 6a 00 00 00 01 00 00 00 00 00 00 00 00 00 00 00   j...............
| page 8 offset 458752
|      0: 0a 00 00 00 04 00 10 00 c0 8b 80 62 40 39 00 10   ...........b@9..
|     16: 81 80 26 04 82 80 50 00 00 00 09 00 00 00 00 00   ..&...P.........
|  16432: 00 00 00 00 00 00 00 00 00 81 80 26 04 82 80 50   ...........&...P
|  16448: 00 00 00 08 00 00 00 00 00 00 00 00 00 00 00 00   ................
|  32864: 00 00 81 80 26 04 82 80 50 00 00 00 07 00 00 00   ....&...P.......
|  49280: 00 00 00 00 00 00 00 00 00 00 00 fe 73 04 81 fd   ............s...
|  49296: 6a 00 00 00 06 00 00 00 00 00 00 00 00 00 00 00   j...............
| page 9 offset 524288
|      0: 0a 00 00 00 04 00 10 00 c0 8b 80 62 40 39 00 10   ...........b@9..
|     16: 81 80 26 04 82 80 50 00 00 00 0e 00 00 00 00 00   ..&...P.........
|  16432: 00 00 00 00 00 00 00 00 00 81 80 26 04 82 80 50   ...........&...P
|  16448: 00 00 00 0d 00 00 00 00 00 00 00 00 00 00 00 00   ................
|  32864: 00 00 81 80 26 04 82 80 50 00 00 00 0c 00 00 00   ....&...P.......
|  49280: 00 00 00 00 00 00 00 00 00 00 00 fe 73 04 81 fd   ............s...
|  49296: 6a 00 00 00 0b 00 00 00 00 00 00 00 00 00 00 00   j...............
| page 10 offset 589824
|      0: 0a 00 00 00 01 ff f8 00 ff f8 00 00 00 00 00 00   ................
|  65520: 00 00 00 00 00 00 00 00 07 02 16 00 00 00 10 cd   ................
| end t1.db
.testcase 4200
INSERT INTO t VALUES(1);
SELECT changes();
.check 1

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 06
--
-- pageFreeArray() must not free space past the end of a page.
-- In the image below, the right-hand leaf of w (page 4) has a
-- 4-byte cell at offset 507 and a cell at offset 511 that counts
-- as 4 bytes but has only 1 byte on the page.  The DELETE frees
-- both as one range that ends 3 bytes past the page, and with
-- secure_delete on, freeSpace() zeroes those 3 bytes.  The image
-- cannot be built by SQL.
--
.if NOT capable('enable_oversize_cell_check')
.mode --reset list
.open --hexdb
| size 2048 pagesize 512 filename t1.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 02 00 00 00 04   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 02   ................
|     96: 00 2e 76 89 0d 00 00 00 01 01 c5 00 01 c5 00 00   ..v.............
|    448: 00 00 00 00 00 39 01 06 17 0f 0f 01 63 74 61 62   .....9......ctab
|    464: 6c 65 77 77 02 43 52 45 41 54 45 20 54 41 42 4c   leww.CREATE TABL
|    480: 45 20 77 28 78 20 50 52 49 4d 41 52 59 20 4b 45   E w(x PRIMARY KE
|    496: 59 29 20 57 49 54 48 4f 55 54 20 52 4f 57 49 44   Y) WITHOUT ROWID
| page 2 offset 512
|      0: 02 00 00 00 01 01 c7 00 00 00 00 04 01 c7 00 00   ................
|    448: 00 00 00 00 00 00 00 00 00 00 03 34 02 71 30 30   ...........4.q00
|    464: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    480: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    496: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 36   0000000000000006
| page 3 offset 1024
|      0: 0a 01 96 00 03 00 f7 00 01 61 01 2c 00 f7 00 f7   .........a.,....
|     16: 00 f7 00 c2 00 8d 00 58 00 23 00 00 00 00 00 00   .......X.#......
|    240: 00 00 00 00 00 00 00 34 02 71 30 30 30 30 30 30   .......4.q000000
|    256: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    272: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    288: 30 30 30 30 30 30 30 30 30 30 30 35 34 02 71 30   0000000000054.q0
|    304: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    320: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    336: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    352: 34 34 02 71 30 30 30 30 30 30 30 30 30 30 30 30   44.q000000000000
|    368: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    384: 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30 30   0000000000000000
|    400: 30 30 30 30 30 33 00 00 00 6a 00 00 00 00 00 00   000003...j......
| page 4 offset 1536
|      0: 0a 00 00 00 06 01 55 00 01 fb 01 ff 01 68 01 68   ......U......h.h
|     16: 01 68 01 68 00 00 00 00 00 00 00 00 00 00 00 00   .h.h............
|    352: 00 00 00 00 00 00 00 00 63 00 00 00 00 00 00 00   ........c.......
|    496: 00 00 00 00 00 00 00 00 00 00 00 03 43 43 43 00   ............CCC.
| end t1.db
PRAGMA secure_delete=ON;
.testcase 4300
DELETE FROM w WHERE x='00000000000000000000000000000000000000000000000003';
SELECT changes();
.check 1
.open :memory:
.endif /* capable('enable_oversize_cell_check') */
