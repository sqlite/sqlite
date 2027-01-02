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
-- 2026-12-16 OSS Scanner report bug 19
--
-- When balance() fails, it must not leave overflow cells on a page
-- that point into buffers it frees.  In the image below, the inner
-- DELETE (run by tryeval()) fails with SQLITE_CORRUPT partway through
-- a balance, after new divider cells have overflowed the parent page.
-- A single-row DELETE has no statement journal, so nothing rolls the
-- page back.  The outer DELETE then balances the same parent page.
-- The image cannot be built by SQL.  .open --hexdb keeps the image
-- in memory, so the script needs no external file.
--
.mode --reset list
.open --hexdb
| size 3072 pagesize 512 filename t1.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 01 00 00 00 06   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01   ................
|     96: 00 2e 95 cc 0d 00 00 00 01 01 df 00 01 df 00 00   ................
|    464: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 1f   ................
|    480: 01 06 17 0f 0f 01 2f 74 61 62 6c 65 74 74 02 43   ....../tablett.C
|    496: 52 45 41 54 45 20 54 41 42 4c 45 20 74 28 61 29   REATE TABLE t(a)
| page 2 offset 512
|      0: 05 00 00 00 03 00 12 00 00 00 00 06 01 fb 01 f6   ................
|     16: 01 f1 00 00 00 00 00 00 00 00 00 00 00 00 00 00   ................
|    496: 00 00 00 00 05 78 00 00 00 04 6e 00 00 00 03 64   .....x....n....d
| page 3 offset 1024
|      0: 0d 00 00 00 02 01 e8 00 01 f4 01 e8 00 00 00 00   ................
|    480: 00 00 00 00 00 00 00 00 0a 02 02 1c 41 41 41 41   ............AAAA
|    496: 41 41 41 41 0a 01 02 1c 41 41 41 41 41 41 41 41   AAAA....AAAAAAAA
| page 4 offset 1536
|      0: 0d 00 00 00 06 00 74 00 01 f6 01 7c 01 3a 00 f8   ......t....|.:..
|     16: 00 b6 00 74 00 00 00 00 00 00 00 00 00 00 00 00   ...t............
|    112: 00 00 00 00 38 88 80 80 80 80 80 80 80 05 02 78   ....8..........x
|    128: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    144: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    160: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    176: 41 41 41 41 41 41 38 88 80 80 80 80 80 80 80 04   AAAAAA8.........
|    192: 02 78 41 41 41 41 41 41 41 41 41 41 41 41 41 41   .xAAAAAAAAAAAAAA
|    208: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    224: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    240: 41 41 41 41 41 41 41 41 38 88 80 80 80 80 80 80   AAAAAAAA8.......
|    256: 80 03 02 78 41 41 41 41 41 41 41 41 41 41 41 41   ...xAAAAAAAAAAAA
|    272: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    288: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    304: 41 41 41 41 41 41 41 41 41 41 38 88 80 80 80 80   AAAAAAAAAA8.....
|    320: 80 80 80 02 02 78 41 41 41 41 41 41 41 41 41 41   .....xAAAAAAAAAA
|    336: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    352: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    368: 41 41 41 41 41 41 41 41 41 41 41 41 38 88 80 80   AAAAAAAAAAAA8...
|    384: 80 80 80 80 80 01 02 78 41 41 41 41 41 41 41 41   .......xAAAAAAAA
|    400: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    416: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    432: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 38 88   AAAAAAAAAAAAAA8.
|    448: 80 80 80 80 80 80 80 00 02 78 41 41 41 41 41 41   .........xAAAAAA
|    464: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    480: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    496: 41 41 41 41 41 41 38 88 80 80 80 80 80 80 80 00   AAAAAA8.........
| page 5 offset 2048
|      0: 0d 00 00 00 06 00 74 00 01 be 01 7c 01 3a 00 f8   ......t....|.:..
|     16: 00 b6 00 74 00 00 00 00 00 00 00 00 00 00 00 00   ...t............
|    112: 00 00 00 00 38 88 80 80 80 80 80 80 80 69 02 78   ....8........i.x
|    128: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    144: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    160: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    176: 41 41 41 41 41 41 38 88 80 80 80 80 80 80 80 68   AAAAAA8........h
|    192: 02 78 41 41 41 41 41 41 41 41 41 41 41 41 41 41   .xAAAAAAAAAAAAAA
|    208: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    224: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    240: 41 41 41 41 41 41 41 41 38 88 80 80 80 80 80 80   AAAAAAAA8.......
|    256: 80 67 02 78 41 41 41 41 41 41 41 41 41 41 41 41   .g.xAAAAAAAAAAAA
|    272: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    288: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    304: 41 41 41 41 41 41 41 41 41 41 38 88 80 80 80 80   AAAAAAAAAA8.....
|    320: 80 80 80 66 02 78 41 41 41 41 41 41 41 41 41 41   ...f.xAAAAAAAAAA
|    336: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    352: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    368: 41 41 41 41 41 41 41 41 41 41 41 41 38 88 80 80   AAAAAAAAAAAA8...
|    384: 80 80 80 80 80 65 02 78 41 41 41 41 41 41 41 41   .....e.xAAAAAAAA
|    400: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    416: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    432: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 38 88   AAAAAAAAAAAAAA8.
|    448: 80 80 80 80 80 80 80 64 02 78 41 41 41 41 41 41   .......d.xAAAAAA
|    464: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    480: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
|    496: 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41 41   AAAAAAAAAAAAAAAA
| page 6 offset 2560
|      0: 0d 00 00 00 02 01 e6 00 01 f3 01 e6 00 00 00 00   ................
|    480: 00 00 00 00 00 00 0a 87 69 02 1c 41 41 41 41 41   ........i..AAAAA
|    496: 41 41 41 0a 87 68 02 1c 41 41 41 41 41 41 41 41   AAA..h..AAAAAAAA
| end t1.db
.testcase 100
DELETE FROM t WHERE rowid=1000
  AND tryeval('DELETE FROM t WHERE rowid=1') IS NULL;
.check --glob '*rror near line *: abort due to ROLLBACK*'

------------------------------------------------------------------------------
-- After an SQLITE_CORRUPT error inside a transaction, the next COMMIT
-- must fail and roll the transaction back.  In the image below, the
-- root page of table t has an invalid page type, so any read of t is
-- an error.  Table u is intact and has a CHECK constraint.
--
-- Read-only statement hits the corruption.
.open --hexdb
| size 1536 pagesize 512 filename t2.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 04 00 00 00 03   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 02 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 04   ................
|     96: 00 2e a1 80 0d 00 00 00 02 01 b3 00 01 df 01 b3   ................
|    432: 00 00 00 2a 02 06 17 0f 0f 01 45 74 61 62 6c 65   ...*......Etable
|    448: 75 75 03 43 52 45 41 54 45 20 54 41 42 4c 45 20   uu.CREATE TABLE 
|    464: 75 28 62 20 43 48 45 43 4b 28 62 3e 30 29 29 1f   u(b CHECK(b>0)).
|    480: 01 06 17 0f 0f 01 2f 74 61 62 6c 65 74 74 02 43   ....../tablett.C
|    496: 52 45 41 54 45 20 54 41 42 4c 45 20 74 28 61 29   REATE TABLE t(a)
| page 2 offset 512
|      0: 00 00 00 00 02 01 f7 00 01 fc 01 f7 00 00 00 00   ................
|    496: 00 00 00 00 00 00 00 03 02 02 01 02 02 01 02 09   ................
| page 3 offset 1024
|      0: 0d 00 00 00 02 01 f7 00 01 fc 01 f7 00 00 00 00   ................
|    496: 00 00 00 00 00 00 00 03 02 02 01 02 02 01 02 09   ................
| end t2.db
.testcase 200
BEGIN;
INSERT INTO u VALUES(5);
SELECT * FROM t;
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 201
COMMIT;
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 202
SELECT count(*) FROM u;
.check 2

