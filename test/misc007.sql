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