-- A write that uses a statement journal hits the corruption.  The
-- CHECK constraint on u gives the INSERT a statement journal, so only
-- the INSERT is rolled back and the transaction stays open.
.open --hexdb
| size 1536 pagesize 512 filename t2.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 04 00 00 00 03   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 02 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 04   ................
|     96: 00 2e a1 80 0d 00 00 00 02 01 b3 00 01 df 01 b3   ................
|    432: 00 00 00 2a 02 06 17 0f 0f 01 45 74 61 62 6c 65   ...*......Etable
|    448: 75 75 03 43 52 45 41 54 45 20 54 41 42 4c 45 20   uu.CREATE TABLE 
|    464: 75 28 62 20 43 48 45 43 4b 28 62 3e 30 29 29 1f   u(b CHECK(b>0)).
|    480: 01 06 17 0f 0f 01 2f 74 61 62 6c 65 74 74 02 43   ....../tablett.C
|    496: 52 45 41 54 45 20 54 41 42 4c 45 20 74 28 61 29   REATE TABLE t(a)
| page 2 offset 512
|      0: 00 00 00 00 02 01 f7 00 01 fc 01 f7 00 00 00 00   ................
|    496: 00 00 00 00 00 00 00 03 02 02 01 02 02 01 02 09   ................
| page 3 offset 1024
|      0: 0d 00 00 00 02 01 f7 00 01 fc 01 f7 00 00 00 00   ................
|    496: 00 00 00 00 00 00 00 03 02 02 01 02 02 01 02 09   ................
| end t2.db
.testcase 210
BEGIN;
INSERT INTO u VALUES(5);
INSERT INTO u SELECT a FROM t;
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 211
COMMIT;
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 212
SELECT count(*) FROM u;
.check 2

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 01
--
-- A virtual table must not be used while another virtual table is
-- running one of its SQLITE_PREPARE_NO_VTAB statements.  Below, a
-- trigger on an FTS5 shadow table calls rtreecheck() on a view, and
-- the view queries the FTS5 table while FTS5 is writing it.
--
.if capable('unsafe') AND capable('fts5') AND capable('rtree')
.mode --reset list
.open :memory:
.testcase 300
.dbconfig defensive off
.check defensive off
.testcase 301
PRAGMA trusted_schema=ON;
CREATE VIRTUAL TABLE f USING fts5(a);
INSERT INTO f(f,rank) VALUES('pgsz',64);
CREATE VIEW x AS SELECT (SELECT count(*) FROM f('w*')),1,2;
CREATE VIEW x_node AS SELECT 1 nodeno, x'00000000' data;
CREATE VIEW x_rowid AS SELECT 1,2 WHERE 0;
CREATE VIEW x_parent AS SELECT 1,2 WHERE 0;
CREATE TRIGGER f1 AFTER INSERT ON f_idx BEGIN SELECT rtreecheck('x'); END;
CREATE TABLE notes1(t);
CREATE TRIGGER n1 AFTER INSERT ON notes1 BEGIN
  INSERT INTO f VALUES('w00 w01 w02 w03 w04 w05 w06 w07 w08 w09 w10 w11 w12
    w13 w14 w15 w16 w17 w18 w19 w20 w21 w22 w23 w24 w25 w26 w27 w28 w29');
END;
INSERT INTO notes1 VALUES('hello');
.check --glob '*rror near line *: SQL logic error*'
.testcase 302
SELECT count(*) FROM notes1;
SELECT count(*) FROM f;
.check "0\n0"

-- The same view is fine when FTS5 is not running a statement of its own.
.testcase 303
CREATE TABLE notes2(t);
CREATE TRIGGER n2 AFTER INSERT ON notes2 BEGIN SELECT rtreecheck('x'); END;
DROP TRIGGER f1;
INSERT INTO f VALUES('w1 w2 w3');
INSERT INTO notes2 VALUES('hello');
SELECT * FROM x;
.check "1|1|2"

-- A second form: the trigger flushes the FTS5 table again while a
-- secure-delete is in progress.
.open :memory:
.testcase 310
.dbconfig defensive off
.check defensive off
.testcase 311
PRAGMA trusted_schema=ON;
CREATE VIRTUAL TABLE g USING fts5(a, tokendata=1);
INSERT INTO g(g,rank) VALUES('secure-delete',1);
INSERT INTO g VALUES('alpha beta'),('alpha beta');
CREATE VIEW y AS SELECT (SELECT count(*) FROM g('alpha')),1,2;
CREATE VIEW y_node AS SELECT 1 nodeno, x'00000000' data;
CREATE VIEW y_rowid AS SELECT 1,2 WHERE 0;
CREATE VIEW y_parent AS SELECT 1,2 WHERE 0;
CREATE TABLE once(n);
CREATE TRIGGER g1 AFTER INSERT ON g_config WHEN NOT EXISTS(SELECT 1 FROM once)
BEGIN
  INSERT INTO once VALUES(1);
  SELECT rtreecheck('y');
END;
DELETE FROM g WHERE rowid=2;
.check --glob '*rror near line *: SQL logic error*'
.testcase 312
SELECT count(*) FROM g;
.check 2
.endif /* capable('unsafe') AND capable('fts5') AND capable('rtree') */

-- The same rule without FTS5 or R-Tree.  The 'NOVTAB' argument makes
-- tryeval() prepare the next statement with SQLITE_PREPARE_NO_VTAB.
-- That statement calls tryeval() again, and the inner statement, which
-- is prepared without the flag, tries to use a virtual table.
--
.if capable('unsafe')
.if capable('generate_series') AND capable('sqlite_dbpage')
.mode --reset list
.open :memory:
.testcase 400
CREATE TABLE t1(x);
SELECT tryeval('NOVTAB','FAIL',
  'SELECT tryeval(''FAIL'',''SELECT count(*) FROM generate_series(1,5)'')');
.check --glob '*rror near line *: unsafe use of a virtual table*'

-- A write to a virtual table fails at OP_VBegin, before anything is read.
.testcase 401
SELECT tryeval('NOVTAB','FAIL',
  'SELECT tryeval(''FAIL'',
     ''UPDATE sqlite_dbpage SET data=data WHERE pgno=1'')');
.check --glob '*rror near line *: unsafe use of a virtual table*'

-- Ordinary tables may still be used, and virtual tables may be used
-- again once the SQLITE_PREPARE_NO_VTAB statement has finished.
.testcase 402
SELECT tryeval('NOVTAB','FAIL',
  'SELECT tryeval(''FAIL'',''INSERT INTO t1 VALUES(7) RETURNING x'')');
.check 7
.testcase 403
SELECT tryeval('FAIL',
  'SELECT tryeval(''FAIL'',''SELECT count(*) FROM generate_series(1,5)'')');
SELECT count(*) FROM generate_series(1,5);
SELECT x FROM t1;
.check "5\n5\n7"
.endif /* capable('generate_series') AND capable('sqlite_dbpage') */
.endif /* capable('unsafe') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 03
--
-- In a tokendata=1 table, fts5IterSetOutputsTokendata() must not merge
-- the position list of a token form that is already at EOF.  The leaf
-- below holds three forms of "a".  Form x has row 10 and then, by a
-- rowid delta that wraps, row 1 with eight positions.  Forms y and z
-- have row 1000 and then row 1.  When y and z reach row 1, form x is
-- at EOF but still has rowid 1, and its leaf has been freed.
--
.if capable('unsafe') AND capable('fts5')
.mode --reset list
.open :memory:
.testcase 500
.dbconfig defensive off
.check defensive off
.testcase 501
CREATE VIRTUAL TABLE t USING fts5(x, tokendata=1);
INSERT INTO t(rowid,x) VALUES
  (1,'a'),(2,'a'),(10,'a'),(11,'a'),(1000,'a'),(1001,'a'),(1002,'a');
UPDATE t_content SET c0='w w w w w w w w w w w w' WHERE rowid=1;
UPDATE t_data SET block=unhex(
  '0000004c04306100780a0202fffffffffffffffff71003030303030303030301'
  || '7987680202fffffffffffffffc19020203017a87680203fffffffffffffffc19'
  || '020301100202020202020202041a12'
) WHERE id=137438953473;
SELECT rowid, highlight(t,0,'[',']') FROM t WHERE t MATCH 'a';
.check <<END
10|[a]
1|w [w] [w] [w] [w] [w] [w] [w] [w] w w w
1000|[a]
1|[w] [w] w w w w w w w w w w
2|[a]
END
.endif /* capable('unsafe') AND capable('fts5') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 05
--
-- A view in place of an FTS5 shadow table calls rtreecheck() on a second
-- view, and that view queries the same FTS5 table.  FTS5 reads %_docsize
-- and %_idx with SQLITE_PREPARE_NO_VTAB statements, so the nested query
-- fails rather than reentering FTS5.  See also bug 01 above.
--
.if capable('unsafe') AND capable('fts5') AND capable('rtree')
.mode --reset list
.open :memory:
.testcase 600
.dbconfig defensive off
.check defensive off
.testcase 601
PRAGMA trusted_schema=ON;
CREATE VIRTUAL TABLE f USING fts5(a);
INSERT INTO f VALUES('one two three');
INSERT INTO f VALUES('two three four');
CREATE TABLE k(id, sz);
INSERT INTO k SELECT * FROM f_docsize;
DROP TABLE f_docsize;
CREATE VIEW f_docsize(id,sz) AS
  SELECT id, sz FROM k WHERE rtreecheck('x') IS NOT NULL;
CREATE VIEW x AS
  SELECT (SELECT count(*) FROM (SELECT rank FROM f('two') ORDER BY rank)),1,2;
CREATE VIEW x_node AS SELECT 1 nodeno, x'00000000' data;
CREATE VIEW x_rowid AS SELECT 1,2 WHERE 0;
CREATE VIEW x_parent AS SELECT 1,2 WHERE 0;
SELECT bm25(f) FROM f('three');
.check --glob '*rror near line *: SQL logic error*'

.open :memory:
.testcase 610
.dbconfig defensive off
.check defensive off
.testcase 611
PRAGMA trusted_schema=ON;
CREATE VIRTUAL TABLE f USING fts5(a);
INSERT INTO f VALUES('one two three');
INSERT INTO f VALUES('two three four');
CREATE TABLE k(segid, term, pgno, PRIMARY KEY(segid, term)) WITHOUT ROWID;
INSERT INTO k SELECT * FROM f_idx;
DROP TABLE f_idx;
CREATE VIEW f_idx(segid,term,pgno) AS
  SELECT segid, term, pgno FROM k WHERE rtreecheck('x') IS NOT NULL;
CREATE VIEW x AS SELECT (SELECT count(*) FROM f('two')),1,2;
CREATE VIEW x_node AS SELECT 1 nodeno, x'00000000' data;
CREATE VIEW x_rowid AS SELECT 1,2 WHERE 0;
CREATE VIEW x_parent AS SELECT 1,2 WHERE 0;
SELECT count(*) FROM f('three');
.check --glob '*rror near line *: SQL logic error*'
.endif /* capable('unsafe') AND capable('fts5') AND capable('rtree') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 34
--
-- fts5IndexExtractColset() must not copy past the end of a position list
-- when a column number runs off its end.  The leaf below holds term "x"
-- in row 1 with a 56-byte position list.  The last byte of the list is
-- an 0x01 column marker, so the 9-byte column number that follows lies
-- past its end.  Filtering the list by two columns used to write past
-- the end of the output buffer.
--
.if capable('unsafe') AND capable('fts5')
.mode --reset list
.open :memory:
.testcase 700
.dbconfig defensive off
.check defensive off
.testcase 701
CREATE VIRTUAL TABLE t USING fts5(a, b, c, d);
INSERT INTO t VALUES('x', 'y', 'z', 'w');
UPDATE t_data SET block=unhex(
  '0000004a0230780170020202020202020202020202020202020202020202'
  || '020202020202020202020202020202020202020202020202020202020202'
  || '020202020180808080808080800104'
) WHERE id=137438953473;
SELECT rowid FROM t WHERE t MATCH '{a b}:x';
.check --glob '*rror near line *: fts5: corruption in table "t"*'
.endif /* capable('unsafe') AND capable('fts5') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 13
--
-- In the image below, indexes ib and i1 share interior page 6.  The
-- REPLACE deletes a row from i1, which changes page 6 and leaves the
-- cursor on ib with a stale position in page 6.  When balance() then
-- runs for ib, that position is past the last cell.  balance() must
-- see that the parent no longer points to the child page and report
-- corruption.  Pages that the INSERT does not need are left as zeros.
--
.mode --reset list
.open --hexdb
| size 14848 pagesize 512 filename t13.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 01 00 00 00 1d   .....@  ........
|     96: 00 2e 95 cc 0d 00 00 00 04 01 3c 00 01 be 01 9b   ..........<.....
|    112: 01 64 01 3c 00 00 00 00 00 00 00 00 00 00 00 00   .d.<............
|    304: 00 00 00 00 00 00 00 00 00 00 00 00 26 04 06 17   ............&...
|    320: 11 0f 01 3b 69 6e 64 65 78 69 31 74 07 43 52 45   ...;indexi1t.CRE
|    336: 41 54 45 20 49 4e 44 45 58 20 69 31 20 4f 4e 20   ATE INDEX i1 ON 
|    352: 74 28 64 29 35 03 06 17 11 0f 01 59 69 6e 64 65   t(d)5......Yinde
|    368: 78 69 62 74 04 43 52 45 41 54 45 20 55 4e 49 51   xibt.CREATE UNIQ
|    384: 55 45 20 49 4e 44 45 58 20 69 62 20 4f 4e 20 74   UE INDEX ib ON t
|    400: 28 62 29 20 57 48 45 52 45 20 63 21 02 06 17 35   (b) WHERE c!...5
|    416: 0f 01 00 69 6e 64 65 78 73 71 6c 69 74 65 5f 61   ...indexsqlite_a
|    432: 75 74 6f 69 6e 64 65 78 5f 74 5f 31 74 03 40 01   utoindex_t_1t.@.
|    448: 06 17 0f 0f 01 71 74 61 62 6c 65 74 74 02 43 52   .....qtablett.CR
|    464: 45 41 54 45 20 54 41 42 4c 45 20 74 28 61 20 55   EATE TABLE t(a U
|    480: 4e 49 51 55 45 20 4f 4e 20 43 4f 4e 46 4c 49 43   NIQUE ON CONFLIC
|    496: 54 20 52 45 50 4c 41 43 45 2c 62 2c 63 2c 64 29   T REPLACE,b,c,d)
| page 2 offset 512
|      0: 0d 00 00 00 01 01 f5 00 01 f5 00 00 00 00 00 00   ................
|    496: 00 00 00 00 00 09 03 05 01 01 01 01 06 00 00 05   ................
| page 3 offset 1024
|      0: 0a 00 00 00 01 01 fa 00 01 fa 00 00 00 00 00 00   ................
|    496: 00 00 00 00 00 00 00 00 00 00 05 03 01 01 06 03   ................
| page 4 offset 1536
|      0: 02 00 00 00 01 01 f4 00 00 00 00 05 01 f4 00 00   ................
|    496: 00 00 00 00 00 00 00 06 07 03 02 02 13 88 23 28   ..............#(
| page 5 offset 2048
|      0: 0a 00 00 00 01 01 f8 00 01 f8 00 00 00 00 00 00   ................
| page 6 offset 2560
|      0: 02 00 00 00 14 01 25 00 00 00 00 1c 01 f6 01 eb   ......%.........
|     16: 01 e0 01 d5 01 ca 01 bf 01 b4 01 a9 01 9e 01 93   ................
|     32: 01 88 01 7d 01 72 01 67 01 5c 01 51 01 46 01 3b   .....r.g...Q.F.;
|     48: 01 30 01 25 01 88 01 7d 00 00 00 00 00 00 00 00   .0.%............
|    384: 13 06 03 02 01 04 af 01 00 00 00 12 06 03 02 01   ................
|    400: 04 4b 01 00 00 00 11 06 03 02 01 03 e7 01 00 00   .K..............
|    448: 00 00 0d 06 03 02 01 02 57 01 00 00 00 0c 06 03   ........W.......
|    464: 02 01 01 f3 01 00 00 00 0b 06 03 02 01 01 8f 01   ................
|    480: 00 00 00 0a 06 03 02 01 01 2b 01 00 00 00 09 06   .........+......
|    496: 03 02 01 00 c7 01 00 00 00 08 05 03 01 01 63 01   ..............c.
| page 7 offset 3072
|      0: 02 00 00 00 01 01 f4 00 00 00 00 05 01 f4 00 00   ................
|    496: 00 00 00 00 00 00 00 06 07 03 02 02 13 88 23 28   ..............#(
| page 8 offset 3584
|      0: 0a 00 00 00 02 01 f4 00 01 fa 01 f4 00 00 00 00   ................
|    496: 00 00 00 00 05 03 01 01 0a 01 05 03 01 01 05 03   ................
| page 9 offset 4096
|      0: 0a 00 00 00 01 01 f9 00 01 f9 00 00 00 00 00 00   ................
| page 10 offset 4608
|      0: 0a 00 00 00 01 01 f9 00 01 f9 00 00 00 00 00 00   ................
| page 19 offset 9216
|      0: 0a 00 00 00 01 01 f9 00 01 f9 00 00 00 00 00 00   ................
| page 28 offset 13824
|      0: 0a 00 00 00 38 00 78 00 01 f9 01 f2 01 eb 01 e4   ....8.x.........
| end t13.db
.testcase 800
INSERT INTO t VALUES(6,2100,1,6500);
.check --glob '*rror near line *: database disk image is malformed*'

-- Make the parent cell at iIdx point to a different page.  Index ib is
-- given the same root content as i1, so the two share their interior
-- pages.  The insert into i1 splits a leaf, which adds a cell to the
-- shared parent and shifts the cell that the ib cursor uses.
--
.if capable('sqlite_dbpage') AND capable('generate_series')
.open :memory:
.dbconfig defensive off
.testcase 810
PRAGMA page_size=512;
CREATE TABLE t(b, d);
CREATE UNIQUE INDEX ib ON t(b);
CREATE INDEX i1 ON t(d);
INSERT INTO t SELECT x, x FROM
  (SELECT printf('%04d-%.60c',value,'x') AS x FROM generate_series(1,82));
UPDATE sqlite_dbpage SET data=(SELECT data FROM sqlite_dbpage WHERE pgno=
  (SELECT rootpage FROM sqlite_schema WHERE name='i1'))
 WHERE pgno=(SELECT rootpage FROM sqlite_schema WHERE name='ib');
INSERT INTO t VALUES(printf('%04d-%.60c',67,'x')||'z',
                     printf('%04d-%.60c',43,'x')||'z');
.check --glob '*rror near line *: database disk image is malformed*'

-- Make the parent cell at iIdx extend past the usable part of the page.
-- With 8 reserved bytes, the usable size is 504.  Cell 0 of shared page
-- 36 is moved to offset 501 and given child page 7 and the key '0006'.
--
.open :memory:
.dbconfig defensive off
.filectrl reserve_bytes 8
.testcase 820
PRAGMA page_size=512;
CREATE TABLE t(b, d);
CREATE UNIQUE INDEX ib ON t(b);
CREATE INDEX i1 ON t(d);
INSERT INTO t SELECT x, x FROM
  (SELECT printf('%04d-%.60c',value,'x') AS x FROM generate_series(1,49));
UPDATE sqlite_dbpage SET data=(SELECT data FROM sqlite_dbpage WHERE pgno=
  (SELECT rootpage FROM sqlite_schema WHERE name='i1'))
 WHERE pgno=(SELECT rootpage FROM sqlite_schema WHERE name='ib');
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,24) || '01F5'
   || substr(hex(data),29,974) || '00000007' || '06' || '0215' || hex('0006'))
 WHERE pgno=36;
INSERT INTO t VALUES(printf('%04d-%.60c',27,'x')||'z',
                     printf('%04d-%.60c',5,'x')||'z');
.check --glob '*rror near line *: database disk image is malformed*'
.endif /* capable('sqlite_dbpage') AND capable('generate_series') */

-- Bug sqlite.org/bugs/forumpost/c06500300c: An fts3/4 incremental merge
-- must not loop forever if an interior segment node is its own child.
-- Segment 0 of level 0 has a root node of height 2.  Each of its interior
-- nodes is replaced by an empty node of height 1 with itself as its only
-- child.  The progress handler interrupts the merge if it loops.
--
.if capable('fts4')
.mode --reset quote
.open :memory:
.dbconfig defensive off
.testcase 900
PRAGMA page_size=512;
CREATE VIRTUAL TABLE t1 USING fts4(a);
WITH RECURSIVE c(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM c WHERE i<2000)
  INSERT INTO t1 SELECT printf('%08x%08x%08x',
      (i*2654435761)%4294967296, (i*40503)%4294967296, i) FROM c;
INSERT INTO t1(t1) VALUES('optimize');
WITH RECURSIVE c(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM c WHERE i<200)
  INSERT INTO t1 SELECT printf('%08x%08x%08x',
      (i*2246822519)%4294967296, (i*40503)%4294967296, i) FROM c;
WITH RECURSIVE c(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM c WHERE i<200)
  INSERT INTO t1 SELECT printf('%08x%08x%08x',
      (i*3266489917)%4294967296, (i*40503)%4294967296, i) FROM c;
SELECT substr(hex(root),1,2) FROM t1_segdir WHERE level=0 AND idx=0;
.check <<END
'02'
END
.testcase 910
UPDATE t1_segments SET block = x'01' || unhex(CASE WHEN blockid<128
         THEN printf('%02x', blockid)
         ELSE printf('%02x%02x', (blockid&127)|128, blockid>>7) END)
 WHERE blockid > (SELECT leaves_end_block FROM t1_segdir
                   WHERE level=0 AND idx=0)
   AND blockid <= (SELECT CAST(end_block AS INT) FROM t1_segdir
                    WHERE level=0 AND idx=0);
.progress --timeout 10
INSERT INTO t1(t1) VALUES('merge=1,2');
.check --glob '*rror near line *: database disk image is malformed*'
.progress 0
.endif /* capable('fts4') */

-- 2026-12-16 OSS Scanner report bug 14
--
-- The header of interior page 3 says the cell content area starts at
-- offset 1, inside the header, and the first freeblock is at offset 4.
-- Cells 0 and 1 are placed so that the freeblock chain stays valid as
-- balance() drops them.  The insert then overflows page 3 and
-- balance_deeper() copied it using the bad content offset.  The
-- database is reopened so that page 3 is read again from the file.
--
.if capable('sqlite_dbpage') AND capable('generate_series')
.mode --reset list
.open --new misc007-14.db
PRAGMA page_size = 4096;
.dbconfig defensive off
CREATE TABLE t(a);
CREATE INDEX ti ON t(a);
INSERT INTO t SELECT printf('%.300c','m') FROM generate_series(1,52);
UPDATE sqlite_dbpage SET data = unhex('02000400030001000000000B01D002000FF6'
   || hex(zeroblob(446)) || '0000000403030009'
   || hex(zeroblob(40)) || '0000000504030E09FF'
   || hex(zeroblob(247)) || '00000004'
   || hex(zeroblob(3314)) || '0000000905031009FFFF')
 WHERE pgno=3;
.open misc007-14.db
.testcase 1000
INSERT INTO t VALUES(printf('%.400c','a'));
.check --glob '*rror near line *: database disk image is malformed*'
.endif /* capable('sqlite_dbpage') AND capable('generate_series') */

-- 2026-12-16 OSS Scanner report bug 35
--
-- The root of r-tree r says its depth is 39, the most that is accepted.
-- Every node on the path from the root to leaf 1000 is full, so one
-- insert splits each of them in turn, and then the root.  The root split
-- used to make the depth 40, past RTREE_MAX_DEPTH, with no check.
--
.if capable('rtree')
.mode --reset list
.open :memory:
.dbconfig defensive off
PRAGMA page_size=512;
CREATE VIRTUAL TABLE r USING rtree(id,x0,x1);
WITH RECURSIVE
  i(n) AS (SELECT 1 UNION ALL SELECT n+1 FROM i WHERE n<26),
  fake(c) AS (SELECT group_concat(printf('%016x447A0000447A4000',9000000+n),'')
                FROM i),
  d(lvl) AS (SELECT 0 UNION ALL SELECT lvl+1 FROM d WHERE lvl<39)
REPLACE INTO r_node(nodeno,data)
  SELECT CASE WHEN lvl=39 THEN 1 ELSE 1000+lvl END,
         unhex(printf('%04x001b%016x000000003F800000',
                      lvl, CASE WHEN lvl=0 THEN 1 ELSE 999+lvl END)
               || (SELECT c FROM fake) || hex(zeroblob(12)))
    FROM d;
WITH RECURSIVE d(lvl) AS (SELECT 0 UNION ALL SELECT lvl+1 FROM d WHERE lvl<38)
INSERT INTO r_parent SELECT 1000+lvl, CASE WHEN lvl=38 THEN 1 ELSE 1001+lvl END
  FROM d;
.testcase 1100
INSERT INTO r VALUES(5,0,1);
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 1110
SELECT count(*), (SELECT hex(substr(data,1,2)) FROM r_node WHERE nodeno=1)
  FROM r_node;
.check 40|0027
.endif /* capable('rtree') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 26
--
-- A trigger on an r-tree shadow table must not be able to use the r-tree
-- while the r-tree is writing its shadow tables.  Below, rtreecheck()
-- queries r while r is writing r_node.  That used to release a node that
-- had already been freed.
--
.if capable('unsafe') AND capable('rtree')
.mode --reset list
.open :memory:
.testcase 1200
.dbconfig defensive off
.check defensive off
PRAGMA trusted_schema=ON;
CREATE VIRTUAL TABLE r USING rtree(id,x1,x2,y1,y2);
CREATE TRIGGER tr AFTER INSERT ON r_node BEGIN SELECT rtreecheck('r'); END;
.testcase 1210
INSERT INTO r VALUES(1,1,2,1,2);
.check --glob '*rror near line *: SQL logic error*'
.testcase 1220
DROP TRIGGER tr;
SELECT count(*), rtreecheck('r') FROM r;
.check 0|ok
.endif /* capable('unsafe') AND capable('rtree') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 28
--
-- A schema row of type 'index' that holds a CREATE TRIGGER, and an R-Tree
-- table with a non-zero rootpage, used to make VACUUM create the trigger
-- and the R-Tree in the vacuum database.  Copying t then fired the
-- trigger, which left the R-Tree with an open blob handle on the vacuum
-- database after that database was closed.  VACUUM now runs only CREATE
-- TABLE and CREATE INDEX text from the schema, so the R-Tree and the
-- trigger are dropped and the real index on t is kept.
--
.if capable('rtree')
.mode --reset list
.open :memory:
.dbconfig defensive off
.testcase 1300
CREATE TABLE t(a);
INSERT INTO t VALUES(1);
CREATE UNIQUE INDEX ti ON t(a);
CREATE VIRTUAL TABLE r USING rtree(id, x0, x1);
PRAGMA writable_schema=ON;
UPDATE sqlite_schema SET rootpage=2 WHERE name='r';
DELETE FROM sqlite_schema WHERE name GLOB 'r_*';
INSERT INTO sqlite_schema VALUES('index', 'tr', 't', 0,
  'CREATE TRIGGER tr AFTER INSERT ON t BEGIN INSERT INTO r VALUES(1,0,1); END'
);
PRAGMA writable_schema=RESET;
VACUUM;
.check
.testcase 1310
SELECT type, name FROM sqlite_schema ORDER BY name;
SELECT a FROM t;
PRAGMA integrity_check;
.check table|t index|ti 1 ok
.endif /* capable('rtree') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 17
--
-- A corrupt *-wal or hot *-journal file may claim that the database is
-- 0xFFFFFFFF pages in size.  When the next transaction committed, the
-- limit passed to the page cache to truncate it, size+1, used to wrap
-- around to 0.  That discarded every page in the cache, including those
-- in use by other statements.  Below, the UPDATE and count(*) are run part
-- way through a scan of p.  The scan used to go on to return rows of t.
--
-- Refusing to use the corrupt file is also acceptable, so long as no row
-- of t is returned by the scan of p.
--
.if capable('unsafe') AND NOT capable('OMIT_WAL')
.mode --reset list
.open --new misc007-17.db
PRAGMA page_size=512;
PRAGMA auto_vacuum=0;
CREATE TABLE u(a);
CREATE TABLE p(b);
CREATE TABLE t(b);
INSERT INTO u VALUES(1);
WITH RECURSIVE s(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM s WHERE i<10)
  INSERT INTO p SELECT 'p' || hex(zeroblob(50)) FROM s;
WITH RECURSIVE s(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM s WHERE i<140)
  INSERT INTO t SELECT 't' || hex(zeroblob(50)) FROM s;

-- A hot journal with no records, for a database of 0xFFFFFFFF pages.
--
.open :memory:
.testcase 1300
SELECT writefile('misc007-17.db-journal',
  unhex('d9d505f920a163d7' || '00000000' || '00000000' || 'ffffffff'
     || '00000200' || '00000200') || zeroblob(484));
.check 512
.open misc007-17.db
.testcase 1310
SELECT substr(b,1,1), CASE WHEN rowid=2 THEN
    tryeval('UPDATE u SET a=a+1') || tryeval('SELECT count(*) FROM t')
  END FROM p;
.check --notglob '*t|*'
.testcase 1320
SELECT count(*) FROM p WHERE b GLOB 'p*';
.check 10

-- A wal file holding one frame, for page 2 (the root of u).  The frame
-- commits a database of 0xFFFFFFFF pages.
--
.testcase 1325
PRAGMA journal_mode=wal;
.check wal
.open :memory:
.testcase 1330
SELECT writefile('misc007-17.db-wal',
  unhex('377f0683002de21800000200000000001111111122222222'
     || '2715dbe8f010d7c3'
     || '00000002ffffffff1111111122222222cf2b5d040343e228'
     || '0d0000000101fc0001fc') || zeroblob(498) || unhex('02010209'));
.check 568
.open misc007-17.db
.testcase 1340
SELECT substr(b,1,1), CASE WHEN rowid=2 THEN
    tryeval('UPDATE u SET a=a+1') || tryeval('SELECT count(*) FROM t')
  END FROM p;
.check --notglob '*t|*'
.open :memory:
.endif /* capable('unsafe') AND NOT capable('OMIT_WAL') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 18
--
.if capable('sqlite_dbpage')
.mode --reset list
.open :memory:
.dbconfig defensive off
PRAGMA page_size=512;
PRAGMA auto_vacuum=1;
CREATE TABLE a(x INTEGER PRIMARY KEY, y);
CREATE TABLE b(k);
CREATE INDEX bi ON b(k);
CREATE TABLE junk(z);
INSERT INTO b VALUES(zeroblob(600));
INSERT INTO junk VALUES(zeroblob(5000));
UPDATE sqlite_dbpage
   SET data=CAST(substr(data,1,508) || x'7FFFFFF0' AS BLOB)
 WHERE pgno=(SELECT rootpage FROM sqlite_schema WHERE name='bi');
BEGIN;
WITH RECURSIVE c(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM c WHERE i<20)
  INSERT INTO a SELECT i, zeroblob(200) FROM c;
.testcase 1400
SELECT a.x, tryeval('DELETE FROM junk', 'COMMIT')
  FROM a CROSS JOIN b INDEXED BY bi ORDER BY a.x DESC;
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 1410
SELECT (SELECT count(*) FROM a), (SELECT length(z) FROM junk);
.check 0|5000
.endif /* capable('sqlite_dbpage') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 36
--
-- The page-size in the header of a hot journal may be different from that
-- of the database.  If the rollback of such a journal failed, the pager was
-- left using the page-size of the journal, while the b-tree layer continued
-- to use that of the database.  If the journal page-size is the smaller of
-- the two, later statements overran the page buffers.
--
-- The journal below is for a database of 0xFFFFFFFE 32KiB pages.  Extending
-- the database to that size fails with SQLITE_IOERR on file-systems that do
-- not support 128TiB files (e.g. ext4).  On others the rollback succeeds,
-- and this test proves nothing, but should still pass.
--
.if capable('unsafe')
.mode --reset list
.open --new misc007-36.db
PRAGMA page_size=65536;
CREATE TABLE t(a);
INSERT INTO t VALUES(1),(2),(3);
.testcase 1500
SELECT writefile('misc007-36.db-journal',
  unhex('d9d505f920a163d7' || '00000000' || '00000000' || 'fffffffe'
     || '00000200' || '00008000') || zeroblob(484));
.check 512
.testcase 1510
SELECT count(*) FROM t;
.check --glob '*'
-- Make the journal go away, as if another process had rolled it back.
.testcase 1520
SELECT writefile('misc007-36.db-journal', '');
.check 0
.testcase 1530
SELECT count(*) FROM t;
.check 3
.testcase 1540
CREATE TABLE t2(x);
SELECT name FROM sqlite_schema;
PRAGMA integrity_check;
.check "t\nt2\nok"
.open :memory:
.system rm -f misc007-36.db misc007-36.db-journal
.endif /* capable('unsafe') */

------------------------------------------------------------------------------
-- 2026-12-16 OSS Scanner report bug 37
--
-- If the "more than N aggregate terms" error was raised while replacing an
-- indexed expression within an aggregate function argument by a reference to
-- the index column, the AggInfo object was left holding a pointer to a stack
-- variable of a function that had already returned.  The code generator then
-- used that pointer.
--
.mode --reset list
.open :memory:
CREATE TABLE t(a,b);
CREATE INDEX i ON t(a+1,a+2,a+3);
.limit column 2
.testcase 1600
SELECT b, sum(coalesce(a+1,a+2,a+3)) FROM t INDEXED BY i GROUP BY b;
.check --glob more than 2 aggregate terms

-- The separator passed to concat_ws() is a BLOB and the database encoding
-- is UTF-16. At one point this was causing an error because value_bytes()
-- was being called before value_text().
--
.mode --reset list
.open :memory:
PRAGMA encoding='UTF-16le';
CREATE TABLE t1(a);
INSERT INTO t1 VALUES(x'61006200');
.testcase 1700
SELECT hex(concat_ws(a, 'x', 'y')) FROM t1;
.check 7800610062007900
.testcase 1710
SELECT hex(concat_ws(CAST(a AS TEXT), 'x', 'y')) FROM t1;
.check 7800610062007900

-- sqlite3_value_frombind() should return false for a CAST expression, even
-- if the operand of the CAST is a bound parameter.  fts3_tokenizer() returns
-- NULL if its argument is not a bound parameter.
--
.if capable('fts3') AND NOT capable('ENABLE_FTS3_TOKENIZER')
.mode --reset list
.open :memory:
.parameter init
.parameter set ?1 simple
.testcase 1800
SELECT typeof(fts3_tokenizer(?1)), typeof(fts3_tokenizer(?1 || ''));
.check blob|null
.testcase 1810
SELECT typeof(fts3_tokenizer(CAST(?1 AS TEXT)));
.check null
.parameter set ?1 "x'73696d706c65'"
.testcase 1820
SELECT typeof(fts3_tokenizer(CAST(?1 AS BLOB)));
.check null
.parameter clear
.endif /* capable('fts3') */

-- 2026-12-26 https://sqlite.org/bugs/forumpost/4cd0b66843
--
-- A WHERE term must not be pushed down into the arms of an EXCEPT if it
-- may evaluate differently in each arm because the arms have different
-- affinities.  The subquery below is empty, so adding a WHERE clause to
-- the outer query must not cause it to return a row.
--
.mode --reset list
.open :memory:
CREATE TABLE u(a INTEGER);
INSERT INTO u VALUES(1);
.testcase 1900
SELECT count(*) FROM (SELECT a AS x FROM u EXCEPT SELECT 1);
.check 0
.testcase 1910
SELECT count(*) FROM (SELECT a AS x FROM u EXCEPT SELECT 1) WHERE x='1';
.check 0

-- 2026-12-26 https://sqlite.org/bugs/forumpost/075ebafbbb
--
-- A COLLATE on the ORDER BY of a compound SELECT must not affect which rows
-- the compound operator considers distinct, even if the compound SELECT is
-- part of a trigger program.
--
.mode --reset list
.open :memory:
CREATE TABLE t1(a TEXT);
CREATE TABLE t2(b TEXT);
CREATE TABLE lg(id INTEGER PRIMARY KEY, x TEXT);
CREATE TABLE s1(z INT);
INSERT INTO t1 VALUES('a'), ('B'), ('c');
INSERT INTO t2 VALUES('A'), ('b'), ('D');
CREATE TRIGGER tr1 AFTER INSERT ON s1 BEGIN
  INSERT INTO lg(x)
    SELECT a FROM t1 UNION SELECT b FROM t2 ORDER BY 1 COLLATE nocase;
END;
.testcase 2000
SELECT group_concat(a) FROM (
  SELECT a FROM t1 UNION SELECT b FROM t2 ORDER BY 1 COLLATE nocase
);
.check A,a,B,b,c,D
.testcase 2010
INSERT INTO s1 VALUES(1);
SELECT group_concat(x) FROM (SELECT x FROM lg ORDER BY id);
.check A,a,B,b,c,D

-- 2026-12-26 https://sqlite.org/bugs/forumpost/bd7e0dfb3d
--
-- If an aggregate query with a GROUP BY clause reads the value of an
-- expression from an index, the collation sequence and affinity of the
-- original expression must still be used.
--
.mode --reset list
.open :memory:
CREATE TABLE t1(a INT, b TEXT);
INSERT INTO t1 VALUES(1,'open'), (1,'Open'), (1,'paid'), (2,'OPEN');
CREATE INDEX i1 ON t1(a, (b||'') COLLATE nocase);
.testcase 2100
SELECT a, sum((b||'') COLLATE nocase = 'open') FROM t1 GROUP BY a;
.check <<END
1|2
2|1
END
.testcase 2110
SELECT a, count(DISTINCT (b||'') COLLATE nocase) FROM t1 GROUP BY a;
.check <<END
1|2
2|1
END
CREATE TABLE t2(a INT, b);
INSERT INTO t2 VALUES(1,'10'), (1,10);
CREATE INDEX i2 ON t2(a, CAST(b AS INT));
.testcase 2120
SELECT a, sum(CAST(b AS INT) = '10') FROM t2 GROUP BY a;
.check 1|2
CREATE TABLE t3(a INT, b TEXT, d);
INSERT INTO t3 VALUES
  (1,'open','10'), (1,'Open',10), (1,'paid',10.5), (1,NULL,NULL),
  (2,'OPEN','010'), (2,'10','x');
CREATE INDEX i3 ON t3(a, (b||'') COLLATE nocase);
CREATE INDEX i4 ON t3(a, (b||'') COLLATE rtrim COLLATE nocase);
CREATE INDEX i5 ON t3(a, CAST(d AS INT));
CREATE INDEX i6 ON t3(CAST(d AS INT), a);
CREATE INDEX i7 ON t3(a, CAST(d AS TEXT));
CREATE INDEX i8 ON t3(a, CAST(b AS TEXT) COLLATE nocase);
-- Explicit collation sequence
.testcase 2130
SELECT a,
  sum((b||'') COLLATE nocase IN ('open', 'x')),
  sum((b||'') COLLATE nocase BETWEEN 'open' AND 'open'),
  sum(CASE (b||'') COLLATE nocase WHEN 'open' THEN 1 ELSE 0 END),
  sum(((b||'') COLLATE nocase, 1) = ('open', 1)),
  sum(1) FILTER (WHERE (b||'') COLLATE nocase = 'open')
FROM t3 INDEXED BY i3 GROUP BY a;
.check <<END
1|2|2|2|2|2
2|1|1|1|1|1
END
-- Two COLLATE operators. The outermost is used.
.testcase 2140
SELECT a,
  sum((b||'') COLLATE rtrim COLLATE nocase = 'open')
FROM t3 INDEXED BY i4 GROUP BY a;
.check <<END
1|2
2|1
END
-- Numeric affinity
.testcase 2150
SELECT a,
  sum(CAST(d AS INT) = '10'),
  sum('10' = CAST(d AS INT)),
  sum(CAST(d AS INT) IN ('10', 'x')),
  sum(CAST(d AS INT) BETWEEN '10' AND '11'),
  sum(CASE CAST(d AS INT) WHEN '10' THEN 1 ELSE 0 END)
FROM t3 INDEXED BY i5 GROUP BY a;
.check <<END
1|3|3|3|3|3
2|1|1|1|1|1
END
-- Numeric affinity, with a sorter used for the GROUP BY
.testcase 2160
SELECT a,
  sum(CAST(d AS INT) = '10'),
  sum('10' = CAST(d AS INT)),
  sum(CAST(d AS INT) IN ('10', 'x')),
  sum(CAST(d AS INT) BETWEEN '10' AND '11'),
  sum(CASE CAST(d AS INT) WHEN '10' THEN 1 ELSE 0 END)
FROM t3 INDEXED BY i6 GROUP BY a;
.check <<END
1|3|3|3|3|3
2|1|1|1|1|1
END
-- Text affinity
.testcase 2170
SELECT a,
  sum(CAST(d AS TEXT) = 10)
FROM t3 INDEXED BY i7 GROUP BY a;
.check <<END
1|2
2|0
END
-- Both a collation sequence and an affinity
.testcase 2180
SELECT a,
  sum(CAST(b AS TEXT) COLLATE nocase = 'open'),
  sum(CAST(b AS TEXT) COLLATE nocase = 10)
FROM t3 INDEXED BY i8 GROUP BY a;
.check <<END
1|2|0
2|1|1
END

-- 2026-12-28 https://sqlite.org/bugs/forumpost/0dfbe055ba
--
-- If a query with a window function has a GROUP BY term that resolves to
-- an integer constant, that constant must not be mistaken for a column
-- number when the GROUP BY is moved into a sub-query.
--
.mode --reset list
.open :memory:
CREATE TABLE t1(a, b);
INSERT INTO t1 VALUES(2,0), (1,3);
-- A text constant.  This works even without a fix.
.testcase 2300
SELECT 'x' AS k, count(a) OVER () FROM t1 GROUP BY k;
.check x|1
.testcase 2310
SELECT 1 AS k, count(a) OVER () FROM t1 GROUP BY k;
.check 1|1
.testcase 2320
SELECT 1 AS k, count(a) OVER () FROM t1 GROUP BY 1;
.check 1|1
.testcase 2330
SELECT 5 AS k, count(*) OVER () FROM t1 GROUP BY k;
.check 5|1
.testcase 2340
SELECT 1 AS k, sum(count(*)) OVER () FROM t1 GROUP BY k;
.check 1|2

-- 2026-12-28 https://sqlite.org/bugs/forumpost/5a8f01c389
--
-- An UPDATE that uses a partial index "WHERE a=1" to find the rows to
-- modify must not assume that column "a" is still 1 when it evaluates the
-- SET expressions.  A trigger or foreign key action fired for an earlier
-- row may have changed it.
--
.mode --reset list
.open :memory:
CREATE TABLE t1(a INT, b INT, same INT);
INSERT INTO t1 VALUES (1, 1, NULL), (1, 1, NULL);
CREATE INDEX i1 ON t1(b) WHERE a = 1;
CREATE TRIGGER r1 AFTER UPDATE OF same ON t1 BEGIN
  UPDATE t1 SET a = 2, b = 2;
END;
.testcase 2500
UPDATE t1 SET same = (a = b) WHERE a = 1;
SELECT * FROM t1;
.check <<END
2|2|1
2|2|1
END

-- As above, but using ON UPDATE CASCADE instead of a trigger.
--
.open :memory:
PRAGMA foreign_keys = ON;
CREATE TABLE t2(
  k INT UNIQUE,
  a INT REFERENCES t2(k) ON UPDATE CASCADE,
  b INT REFERENCES t2(k) ON UPDATE CASCADE,
  same INT
);
INSERT INTO t2 VALUES (1, 1, 1, NULL), (5, 1, 1, NULL);
CREATE INDEX i2 ON t2(b) WHERE a = 1;
.testcase 2510
UPDATE t2 SET k = k + 1, same = (a = b) WHERE a = 1;
SELECT a, b, same FROM t2;
.check <<END
2|2|1
2|2|1
END

-- Column "a" is not replaced by a constant for this UPDATE, as there is a
-- trigger.  So the planner must not treat i3 as a covering index.
--
.open :memory:
CREATE TABLE t3(a INT, b INT, c INT);
INSERT INTO t3 VALUES (1, 1, 0), (1, 5, 0), (2, 5, 0);
CREATE INDEX i3 ON t3(b) WHERE a = 1;
CREATE TRIGGER r3 AFTER UPDATE ON t3 BEGIN SELECT 1; END;
.testcase 2520
UPDATE t3 SET c = 7 WHERE a = 1 AND a+b > 3;
SELECT * FROM t3;
.check <<END
1|1|0
1|5|7
2|5|0
END

------------------------------------------------------------------------------
-- https://sqlite.org/bugs/forumpost/c0666aaa54
--
-- An FTS4 incremental merge must not read or write past the end of a buffer
-- if the root node of a segment ends part way through the child pointer
-- varint.  The %_segdir table is replaced by a view that uses unhex(), as
-- a blob read directly from a table is always followed by zero bytes.
--
.if capable('fts4')
.open :memory:
.mode list
.testcase 2600
.dbconfig defensive off
.check defensive off
PRAGMA page_size = 512;
CREATE VIRTUAL TABLE t USING fts4(a);
CREATE TABLE doc(s);
WITH RECURSIVE c(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM c WHERE i<150)
INSERT INTO doc SELECT group_concat(format('w%05d',i), ' ') FROM c;
INSERT INTO t(a) SELECT s FROM doc;
INSERT INTO t(a) SELECT s FROM doc;
CREATE TABLE sd AS
  SELECT level, idx, start_block, leaves_end_block, end_block,
         hex(root) AS r FROM t_segdir;
DROP TABLE t_segdir;
CREATE VIEW t_segdir AS
  SELECT level, idx, start_block, leaves_end_block, end_block,
         unhex(r) AS root FROM sd;
UPDATE sd SET r = '01FFFFFFFFFFFFFF';
.testcase 2610
INSERT INTO t(t) VALUES('merge=1,2');
.check --glob '*rror near line *: database disk image is malformed*'

UPDATE sd SET r = '01';
.testcase 2620
INSERT INTO t(t) VALUES('merge=1,2');
.check --glob '*rror near line *: database disk image is malformed*'
.endif /* capable('fts4') */

------------------------------------------------------------------------------
-- 2026-12-27 https://sqlite.org/bugs/forumpost/2026-12-27T18:28:54Z
--
-- A unary + or CAST on a column keeps the collating sequence of the
-- column.  That must still be so when an aggregate query with a GROUP BY
-- reads the expression from an index.
--
.mode --reset list
.open :memory:
CREATE TABLE t1(a INT, b TEXT COLLATE nocase);
INSERT INTO t1 VALUES(1,'Open'), (1,'open'), (1,'paid');
CREATE INDEX i1 ON t1(a, CAST(b AS TEXT));
CREATE INDEX i2 ON t1(a, +b);
.testcase 2700
SELECT sum(CAST(b AS TEXT)='open'),
       sum(CAST(b AS TEXT) BETWEEN 'open' AND 'open')
  FROM t1 INDEXED BY i1 GROUP BY a;
.check 2|2
.testcase 2710
SELECT sum(+b='open'), sum(+b BETWEEN 'open' AND 'open'),
       sum(+b IN ('open','x'))
  FROM t1 INDEXED BY i2 GROUP BY a;
.check 2|2|2
.testcase 2720
SELECT sum(CAST(b AS TEXT) COLLATE binary='open')
  FROM t1 INDEXED BY i1 GROUP BY a;
.check 1

-- 2026-12-30
--
-- An aggregate query reads "b COLLATE nocase" from an index on a
-- generated column.  The column number is that of the index, so it must
-- not be looked up in the table.  This was a heap over-read.
--
.mode --reset list
.open :memory:
CREATE TABLE t2(a INT, b TEXT, g TEXT AS (b COLLATE nocase));
INSERT INTO t2(a,b) VALUES(1,'X'), (1,'x'), (1,'1'), (1,'y');
CREATE INDEX i3 ON t2(a, a, a, a, a, g);
.testcase 2800
SELECT sum((b COLLATE nocase) IN ('x','1','z')), sum((b COLLATE nocase)='x'),
       count(DISTINCT b COLLATE nocase)
  FROM t2 INDEXED BY i3 GROUP BY a;
.check 3|2|3

-- https://sqlite.org/bugs/forumpost/b4f5c34ce1
--
-- For an order=desc FTS4 table, the doclist created by merging the first
-- two tokens of a phrase must be followed by zeroed padding, as it is an
-- input to the merge with the third token.  With a corrupt index, the
-- first merge may output a column number with no positions.  The second
-- then consumes the 0x00 terminator as if it were a position, and
-- fts3PoslistCopy() would read past the end of the buffer.  This was a
-- heap over-read, visible only with ASAN or valgrind.
--
.if capable('fts4')
.mode --reset list
.open :memory:
.testcase 2900
.dbconfig defensive off
.check defensive off
CREATE VIRTUAL TABLE f4 USING fts4(c0,c1,c2,c3,c4,order=desc);
INSERT INTO f4(rowid,c0) VALUES(1,'a ab b');
UPDATE f4_segdir SET root=x'00016124010110010101100101011001010110010101100101011001018080808080808080800100';
.testcase 2910
SELECT quote(offsets(f4)) FROM f4 WHERE f4 MATCH '"a a a"' ORDER BY docid DESC;
.check --glob '*rror near line *: database disk image is malformed*'
.endif /* capable('fts4') */

-- https://sqlite.org/bugs/forumpost/b6d70f791d
--
.if capable('fts4')
.mode --reset list
.open :memory:
CREATE TABLE s0(id, v);
CREATE VIEW f5_stat(id, value) AS SELECT id, substr(v,1) FROM s0;
CREATE TRIGGER f5_stat_ins INSTEAD OF INSERT ON f5_stat BEGIN
  INSERT INTO s0 VALUES(new.id, new.value);
END;
CREATE VIRTUAL TABLE f5 USING fts4(
  c1,c2,c3,c4,c5,c6,c7,c8,c9,c10,c11,c12,c13,
  c14,c15,c16,c17,c18,c19,c20,c21,c22,c23,c24,c25,c26,
  c27,c28,c29,c30,c31,c32,c33,c34,c35,c36,c37,c38,c39,
  c40,c41,c42,c43,c44,c45,c46,c47,c48,c49,c50,c51,c52,
  c53,c54,c55,c56,c57,c58,c59,c60,c61,c62,c63,c64,c65,
  c66,c67,c68,c69,c70,c71,c72,c73,c74,c75,c76,c77,c78,
  c79,c80,c81,c82,c83,c84,c85,c86,c87,c88,c89,c90,c91,
  c92,c93,c94,c95,c96,c97,c98,c99,c100,c101,c102,c103,c104,
  c105,c106,c107,c108,c109,c110,c111,c112,c113,c114,c115,c116,c117,
  c118,c119,c120,c121
);
INSERT INTO f5(c1) VALUES('hello');
DELETE FROM s0;
INSERT INTO s0 VALUES(0, unhex('01' || replace(hex(zeroblob(1201)),'00','80')));
.testcase 3000
SELECT length(matchinfo(f5,'a')) FROM f5 WHERE f5 MATCH 'hello';
.check --glob '*rror near line *: database disk image is malformed*'
.endif /* capable('fts4') */

-- https://sqlite.org/bugs/forumpost/c6ae2229ce
--
.if capable('fts4')
.mode --reset list
.open :memory:
.dbconfig defensive off
CREATE VIRTUAL TABLE t1 USING fts4(a);
WITH RECURSIVE h(l) AS (SELECT 0 UNION ALL SELECT l+1 FROM h WHERE l<60000)
INSERT INTO t1_segdir SELECT l,15,0,0,0,x'00016103010200' FROM h;
.testcase 3100
INSERT INTO t1 VALUES('hello');
.check --glob '*rror near line *: database disk image is malformed*'

-- Levels 0 to 1023 only. The merge must not write to level 1024, as that
-- belongs to the next index or language-id.
CREATE VIRTUAL TABLE t2 USING fts4(a);
WITH RECURSIVE h(l) AS (SELECT 0 UNION ALL SELECT l+1 FROM h WHERE l<1023)
INSERT INTO t2_segdir SELECT l,15,0,0,0,x'00016103010200' FROM h;
.testcase 3110
INSERT INTO t2 VALUES('hello');
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 3120
SELECT count(*), max(level) FROM t2_segdir;
.check 1024|1023

-- An incremental merge of level 1023 must not write to level 1024 either.
CREATE VIRTUAL TABLE t3 USING fts4(a);
INSERT INTO t3 VALUES('hello world');
INSERT INTO t3 VALUES('hello there');
UPDATE t3_segdir SET level=1023;
.testcase 3130
INSERT INTO t3(t3) VALUES('merge=100,2');
.check --glob '*rror near line *: database disk image is malformed*'
.testcase 3140
SELECT count(*) FROM t3 WHERE t3 MATCH 'hello';
.check 2
.endif /* capable('fts4') */

-- https://sqlite.org/bugs/forumpost/1cad0afc45
--
-- When a parenthesized join contains a FULL or RIGHT JOIN with a USING
-- clause, an outer USING must use the merged column, even if the left-most
-- table with that column is not adjacent to the FULL or RIGHT JOIN.
--
.mode --reset list
.open :memory:
CREATE TABLE product(id INT, name TEXT);
CREATE TABLE stock(id INT);
CREATE TABLE shop(city TEXT);
CREATE TABLE price(id INT, price INT);
INSERT INTO product VALUES(1, 'Lamp'), (2, 'Chair');
INSERT INTO stock VALUES(1);
INSERT INTO shop VALUES('Oslo');
INSERT INTO price VALUES(1, 30), (2, 50);
.testcase 3200
SELECT id, name, price
FROM product JOIN (stock JOIN shop FULL JOIN price USING (id)) USING (id)
ORDER BY id;
.check <<END
1|Lamp|30
2|Chair|50
END
.testcase 3210
SELECT id, name, price
FROM product JOIN (stock JOIN shop RIGHT JOIN price USING (id)) USING (id)
ORDER BY id;
.check <<END
1|Lamp|30
2|Chair|50
END

-- The expansion of "*" must include the merged column once only, and not
-- the original column from the left-most table.
--
.testcase 3220
SELECT * FROM (SELECT 1) JOIN (stock JOIN shop FULL JOIN price USING (id))
ORDER BY price;
.check <<END
1|1|Oslo|30
1|2||50
END

-- An unqualified reference to the merged column is not ambiguous, even if
-- there are only inner joins.
--
.testcase 3230
SELECT id, price FROM (SELECT 1) JOIN (stock JOIN shop JOIN price USING (id));
.check 1|30

-- The left-most table with the USING column is not the first table in
-- the parentheses.  Its column becomes the merged column.
--
.testcase 3240
SELECT * FROM (SELECT 1) JOIN (shop JOIN stock FULL JOIN price USING (id))
ORDER BY price;
.check <<END
1|Oslo|1|30
1||2|50
END

-- A table to the left of stock also has the USING column, so stock does
-- not provide the merged column.
--
CREATE TABLE stock2(id INT, n INT);
INSERT INTO stock2 VALUES(1, 7), (2, 8);
.testcase 3250
SELECT * FROM (SELECT 1)
  JOIN (stock2 JOIN stock USING (id) FULL JOIN price USING (id))
ORDER BY price;
.check <<END
1|1|7|30
1|2||50
END

-- https://sqlite.org/bugs/forumpost/c86d62002e
--
-- If a CTE is materialized once and used more than once, and the ORDER BY
-- was omitted when it was materialized, then min() and max() must not assume
-- that the stored rows are in ORDER BY order.
--
.mode --reset list
.open :memory:
CREATE TABLE game(player TEXT, points INT);
INSERT INTO game VALUES('Bill', 4), ('Avery', 9), ('Cleo', 7);
.testcase 3300
WITH v AS (SELECT DISTINCT player, points FROM game ORDER BY points)
SELECT player, points FROM v
WHERE points = (SELECT max(points) FROM v)
ORDER BY player;
.check Avery|9
.testcase 3310
WITH v AS (SELECT DISTINCT player, points FROM game ORDER BY points DESC)
SELECT player, points FROM v
WHERE points = (SELECT max(points) FROM v)
ORDER BY player;
.check Avery|9

-- The same, but the ORDER BY is omitted because the CTE is part of a join.
--
.testcase 3320
WITH v AS (SELECT DISTINCT player, points FROM game ORDER BY points)
SELECT player, points FROM v, (SELECT 1)
WHERE points = (SELECT max(points) FROM v);
.check Avery|9

-- The ORDER BY of the CTE is omitted, then the ORDER BY of the subquery
-- is moved into the CTE when the subquery is flattened.
--
.testcase 3330
WITH v AS (
  SELECT DISTINCT player, points
  FROM (SELECT player, points FROM game ORDER BY player)
  ORDER BY points
)
SELECT player, points FROM v
WHERE points = (SELECT max(points) FROM v)
ORDER BY player;
.check Avery|9

-- https://sqlite.org/bugs/forumpost/a7c81e160f
--
-- Window functions with equal PARTITION BY and ORDER BY clauses must all
-- see tied rows in the same order, even if a window function with a
-- different ORDER BY appears between them.  Any order of the tied rows is
-- allowed, so only check that the row with row_number() 1 is the one
-- returned by first_value().
--
.mode --reset list
.open :memory:
CREATE TABLE player(name TEXT, points INT, joined INT);
INSERT INTO player VALUES('Ann', 20, 2021), ('Bob', 20, 2022), ('Cid', 20, 2023);
.testcase 3400
SELECT name=leader FROM (
  SELECT name,
         row_number() OVER (ORDER BY points DESC) AS place,
         rank() OVER (ORDER BY joined DESC) AS newest,
         first_value(name) OVER (ORDER BY points DESC) AS leader
  FROM player
) WHERE place=1;
.check 1

-- https://sqlite.org/bugs/forumpost/068b316d91
--
-- A row value inequality is passed to xBestIndex in a weaker form: for
-- "(value,0)>(2,5)" the virtual table sees only "value>=2".  So a LIMIT or
-- OFFSET must not be passed to the virtual table along with it.
--
.if capable('vtab')
.mode --reset list
.open :memory:
.testcase 3500
SELECT value FROM generate_series(1,5) WHERE (value, 0) > (2, 5) LIMIT 1;
.check 3
.testcase 3510
SELECT value FROM generate_series(1,5) WHERE (value, 9) < (4, 5)
ORDER BY value DESC LIMIT 1;
.check 3
.testcase 3520
SELECT value FROM generate_series(1,5) WHERE (value, 0) > (2, 5)
LIMIT 1 OFFSET 1;
.check 4
.testcase 3530
CREATE TABLE t1(a, b);
INSERT INTO t1 VALUES(2, 5);
SELECT (
  SELECT value FROM generate_series(1,5) WHERE (value, 0) > (t1.a, 5) LIMIT 1
) FROM t1;
.check 3
.endif /* capable('vtab') */
