#!sqlite3
#
# 2026-11-30
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#

#-----------------------------------------------------------------------------
# Bug 2026-11-30T15:08:52Z sqlite.org/bugs/info/1dc82378d5a9c505
#
# Out-of-bounds read on aXRef in sqlite3Update after mid-compile TEMP
# VIEW reset
#
.if capable('rtree') AND capable('fts5') AND capable('bytecode')
.open :memory:
.mode list --colsep ,
.testcase 100
.dbconfig defensive off
PRAGMA trusted_schema=ON;
.check defensive off
.testcase 110
ATTACH ':memory:' AS aux;
CREATE VIEW main.t_back AS SELECT
  1 AS c1,1 AS c2,1 AS c3,1 AS c4,1 AS c5,1 AS c6,1 AS c7,1 AS c8,
  1 AS c9,1 AS c10,1 AS c11,1 AS c12,1 AS c13,1 AS c14,1 AS c15,1 AS c16,
  1 AS c17,1 AS c18,1 AS c19,1 AS c20,1 AS c21,1 AS c22,1 AS c23,1 AS c24,
  1 AS c25,1 AS c26,1 AS c27,1 AS c28,1 AS c29,1 AS c30,1 AS c31,1 AS c32;
CREATE TABLE aux.t_back(
  c1,c2,c3,c4,c5,c6,c7,c8,c9,c10,c11,c12,c13,c14,c15,c16,
  c17,c18,c19,c20,c21,c22,c23,c24,c25,c26,c27,c28,c29,c30,c31,c32,
  c33,c34,c35,c36,c37,c38,c39,c40,c41,c42,c43,c44,c45,c46,c47,c48,
  c49,c50,c51,c52,c53,c54,c55,c56,c57,c58,c59,c60
);
CREATE VIRTUAL TABLE rt USING rtree(id, x0, x1);
CREATE VIEW my_view AS
  SELECT 1 AS rowid, 'rt_rowid' AS tbl, '10' AS stat
  WHERE (
    (SELECT count(*) FROM bytecode('DROP VIEW temp.v_dummy')) +
    (SELECT count(*) FROM bytecode('SELECT * FROM v0'))
  ) >= 0;
PRAGMA writable_schema=ON;
CREATE VIRTUAL TABLE sqlite_stat1 USING fts5(tbl, stat, content="my_view");
PRAGMA writable_schema=RESET;
WITH RECURSIVE c(n) AS (VALUES(0) UNION ALL SELECT n+1 FROM c WHERE n<59)
  SELECT count(tryeval(format('CREATE TABLE td%d(x)',n)) IS NULL) FROM c;
.check 60
.testcase 120
CREATE TEMP VIEW v0 AS SELECT * FROM t_back;
CREATE TEMP VIEW v_dummy AS SELECT 1;
CREATE TEMP TRIGGER tr INSTEAD OF UPDATE ON v0 BEGIN SELECT 1; END;
SELECT * FROM v0;
.check 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
.testcase 130
DROP VIEW main.t_back;
UPDATE v0 SET c1 = 1 FROM (SELECT 1)
WHERE EXISTS(SELECT 1 FROM rt)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5)
  AND (1,2,3,4,5) = (1,2,3,4,5);
.check --glob argument to bytecode() is not a valid SQL statement
.endif

#-----------------------------------------------------------------------------
# Bug 2026-11-30T15:11:05Z sqlite.org/bugs/info/c0a1c7b1b18838ea
#
# NULL pointer dereference on pTab->aCol in selectExpander after
# mid-walk view reset
#
.if capable('rtree') AND capable('fts5') AND capable('bytecode')
.open :memory:
.mode list --colsep ,
.testcase 200
.dbconfig defensive off
.check defensive off
.testcase 210
PRAGMA trusted_schema=ON;
ATTACH ':memory:' AS aux;
CREATE VIRTUAL TABLE aux.t_back USING rtree(id, x0, x1);
CREATE VIEW aux.my_view AS
  SELECT 1 AS rowid, 't_back_rowid' AS tbl, '10' AS stat
  WHERE (SELECT count(*) FROM bytecode('DROP VIEW temp.v_dummy')) >= 0;
PRAGMA writable_schema = ON;
CREATE VIRTUAL TABLE aux.sqlite_stat1 USING fts5(tbl, stat, content="my_view");
PRAGMA writable_schema = RESET;
CREATE TABLE main.t_back(
  c1 INT, c2 INT, c3 INT, c4 INT, c5 INT,
  c6 INT, c7 INT, c8 INT, c9 INT, c10 INT,
  c11 INT, c12 INT, c13 INT, c14 INT, c15 INT,
  c16 INT, c17 INT, c18 INT, c19 INT, c20 INT
);
CREATE TEMP VIEW v_dummy AS SELECT 1;
CREATE TEMP VIEW v0 AS SELECT * FROM t_back;
SELECT * FROM v0;
.check
.testcase 220
DROP TABLE main.t_back;
SELECT * FROM v0;
.check --glob "expected 20 columns for 'v0' but got 3"
.endif

#-----------------------------------------------------------------------------
# Bug 2026-11-30T15:10:39Z sqlite.org/bugs/info/198663711e1ccdc0
#
# Heap use-after-free on Table in vtabCallConstructor() when a nested
# prepare of "PRAGMA writable_schema=RESET" runs during xCreate
#
.if capable('rtree') AND capable('fts5') AND capable('bytecode')
.open :memory:
.mode list --colsep ,
.testcase 300
.dbconfig defensive off
PRAGMA trusted_schema=ON;
.check defensive off
.testcase 310
CREATE VIEW my_view AS
  SELECT 1 AS rowid, 'rt_rowid' AS tbl, '10' AS stat
  WHERE (SELECT count(*) FROM bytecode('PRAGMA writable_schema=RESET'))>=0;
PRAGMA writable_schema=ON;
CREATE VIRTUAL TABLE sqlite_stat1 USING fts5(tbl, stat, content="my_view");
PRAGMA writable_schema=RESET;
CREATE VIRTUAL TABLE rt USING rtree(id, x0, x1);
INSERT INTO rt VALUES(1, 2, 3);
SELECT * FROM rt;
.check 1,2.0,3.0
.endif

#-----------------------------------------------------------------------------
# Bug 2026-11-30T15:10:10Z sqlite.org/bugs/info/817e25dc3c87f39e
#
# Heap use-after-free in sqlite3TriggerList() when a nested prepare of a
# statement with RETURNING links in the RETURNING trigger of an outer
# statement whose compile is still underway
#
.if capable('rtree') AND capable('fts5') AND capable('bytecode')
.open :memory:
.mode list --colsep ,
.testcase 400
.dbconfig defensive off
PRAGMA trusted_schema=ON;
.check defensive off
.testcase 410
CREATE TABLE t_ret(a INT);
CREATE VIRTUAL TABLE rt USING rtree(id, x0, x1);
INSERT INTO rt VALUES(5, 1, 2);
CREATE VIEW my_view AS
  SELECT 1 AS rowid, 'rt_rowid' AS tbl, '10' AS stat
   WHERE (SELECT count(*)
            FROM bytecode('INSERT INTO t_ret SELECT 1 RETURNING *'))>=0;
PRAGMA writable_schema=ON;
CREATE VIRTUAL TABLE sqlite_stat1 USING fts5(tbl, stat, content="my_view");
PRAGMA writable_schema=RESET;
INSERT INTO t_ret SELECT id FROM rt RETURNING *;
SELECT * FROM t_ret;
.check 5 5
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/2ad4f31f64
#
# Data race on SortSubtask.nSpill in sqlite3VdbeSorterClose() causes
# SQLITE_DBSTATUS_TEMPBUF_SPILL to under-report bytes written by sorter
# worker threads when a sort ends early (e.g. due to LIMIT).
#
.open :memory:
.testcase 500
PRAGMA threads=2;
.check --glob '[02]'
.if capable('vtab')
.if capable('generate_series') AND (SELECT threads FROM pragma_threads)=2
# The amount spilled depends on the page and cache sizes.
PRAGMA page_size=4096;
PRAGMA cache_size=-2000;
.stats on
.testcase 510
SELECT count(*) FROM generate_series(1,6000)
 GROUP BY printf('%0500d', value) LIMIT 1;
.check --glob '*Temporary data spilled to disk: 8107276*'
.stats off
.endif
.endif /* capable('vtab') */

#-----------------------------------------------------------------------------
# Bug 2026-11-30T15:10:10Z sqlite.org/bugs/info/817e25dc3c87f39e
#
# The RETURNING trigger is at the head of the trigger list.  A trigger body
# that writes some other table must not see the RETURNING trigger of the
# outer statement, even if that table has the same name in another schema.
#
.open :memory:
.mode list --colsep ,
.testcase 600
CREATE TABLE log(x);
CREATE TEMP TABLE t1(a);
CREATE TEMP TRIGGER tr1 AFTER INSERT ON t1 BEGIN
  INSERT INTO main.log VALUES(new.a);
END;
INSERT INTO t1 VALUES(1) RETURNING a, (SELECT count(*) FROM log);
.check 1,0
.testcase 610
SELECT x FROM log;
.check 1
.testcase 620
CREATE TABLE main.t2(a);
CREATE TRIGGER main.tr2 AFTER INSERT ON main.t2 BEGIN
  INSERT INTO log VALUES('main.t2');
END;
CREATE TEMP TABLE t2(a);
CREATE TEMP TRIGGER tr3 AFTER INSERT ON temp.t2 BEGIN
  INSERT INTO main.t2 VALUES(new.a);
  INSERT INTO log VALUES('temp.t2');
END;
DELETE FROM log;
INSERT INTO temp.t2 VALUES(7) RETURNING a;
.check 7
.testcase 630
SELECT x FROM log ORDER BY rowid;
.check "main.t2\ntemp.t2\n"
.testcase 640
SELECT (SELECT group_concat(a) FROM main.t2), (SELECT group_concat(a) FROM temp.t2);
.check 7,7
#
# Repeat with BEFORE triggers that write some other table, so that the
# AFTER triggers are coded after that table's trigger list was built.
#
.testcase 650
CREATE TABLE t3(a);
CREATE TABLE log2(x);
CREATE TRIGGER t3b BEFORE INSERT ON t3 BEGIN
  INSERT INTO log VALUES('t3-before');
END;
CREATE TRIGGER t3a AFTER INSERT ON t3 BEGIN
  INSERT INTO log VALUES('t3-after');
END;
CREATE TRIGGER loga AFTER INSERT ON log BEGIN
  INSERT INTO log2 VALUES(new.x);
END;
INSERT INTO t3 VALUES(3) RETURNING a;
.check 3
.testcase 660
SELECT x FROM log2 ORDER BY rowid;
.check "t3-before\nt3-after\n"
.testcase 670
CREATE TABLE main.t4(a);
CREATE TRIGGER main.t4m AFTER INSERT ON main.t4 BEGIN
  INSERT INTO log VALUES('main.t4');
END;
CREATE TEMP TABLE t4(a);
CREATE TEMP TRIGGER t4b BEFORE INSERT ON temp.t4 BEGIN
  INSERT INTO main.t4 VALUES(new.a);
END;
CREATE TEMP TRIGGER t4a AFTER INSERT ON temp.t4 BEGIN
  INSERT INTO log VALUES('temp.t4');
END;
DELETE FROM log;
INSERT INTO temp.t4 VALUES(4) RETURNING a;
.check 4
.testcase 680
SELECT x FROM log ORDER BY rowid;
.check "main.t4\ntemp.t4\n"

#-----------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/fde4dc22e6 issue 5
#
# Heap-buffer-overflow write in fts3EvalDeferredPhrase().  The output
# buffer for merging a deferred token's position list with the
# undeferred part of a phrase is sized from the deferred token's position
# list alone.  A corrupt position list for the undeferred token ("tok2")
# made of repeated 0x02 bytes produces one output entry for each one,
# overflowing the buffer.
#
.if capable('fts4')
.open :memory:
.dbconfig defensive off
.testcase 700
CREATE VIRTUAL TABLE ft USING fts4(a, b);
INSERT INTO ft(docid, a, b) VALUES(1, 'tok1 tok2', 'x');
DELETE FROM ft_segdir;
DELETE FROM ft_segments;
INSERT INTO ft_segdir(level, idx, start_block, leaves_end_block, end_block,
                      root)
  VALUES(0, 0, 1, 2, 2, X'010104746F6B32');
INSERT INTO ft_segments(blockid, block)
  VALUES(1, X'0004746F6B3103010200' || zeroblob(10000));
INSERT INTO ft_segments(blockid, block)
  VALUES(2, X'0004746F6B32420103' ||
         unhex(replace(hex(zeroblob(63)), '00', '02')) || X'00');
.check ''
.testcase 710
SELECT docid FROM ft WHERE ft MATCH '"tok1 tok2"';
.check 1
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/fde4dc22e6 issue 6
#
# 6A: Heap-buffer-overflow write in fts3PoslistMerge() called by
# fts3EvalNearTrim().  The position lists for "a" and "b" contain column
# lists in a non-increasing order (column 2 then column 1, repeated).
# fts3PoslistMerge() emits more output than the input, but
# fts3EvalNearTrim() writes the output over the input in place, assuming
# it can only shrink, so the buffer overflows.
#
.if capable('fts4')
.open :memory:
.dbconfig defensive off
.testcase 800
CREATE VIRTUAL TABLE ft USING fts4(c0, c1, c2);
INSERT INTO ft(rowid, c0, c1, c2) VALUES(1, 'a', 'b', 'c');
DELETE FROM ft_segdir;
INSERT INTO ft_segdir(level, idx, start_block, leaves_end_block, end_block,
                      root)
VALUES(0, 0, 0, 0, 0,
  X'0001615601' ||
  unhex(replace(hex(zeroblob(12)), '00', '01020201010204')) || X'00' ||
  X'0001624A01' ||
  unhex(replace(hex(zeroblob(12)), '00', '010203010103')) || X'00'
);
.check ''
.testcase 810
SELECT rowid FROM ft WHERE ft MATCH 'a NEAR/5 b';
.check --glob '*rror near line *: database disk image is malformed*'

# 6B: Signed 64-bit integer overflow in fts3PoslistPhraseMerge().  The
# position lists contain positions close to INT64_MAX, so that 
# "iPos1 + nToken" overflows.  Only detectable with UBSAN.
#
.open :memory:
.dbconfig defensive off
.testcase 820
CREATE VIRTUAL TABLE ft_phr USING fts4(x);
INSERT INTO ft_phr VALUES('a b');
UPDATE ft_phr_segdir SET root = X'00'
   || X'016114' || X'01'
   || X'FFFFFFFFFFFFFFFF7F' || X'FFFFFFFFFFFFFFFF7F' || X'00'
   || X'00016214' || X'01'
   || X'FFFFFFFFFFFFFFFF7F' || X'FFFFFFFFFFFFFFFF7F' || X'00';
.check ''
.testcase 830
SELECT rowid FROM ft_phr WHERE ft_phr MATCH 'a NEAR/10 b';
.check --glob '*rror near line *: database disk image is malformed*'
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/fde4dc22e6 issue 7
#
# Heap use-after-free in the rtree module.  The corrupt tree has node 1
# (the root) listed as a child of node 3, which is itself a child of node
# 1.  During UPDATE OR REPLACE, reinserting cells makes the root node its
# own parent.  An error is detected, but rtreeUpdate() goes on to call
# rtreeDeleteRowid() anyway, which frees the root node and then uses it.
#
# Each node blob is 820 bytes, the node size used by a new 1-dimensional
# rtree table, so that the nodes can be loaded without reopening the db.
#
.if capable('rtree')
.open :memory:
.dbconfig defensive off
.testcase 900
CREATE VIRTUAL TABLE rt USING rtree(id, x1, x2);
INSERT INTO rt VALUES(1, 0, 10);
INSERT INTO rt VALUES(2, 0, 10);
DELETE FROM rt_node;
DELETE FROM rt_rowid;
DELETE FROM rt_parent;
INSERT INTO rt_node VALUES(1, unhex(
   '00010003' ||
   '00000000000000030000000000000000' ||
   '00000000000000040000000000000000' ||
   '00000000000000010000000000000000' ||
   hex(zeroblob(768))
));
INSERT INTO rt_node VALUES(3, unhex(
   '00000002' ||
   '00000000000000020000000000000000' ||
   '00000000000000010000000000000000' ||
   hex(zeroblob(784))
));
INSERT INTO rt_node VALUES(2, unhex(
   '00000001' ||
   '00000000000000020000000000000000' ||
   hex(zeroblob(800))
));
INSERT INTO rt_parent VALUES(2, 3);
INSERT INTO rt_parent VALUES(3, 1);
INSERT INTO rt_rowid VALUES(2, 2);
INSERT INTO rt_rowid VALUES(1, 1);
.check ''
.testcase 910
UPDATE OR REPLACE rt SET id = 2 WHERE id = 1;
.check -glob "*rror near line *: database disk image is malformed*"
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/fde4dc22e6 issue 8
#
# Out-of-bounds read of db->aDb[] in dropColumnFunc().  The schema
# contains an index on sqlite_stat1 whose expression calls the internal
# function sqlite_drop_column() with a schema index of 100.  DROP TABLE
# deletes rows from sqlite_stat1 using sqlite3NestedParse(), and internal
# functions are allowed in nested parses, so the index expression is
# evaluated, even with defensive=on and trusted_schema=off.
#
.if capable('vtab')  /* vtab required for ALTER TABLE */
.open :memory:
.dbconfig defensive off
.testcase 1000
CREATE TABLE t_drop(a INT);
CREATE TABLE fake_stat1(tbl, idx, stat);
INSERT INTO fake_stat1 VALUES('t_drop', 'idx', '1');
CREATE INDEX idx_stat1 ON fake_stat1(tbl);
PRAGMA writable_schema = ON;
UPDATE sqlite_schema
   SET name = 'sqlite_stat1',
       tbl_name = 'sqlite_stat1',
       sql = 'CREATE TABLE sqlite_stat1(tbl, idx, stat)'
 WHERE name = 'fake_stat1';
UPDATE sqlite_schema
   SET tbl_name = 'sqlite_stat1',
       sql = 'CREATE INDEX idx_stat1 ON sqlite_stat1(' ||
             'sqlite_drop_column(100, ''CREATE TABLE x(a, b)'', 0))'
 WHERE name = 'idx_stat1';
PRAGMA writable_schema = RESET;
.check ''
.dbconfig defensive on
.dbconfig trusted_schema off
.testcase 1010
DROP TABLE t_drop;
.check -glob "*rror near line *: unsafe use of sqlite_drop_column()*"
.endif /* capable('vtab') */

#-------------------------------------------------------------------------
# A dbstat table on an attached schema remembered the index of that
# schema, which DETACH can change.  The table then read the wrong schema,
# or freed memory once the schema itself was detached.
#
.if capable('dbstat')
.open :memory:
.mode list
ATTACH ':memory:' AS aux1;
ATTACH ':memory:' AS aux2;
CREATE TABLE aux2.t2(x);
CREATE VIRTUAL TABLE temp.ds USING dbstat(aux2);
DETACH aux1;
ATTACH ':memory:' AS aux3;
CREATE TABLE aux3.t3(x);
.testcase 1100
SELECT group_concat(name || '.' || schema, ' ') FROM temp.ds;
.check 'sqlite_schema.aux2 t2.aux2'
.testcase 1110
DETACH aux2;
SELECT name FROM temp.ds;
.check -glob "*rror near line *: no such database: aux2*"
.testcase 1120
ATTACH ':memory:' AS aux2;
CREATE TABLE aux2.t4(x);
SELECT group_concat(name || '.' || schema, ' ') FROM temp.ds;
.check 'sqlite_schema.aux2 t4.aux2'
.endif /* capable('dbstat') */

#-------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/7fc9fa3faf issue 1
#
# An FTS5 cursor with no rank= constraint used the default rank strings
# of the table without copying them.  A trigger that changed the default
# rank during the scan freed those strings while the cursor still used
# them.  The scan now keeps the rank that was in effect when it started.
# The rank of row 2 is computed only after the trigger fires for row 1.
#
.if capable('fts5')
.open :memory:
.mode list
.dbconfig defensive on
.dbconfig trusted_schema off
CREATE VIRTUAL TABLE ft USING fts5(c0, c1);
INSERT INTO ft(rowid, c0, c1) VALUES(1, 'hello', 'world'),
                                    (2, 'hello hello', 'world');
INSERT INTO ft(ft, rank) VALUES('rank', 'bm25(3.0, 2.0)');
CREATE TABLE t1(id INT PRIMARY KEY, val REAL);
INSERT INTO t1 VALUES(1, 0.0), (2, 0.0);
CREATE TRIGGER t1u AFTER UPDATE ON t1 BEGIN
  INSERT INTO ft(ft, rank) VALUES('rank', 'bm25(10.0, 20.0)');
END;
.testcase 1200
INSERT INTO t1(id, val)
  SELECT ft.rowid, iif(ft.rowid=1, 1.0, ft.rank) FROM ft
   WHERE ft MATCH 'hello'
  ON CONFLICT(id) DO UPDATE SET val = excluded.val;
SELECT id FROM t1
 WHERE val = (SELECT rank FROM ft WHERE ft MATCH 'hello'
               AND rank MATCH 'bm25(3.0, 2.0)' AND ft.rowid=t1.id);
.check 2
.testcase 1210
SELECT v FROM ft_config WHERE k='rank';
.check 'bm25(10.0, 20.0)'
.testcase 1220
DROP TRIGGER t1u;
UPDATE t1 SET val = 0.0;
INSERT INTO ft(ft, rank) VALUES('rank', 'bm25()');
CREATE TRIGGER t1u AFTER UPDATE ON t1 BEGIN
  INSERT INTO ft(ft, rank) VALUES('rank', 'bm25(10.0, 20.0)');
END;
INSERT INTO t1(id, val)
  SELECT ft.rowid, iif(ft.rowid=1, 1.0, ft.rank) FROM ft
   WHERE ft MATCH 'hello'
  ON CONFLICT(id) DO UPDATE SET val = excluded.val;
SELECT id FROM t1
 WHERE val = (SELECT rank FROM ft WHERE ft MATCH 'hello'
               AND rank MATCH 'bm25()' AND ft.rowid=t1.id);
.check 2
.endif

#-------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/7fc9fa3faf issue 2
#
# An external-content FTS5 table whose content table is replaced by a view
# that reads the same FTS5 table.  The lookup statement that DELETE uses
# was prepared again when it next ran, and the new version reached the
# FTS5 table recursively and finalized the lookup statement while it was
# still running.  The new version is now rejected, as a recursively
# defined content table.
#
.if capable('fts5')
.open :memory:
.mode list
.dbconfig defensive on
.dbconfig trusted_schema off
CREATE TABLE src(id INTEGER PRIMARY KEY, a TEXT);
INSERT INTO src VALUES(1, 'hello'), (2, 'world');
CREATE VIRTUAL TABLE ft USING fts5(a, content='src', content_rowid='id');
INSERT INTO ft(ft) VALUES('rebuild');
DELETE FROM ft WHERE rowid=999;
CREATE TABLE r(id INT);
INSERT INTO r VALUES(1), (2);
DROP TABLE src;
CREATE VIEW src AS
  SELECT id, CASE WHEN id=1 THEN
      (SELECT a.a || (SELECT b.a FROM ft b WHERE b.rowid=2)
         FROM ft a WHERE a.rowid=2)
    ELSE 'world' END AS a
  FROM r;
.testcase 1300
DELETE FROM ft WHERE ft MATCH 'hello';
.check -glob "*rror near line *: SQL logic error*"
.testcase 1310
DROP VIEW src;
CREATE TABLE src(id INTEGER PRIMARY KEY, a TEXT);
INSERT INTO src VALUES(1, 'hello'), (2, 'world');
INSERT INTO ft(ft, rank) VALUES('integrity-check', 1);
SELECT rowid FROM ft WHERE ft MATCH 'hello OR world';
.check '1 2'
.endif

#-------------------------------------------------------------------------
# Bug 2026-12-01 sqlite.org/bugs/forumpost/7fc9fa3faf issue 6
#
# An fts5vocab cursor shares the FTS5 structure object.  Inserts made by a
# trigger during the scan cause crisis merges that add a new level.  When
# copying the shared structure before that change, an empty level was
# taken as an out-of-memory error, so the shared structure was changed and
# freed while the vocab cursor still used it.
#
.if capable('fts5')
.open :memory:
.mode list
CREATE VIRTUAL TABLE ft USING fts5(a, prefix='2');
INSERT INTO ft(ft, rank) VALUES('pgsz', 32);
INSERT INTO ft(ft, rank) VALUES('crisismerge', 2);
INSERT INTO ft(ft, rank) VALUES('hashsize', 128);
INSERT INTO ft(rowid, a) VALUES(91, 'dependent element historic '
                                 || 'controllable controlling waterfall');
INSERT INTO ft(rowid, a) VALUES(512, 'alpha beta');
INSERT INTO ft(rowid, a) VALUES(1, 'alpha delta');
INSERT INTO ft(rowid, a) VALUES(3, 'alpha zeta');
INSERT INTO ft(a) VALUES('00_dup aa bb');
INSERT INTO ft(a) VALUES('00_dup bb cc');
INSERT INTO ft(a) VALUES('00_dup cc dd');
CREATE VIRTUAL TABLE temp.vc USING fts5vocab('main', 'ft', 'col');
CREATE TEMP TABLE log(t TEXT);
CREATE TEMP TRIGGER tr AFTER INSERT ON log BEGIN
  INSERT INTO ft(a) VALUES('00_mut zz');
END;
.testcase 1400
INSERT INTO log SELECT term FROM temp.vc LIMIT 4;
SELECT group_concat(t, ' ') FROM log;
.check '00 aa alpha bb'
.testcase 1410
INSERT INTO ft(ft, rank) VALUES('integrity-check', 1);
SELECT count(*) FROM ft WHERE ft MATCH 'zz';
.check 4
.endif

#-------------------------------------------------------------------------
# Values larger than 4000 bytes read from overflow pages are cached for
# reuse within the same row.  A nested statement run by an SQL function
# could change the row without invalidating that cache, leaving the row
# at the same file offset.  The stale buffer was then used with the
# length of the new value, which read past the end of the buffer.
#
.open :memory:
.mode list
.testcase 1500
PRAGMA page_size=4096;
CREATE TABLE t1(id INTEGER PRIMARY KEY, v BLOB);
INSERT INTO t1 VALUES(1, unhex(replace(hex(zeroblob(10000)),'00','41')));
.check
.testcase 1501
SELECT hex(substr(v,9990,8)),
       tryeval('UPDATE t1 SET v=unhex(replace(hex(zeroblob(14092)),'
               || '''00'',''42'')) WHERE id=1'),
       length(v), hex(substr(v,14080,12))
  FROM t1 WHERE id=1;
.check '4141414141414141||14092|424242424242424242424242'

# Same as above, but the new value has the same length as the old.
#
.testcase 1510
UPDATE t1 SET v=unhex(replace(hex(zeroblob(10000)),'00','41'));
SELECT hex(substr(v,1,4)),
       tryeval('UPDATE t1 SET v=unhex(replace(hex(zeroblob(10000)),'
               || '''00'',''42'')) WHERE id=1'),
       hex(substr(v,1,4))
  FROM t1 WHERE id=1;
.check '41414141||42424242'

# The nested statement deletes the current row and moves the next row
# into its place.  The aggregate keeps the outer statement from returning
# a row, and the cursor is moved by OP_Next without the column being
# read in between.
#
.testcase 1520
DELETE FROM t1;
INSERT INTO t1 VALUES(1, unhex(replace(hex(zeroblob(10000)),'00','41')));
INSERT INTO t1 VALUES(2, x'00');
SELECT group_concat(
         id || ':' || length(v) || ':' || hex(substr(v,9997,4))
         || ifnull(hex(substr(v,14080,12)),'')
         || iif(id=1, ifnull(tryeval('DELETE FROM t1 WHERE id=1'),'')
             || ifnull(tryeval('UPDATE t1 SET v=unhex(replace(hex('
                  || 'zeroblob(14092)),''00'',''42'')) WHERE id=2'),''), ''),
         ' ')
  FROM t1;
.check '1:10000:41414141 2:14092:42424242424242424242424242424242'

#-------------------------------------------------------------------------
# Bug 2026-12-01T18:19:10Z sqlite.org/bugs/info/e78bb475afbee246
#
# The xBestIndex method of bytecode() and tables_used() passed every
# stmt=? constraint to xFilter as the same argument, which caused an
# "xBestIndex malfunction" error when the WHERE clause had more than one.
# Also, the hidden stmt column always read as NULL, so a stmt=? constraint
# left for SQLite to check never matched.
#
.if capable('bytecode')
.open :memory:
.mode list
.testcase 1600
SELECT count(*)=(SELECT count(*) FROM bytecode('SELECT 1'))
              + (SELECT count(*) FROM bytecode('SELECT 2,3'))
  FROM bytecode WHERE stmt='SELECT 1' OR stmt='SELECT 2,3';
.check 1
.testcase 1610
SELECT count(*)=(SELECT count(*) FROM bytecode('SELECT 1'))
  FROM bytecode WHERE stmt='SELECT 1' AND stmt='SELECT 1';
.check 1
.testcase 1620
SELECT count(*) FROM bytecode WHERE stmt='SELECT 1' AND stmt='SELECT 2,3';
.check 0
.testcase 1630
SELECT DISTINCT stmt FROM bytecode('SELECT 1');
.check 'SELECT 1'
.testcase 1640
SELECT name, stmt FROM tables_used
 WHERE stmt='SELECT * FROM sqlite_schema'
   AND stmt='SELECT * FROM sqlite_schema';
.check 'sqlite_master|SELECT * FROM sqlite_schema'
.testcase 1650
SELECT count(*) FROM tables_used
 WHERE stmt='SELECT * FROM sqlite_schema' OR stmt='SELECT 1';
.check 1
.endif

#-------------------------------------------------------------------------
# The xBestIndex method of bytecode() checked for "subprog IS NULL" on
# the ncycle column instead of the subprog column.  Results were still
# correct, but "subprog IS NULL" did not skip the trigger subprograms.
#
.if capable('bytecode')
.open :memory:
.mode list
CREATE TABLE t1(a);
CREATE TABLE t2(b);
CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN INSERT INTO t2 VALUES(new.a); END;
.testcase 1700
EXPLAIN QUERY PLAN
SELECT * FROM bytecode('INSERT INTO t1 VALUES(1)') WHERE subprog IS NULL;
.check -glob '*SCAN bytecode VIRTUAL TABLE INDEX 1:*'
.testcase 1710
EXPLAIN QUERY PLAN
SELECT * FROM bytecode('INSERT INTO t1 VALUES(1)') WHERE ncycle IS NULL;
.check -glob '*SCAN bytecode VIRTUAL TABLE INDEX 0:*'
.testcase 1720
SELECT (SELECT count(*) FROM bytecode('INSERT INTO t1 VALUES(1)')
         WHERE subprog IS NULL)
     + (SELECT count(*) FROM bytecode('INSERT INTO t1 VALUES(1)')
         WHERE subprog IS NOT NULL)
     = (SELECT count(*) FROM bytecode('INSERT INTO t1 VALUES(1)')),
       (SELECT count(*) FROM bytecode('INSERT INTO t1 VALUES(1)')
         WHERE subprog IS NOT NULL)>0;
.check '1|1'
.testcase 1730
EXPLAIN QUERY PLAN
SELECT * FROM tables_used('INSERT INTO t1 VALUES(1)') WHERE subprog IS NULL;
.check -glob '*SCAN tables_used VIRTUAL TABLE INDEX 1:*'
.testcase 1740
SELECT name FROM tables_used('INSERT INTO t1 VALUES(1)')
 WHERE subprog IS NULL;
.check t1
.endif

#-------------------------------------------------------------------------
# Bug 2026-12-02T08:19:37Z sqlite.org/bugs/info/b916605d72e78bb0
#
# Two calls to the same aggregate shared one accumulator, even when only
# one of them was the argument to a function that uses subtypes.  If the
# other came first, its argument was read from an index on expressions,
# and so the shared result had no subtype.
#
.if capable('json')
.open :memory:
.mode list --colsep ' '
CREATE TABLE t1(k);
INSERT INTO t1 VALUES('[]');
CREATE INDEX t1x ON t1(json(k));
.testcase 1800
SELECT min(json(k)), json_array(min(json(k))) FROM t1;
.check [] [[]]
.testcase 1810
SELECT json_array(min(json(k))), min(json(k)) FROM t1;
.check [[]] []
.testcase 1820
SELECT max(json(k)), json_array(max(json(k))) FROM t1;
.check [] [[]]
.testcase 1830
SELECT min(json(k)), json_array(min(json(k))) FROM t1 GROUP BY json(k);
.check [] [[]]
.testcase 1840
SELECT json_array(min(json(k))), json_array(min(json(k))) FROM t1;
.check [[]] [[]]
.testcase 1850
SELECT min(json(k)), min(json(k)) FROM t1;
.check [] []
.endif

#-------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/3dee63f643
#
# A row-value CASE base expression or BETWEEN left operand that is a
# scalar subquery picked up the COLLATE of the subquery result
# expression, whereas the equivalent direct comparisons do not.
#
.open :memory:
.mode list
.testcase 1900
SELECT ((SELECT 'ABC' COLLATE nocase, 1)=('abc',1)),
       CASE (SELECT 'ABC' COLLATE nocase, 1) WHEN ('abc',1) THEN 1 ELSE 0 END;
.check '0|0'
.testcase 1910
SELECT ((SELECT 'ABC' COLLATE nocase, 1)>=('abc',1))
   AND ((SELECT 'ABC' COLLATE nocase, 1)<=('abc',1)),
       ((SELECT 'ABC' COLLATE nocase, 1) BETWEEN ('abc',1) AND ('abc',1));
.check '0|0'

#-----------------------------------------------------------------------------
# Bug sqlite.org/bugs/forumpost/14c6257d09
#
# An ON CONFLICT target with more than 64 terms, one of which (beyond
# the 64th) matches no column of the UNIQUE index, was accepted as
# matching that index.
#
.open :memory:
.mode list
CREATE TABLE ut65(c0, c1, v);
CREATE UNIQUE INDEX ui65 ON ut65(
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0
);
INSERT INTO ut65 VALUES(1,1,0);
.testcase 2000
INSERT INTO ut65 VALUES(1,2,5) ON CONFLICT(
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c0,c0,c0,c0,c0,c0,c0,c0,
  c1
) DO UPDATE SET v=99;
.check --glob '*ON CONFLICT clause does not match any PRIMARY KEY*'
.testcase 2010
SELECT c0, c1, v FROM ut65;
.check '1|1|0'

#-----------------------------------------------------------------------------
# Enhancement request from Mozilla.  concat(), concat_ws(), and the JSON
# text functions check SQLITE_LIMIT_LENGTH before allocating memory,
# rather than only when the result is returned.
#
.open :memory:
.limit length 1000
.testcase 2100
SELECT length(concat(printf('%.500c','x'), printf('%.500c','y')));
.check 1000
.testcase 2110
SELECT length(concat(printf('%.500c','x'), printf('%.501c','y')));
.check --glob '*string or blob too big*'
.testcase 2120
SELECT length(concat_ws(',', printf('%.499c','x'), printf('%.500c','y')));
.check 1000
.testcase 2130
SELECT length(concat_ws(',', printf('%.500c','x'), printf('%.500c','y')));
.check --glob '*string or blob too big*'

# Separators are counted only between NOT NULL arguments.
#
.testcase 2140
SELECT length(concat_ws(printf('%.300c','-'), NULL, NULL, NULL,
                        printf('%.900c','x')));
.check 900
.testcase 2150
SELECT concat_ws(',', NULL, NULL)='';
.check 1

# JSON text results.  A JSONB result can be smaller than the text from
# which it is built, so it is not checked early.
#
.testcase 2160
WITH c(n) AS (VALUES(1) UNION ALL SELECT n+1 FROM c WHERE n<499)
SELECT length(json_group_array(n%10)) FROM c;
.check 999
.testcase 2170
WITH c(n) AS (VALUES(1) UNION ALL SELECT n+1 FROM c WHERE n<500)
SELECT length(json_group_array(n%10)) FROM c;
.check --glob '*string or blob too big*'
.testcase 2180
WITH c(n) AS (VALUES(1) UNION ALL SELECT n+1 FROM c WHERE n<300)
SELECT length(jsonb_group_array('a')) FROM c;
.check 603
.testcase 2190
SELECT length(json_array(printf('%.996c','x')));
.check 1000
.testcase 2200
SELECT length(json_array(printf('%.997c','x')));
.check --glob '*string or blob too big*'

#-----------------------------------------------------------------------------
# Bug 2026-12-03T09:18:13Z sqlite.org/bugs/info/3056ffee7f0828f6
# VACUUM temp INTO writes a copy of the TEMP schema, rather than silently
# doing nothing.  This works even if the TEMP schema has not been used.
#
.open --new misc005-vac1.db
.open --new misc005-vac2.db
.open :memory:
.mode list --colsep ,
.testcase 2300
VACUUM temp INTO 'misc005-vac1.db';
ATTACH 'misc005-vac1.db' AS v1;
SELECT count(*) FROM v1.sqlite_schema;
.check 0
.testcase 2310
DETACH v1;
CREATE TEMP TABLE t(a UNIQUE, b);
INSERT INTO t VALUES(1,'x'),(2,'y');
VACUUM temp INTO 'misc005-vac2.db';
ATTACH 'misc005-vac2.db' AS v2;
SELECT a, b FROM v2.t ORDER BY a;
SELECT name FROM v2.sqlite_schema ORDER BY name;
PRAGMA v2.integrity_check;
.check 1,x 2,y sqlite_autoindex_t_1 t ok
.testcase 2320
DETACH v2;
VACUUM temp INTO 'misc005-vac2.db';
.check --glob *output file already exists*
.testcase 2330
VACUUM temp;
SELECT count(*) FROM t;
.check 2

#-----------------------------------------------------------------------------
# Bug 2026-12-03T13:02:18Z sqlite.org/bugs/info/948783f38e257e50
# A REAL constraint on the "value" column of generate_series() that is
# exactly -2**63 or 2**63 is handled correctly.  2**63 is the value of
# CAST(9223372036854775807 AS REAL), and is larger than any integer.
#
.if capable('generate_series')
.open :memory:
.testcase 2400
SELECT group_concat(value) FROM generate_series(-9223372036854775808,
  -9223372036854775806) WHERE value > CAST(-9223372036854775808 AS REAL);
.check -9223372036854775807,-9223372036854775806
.testcase 2410
SELECT group_concat(value) FROM generate_series(-9223372036854775808,
  -9223372036854775806) WHERE value <= CAST(-9223372036854775808 AS REAL);
.check -9223372036854775808
.testcase 2420
SELECT count(*) FROM generate_series(-9223372036854775808,
  -9223372036854775806) WHERE value < CAST(-9223372036854775808 AS REAL);
.check 0
.testcase 2430
SELECT count(*) FROM generate_series(9223372036854775805,
  9223372036854775807) WHERE value >= CAST(9223372036854775807 AS REAL);
.check 0
.testcase 2440
SELECT count(*) FROM generate_series(9223372036854775805,
  9223372036854775807) WHERE value = CAST(9223372036854775807 AS REAL);
.check 0
.testcase 2450
SELECT count(*) FROM generate_series(9223372036854775805,
  9223372036854775807) WHERE value < CAST(9223372036854775807 AS REAL);
.check 3
.endif  /* capable('generate_series') */

#-----------------------------------------------------------------------------
# Bug 2026-12-03T13:10:54Z sqlite.org/bugs/info/4b7acf33e0a0e1f3
# The DISTINCT on a SELECT statement that is a trigger step is not
# ignored if the SELECT has a LIMIT, since the DISTINCT then determines
# which rows are computed.
#
.open :memory:
.testcase 2500
CREATE TABLE src(x);
INSERT INTO src VALUES(1),(1),(2);
CREATE TABLE fire(y);
CREATE TRIGGER tr1 AFTER INSERT ON fire WHEN new.y=1 BEGIN
  SELECT DISTINCT CASE WHEN x=2 THEN RAISE(ABORT,'distinct_offset') ELSE x END
    FROM src LIMIT 1 OFFSET 1;
END;
CREATE TRIGGER tr2 AFTER INSERT ON fire WHEN new.y=2 BEGIN
  SELECT DISTINCT CASE WHEN x=2 THEN RAISE(ABORT,'distinct_limit') ELSE x END
    FROM src LIMIT 2;
END;
CREATE TRIGGER tr3 AFTER INSERT ON fire WHEN new.y=3 BEGIN
  SELECT DISTINCT CASE WHEN x=2 THEN RAISE(ABORT,'distinct_limit1') ELSE x END
    FROM src LIMIT 1;
END;
CREATE TRIGGER tr4 AFTER INSERT ON fire WHEN new.y=4 BEGIN
  SELECT DISTINCT CASE WHEN x=2 THEN RAISE(ABORT,'distinct_nolimit') ELSE x END
    FROM src;
END;
.check
.testcase 2505
INSERT INTO fire VALUES(1);
.check --glob *distinct_offset*
.testcase 2510
INSERT INTO fire VALUES(2);
.check --glob *distinct_limit*
.testcase 2520
INSERT INTO fire VALUES(3);
SELECT y FROM fire;
.check 3
.testcase 2530
INSERT INTO fire VALUES(4);
.check --glob *distinct_nolimit*

#-----------------------------------------------------------------------------
# Bug 2026-12-03T13:22:51Z sqlite.org/bugs/info/66e8a413a06d03b6
# The dbstat virtual table only uses a schema=? constraint if its
# collation is BINARY or NOCASE, since schema names are matched without
# regard to case.  Other constraints are evaluated by SQLite.
#
.if capable('dbstat')
.open :memory:
CREATE TABLE t(x);
CREATE TEMP TABLE tt(y);
.testcase 2600
SELECT count(*) FROM dbstat WHERE schema='main ' COLLATE RTRIM;
SELECT count(*) FROM dbstat WHERE (schema||'')='main ' COLLATE RTRIM;
.check 2 2
.testcase 2610
SELECT count(*) FROM dbstat WHERE schema='TEMP' COLLATE NOCASE;
SELECT count(*) FROM dbstat('temp');
.check 2 2
.endif /* capable('dbstat') */

# The sqlite_dbpage virtual table has the same rule for schema=?.
#
.if capable('sqlite_dbpage')
.open :memory:
CREATE TABLE t(x);
CREATE TEMP TABLE tt(y);
.testcase 2620
SELECT count(*) FROM sqlite_dbpage WHERE schema='main ' COLLATE RTRIM;
SELECT count(*) FROM sqlite_dbpage WHERE (schema||'')='main ' COLLATE RTRIM;
.check 2 2
.testcase 2630
SELECT count(*) FROM sqlite_dbpage WHERE schema='TEMP' COLLATE NOCASE;
SELECT count(*) FROM sqlite_dbpage('temp');
.check 2 2
.endif /* capable('sqlite_dbpage') */

#-----------------------------------------------------------------------------
# Bug 2026-12-04T11:37:47Z sqlite.org/bugs/info/9dd692b3a9622ccd
# A self-referential tryeval() must not overflow the stack.  Nesting
# is limited to 10 levels.
#
.open :memory:
CREATE TABLE t1(x);
INSERT INTO t1 VALUES('SELECT tryeval(x) FROM t1');
.testcase 2700
SELECT quote(tryeval(x)) FROM t1;
.check NULL

# Row n runs row n+1, so row 1 nests one tryeval() per row.
#
.open :memory:
CREATE TABLE t2(n INTEGER PRIMARY KEY, x TEXT);
WITH RECURSIVE c(value) AS (SELECT 1 UNION ALL SELECT value+1 FROM c WHERE value<11)
INSERT INTO t2 SELECT value,
  format('SELECT tryeval(''FAIL'',x) FROM t2 WHERE n=%d', value+1)
  FROM c;
UPDATE t2 SET x='SELECT ''bottom''' WHERE n=10;
.testcase 2710
SELECT tryeval('FAIL',x) FROM t2 WHERE n=1;
.check bottom
UPDATE t2 SET x='SELECT tryeval(''FAIL'',x) FROM t2 WHERE n=11' WHERE n=10;
UPDATE t2 SET x='SELECT ''bottom''' WHERE n=11;
.testcase 2720
SELECT tryeval('FAIL',x) FROM t2 WHERE n=1;
.check -glob "*rror near line *: tryeval() nested too deep*"

#-----------------------------------------------------------------------------
# Bug 2026-12-04 sqlite.org/bugs/forumpost/c818462d7e
#
# SEGV in sha1_query() when sqlite3_column_blob() fails with OOM while
# expanding a zeroblob.  sqlite3_column_bytes() reports the full size
# but sqlite3_column_blob() returns NULL, which is then passed to
# hash_step().
#
.if NOT capable('DEFAULT_MEMSTATUS=0')
.open :memory:
PRAGMA hard_heap_limit=2000000;
.testcase 2800
SELECT sha1_query('SELECT zeroblob(10000000+(random()&0))');
.check -glob "*out of memory*"
PRAGMA hard_heap_limit=0;
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-04T11:39:20Z sqlite.org/bugs/info/c48194f691500c13
# The json_parse() debugging function stops descending into JSONB that is
# nested more than 1000 levels deep, rather than overflowing the stack.
# The dump of such input is too large, so json_parse() returns NULL.
#
.if capable('json_parse')
.open :memory:
.testcase 2900
SELECT typeof(json_parse(unhex('EB000186A0'
  || replace(hex(zeroblob(99999)),'00','1B') || '0B')));
.check null
.testcase 2910
SELECT json_parse(jsonb('[[[1]]]')) LIKE '%ERROR%';
.check 0
.endif /* capable('json_parse') */

#-----------------------------------------------------------------------------
# Bug 2026-12-04T11:39:08Z sqlite.org/bugs/info/05a52a4a1bca77a3
# A chain of generated columns, each computed from the one before, is
# limited to SQLITE_LIMIT_EXPR_DEPTH levels to avoid a stack overflow.
# Each column counts as one level plus the height of its expression, so
# each column below counts as 3 levels.
#
.if NOT capable('MAX_EXPR_DEPTH=0')
.open :memory:
CREATE TABLE t1(c0 INT,
  g1 AS (c0+1), g2 AS (g1+1), g3 AS (g2+1), g4 AS (g3+1), g5 AS (g4+1));
INSERT INTO t1(c0) VALUES(0);
CREATE TABLE t2(c0 INT,
  g5 AS (g4+1) STORED, g4 AS (g3+1), g3 AS (g2+1), g2 AS (g1+1), g1 AS (c0+1));
.limit expr_depth 15
.testcase 3000
SELECT g5 FROM t1;
.check 5
.testcase 3010
INSERT INTO t2(c0) VALUES(0) RETURNING g5;
.check 5
.limit expr_depth 14
.testcase 3020
SELECT g5 FROM t1;
.check -glob "*rror near line *: generated columns nested too deep*"
.testcase 3030
SELECT g4 FROM t1;
.check 4
# INSERT computes generated columns without recursion, so it still works.
.testcase 3040
INSERT INTO t2(c0) VALUES(1) RETURNING g5;
.check 6
.limit expr_depth 1000
.endif /* NOT capable('MAX_EXPR_DEPTH=0') */

#-----------------------------------------------------------------------------
# Bug c911be48b5 https://sqlite.org/bugs/forumpost/c911be48b5
#
# A short chain of generated columns with deep expressions also counts
# against SQLITE_LIMIT_EXPR_DEPTH.  Each column below has an expression
# of height 5, and so counts as 6 levels.
#
.if NOT capable('MAX_EXPR_DEPTH=0')
.open :memory:
CREATE TABLE t1(c0 INT,
  g1 AS (abs(abs(abs(abs(c0))))),
  g2 AS (abs(abs(abs(abs(g1))))));
INSERT INTO t1(c0) VALUES(-7);
.limit expr_depth 12
.testcase 3100
SELECT g2 FROM t1;
.check 7
.limit expr_depth 11
.testcase 3110
SELECT g2 FROM t1;
.check -glob "*rror near line *: generated columns nested too deep*"
.testcase 3120
SELECT g1 FROM t1;
.check 7
.limit expr_depth 1000
.endif /* NOT capable('MAX_EXPR_DEPTH=0') */

#-------------------------------------------------------------------------
# Bug 2026-12-04T20:59:01Z sqlite.org/bugs/info/d9786bfa08ab7449
#
# A result-set alias used as the argument of a function that uses
# subtypes lost its subtype when the aliased expression was read from
# an index on expressions.
#
.if capable('json')
.open :memory:
.mode list --colsep ' '
CREATE TABLE t1(k TEXT);
INSERT INTO t1 VALUES('[]');
CREATE INDEX t1x ON t1(json(k));
.testcase 3100
SELECT min(json(k)) AS x FROM t1 HAVING json_array(x)='[[]]';
.check []
.testcase 3110
SELECT min(json(k)) AS x FROM t1 HAVING json_array(x)='["[]"]';
.check ''
.testcase 3120
SELECT min(json(k)) AS x FROM t1 HAVING subtype(x)=74;
.check []
.testcase 3130
SELECT json(k) AS x FROM t1 WHERE subtype(x)=74;
.check []
.testcase 3140
SELECT CASE WHEN k<>'' THEN json(k) END AS x FROM t1 WHERE subtype(x)=74;
.check []
# A scalar subquery never passes a subtype, with or without the index.
.testcase 3150
SELECT (SELECT json(k)) AS x FROM t1 WHERE subtype(x)=74;
.check ''
.endif

#-------------------------------------------------------------------------
# Bug 2026-12-04T21:23:33Z sqlite.org/bugs/info/f5c54243c8bef87b
#
# A column of a vector sub-select, like a scalar sub-select, has no
# collating sequence.  The query planner used the COLLATE of the
# sub-select result expression when matching an index to a vector
# range comparison, and IN used it when the sub-select was on the left.
#
.open :memory:
.mode list
CREATE TABLE t1(id INT, a TEXT, b INT);
INSERT INTO t1 VALUES(1,'Z',1),(2,'abc',1),(3,'ABC',1),(4,'a',1);
CREATE INDEX t1ab ON t1(a COLLATE nocase, b);
.testcase 3200
SELECT group_concat(id ORDER BY id) FROM t1
 WHERE (a,b) <= (SELECT 'abc' COLLATE nocase, 1);
.check 1,2,3,4
.testcase 3210
SELECT group_concat(id ORDER BY id) FROM t1
 WHERE (SELECT 'abc' COLLATE nocase, 1) BETWEEN (a,b) AND ('zzz',99);
.check 1,2,3,4
.testcase 3220
SELECT group_concat(id ORDER BY id) FROM t1
 WHERE (a,b) >= (SELECT 'abc' COLLATE nocase, 1);
.check 2
.testcase 3230
SELECT (SELECT 'ABC' COLLATE nocase, 1) IN (SELECT 'abc', 1),
       (SELECT 'ABC' COLLATE nocase, 1) NOT IN (SELECT 'abc', 1),
       ((SELECT 'ABC' COLLATE nocase), 1) IN (SELECT 'abc', 1);
.check 0|1|0
CREATE TABLE t2(a TEXT COLLATE nocase, b INT);
INSERT INTO t2 VALUES('ABC',1);
CREATE TABLE t3(a TEXT, b INT);
INSERT INTO t3 VALUES('abc',1);
.testcase 3240
SELECT (SELECT a, b FROM t2) IN (SELECT a, b FROM t3),
       (SELECT a, b FROM t2) = (SELECT a, b FROM t3);
.check 0|0
CREATE INDEX t3ab ON t3(a COLLATE nocase, b);
.testcase 3250
SELECT (SELECT a, b FROM t2) IN (SELECT a, b FROM t3);
.check 0

#-------------------------------------------------------------------------
# Bug 2026-12-04T23:21:39Z sqlite.org/bugs/forumpost/f04a05cab1
#
# The affinity of the left operand of IN is applied to every value in
# the list on the right, even a column.  So a HAVING or outer WHERE term
# that compares a TEXT value against a GROUP BY or PARTITION BY column
# using IN cannot be pushed down, since 1 and 1.0 are in the same group
# but become '1' and '1.0'.
#
.open :memory:
.mode list
CREATE TABLE t1(a, b);
INSERT INTO t1 VALUES(1,10),(1.0,20);
.testcase 3300
SELECT a, sum(b) FROM t1 GROUP BY a HAVING CAST('1' AS TEXT) IN (a);
.check 1|30
.testcase 3310
SELECT count(*), max(s)
  FROM (SELECT a, sum(b) OVER (PARTITION BY a) AS s FROM t1)
 WHERE CAST('1' AS TEXT) IN (a, 'z');
.check 1|30
.testcase 3320
SELECT a, sum(b) FROM t1 GROUP BY a HAVING a IN (CAST('1' AS TEXT), 2);
.check
.testcase 3330
SELECT a, sum(b) FROM t1 GROUP BY a
HAVING CAST('1' AS TEXT) BETWEEN a AND a;
.check
CREATE TABLE t2(c TEXT, b);
INSERT INTO t2 VALUES('1',10),('1',20),('x',5);
.testcase 3340
SELECT c, sum(b) FROM t2 GROUP BY c HAVING CAST('1' AS TEXT) IN (c, 'z');
.check 1|30

#-------------------------------------------------------------------------
# Bug 2026-12-05T02:25:22Z sqlite.org/bugs/info/dca57747b9c50f9b
#
# The USING column of a FULL JOIN has the affinity of the left table,
# but a value from the right table might still be a number.  A GROUP BY
# or PARTITION BY term like that, or a subquery column that returns it,
# must be treated as a term that might be a number when deciding whether
# a HAVING or WHERE term can be pushed down.
#
.open :memory:
.mode list
CREATE TABLE t1(a TEXT, x);
CREATE TABLE t2(a, b);
INSERT INTO t2 VALUES(1,10),(1.0,20);
CREATE TABLE t3(a);
INSERT INTO t3 VALUES(1);
.testcase 3400
SELECT a, sum(t2.b) FROM t1 FULL JOIN t2 USING(a) GROUP BY a HAVING a='1';
.check 1|30
.testcase 3410
SELECT a, sum(t2.b) FROM t1 FULL JOIN t2 USING(a) GROUP BY a
HAVING CAST('1' AS TEXT) IN (a);
.check 1|30
.testcase 3420
SELECT a, sum(t2.b) FROM t1 FULL JOIN t2 USING(a) GROUP BY a
HAVING typeof(a)='integer';
.check 1|30
.testcase 3430
SELECT count(*), max(s)
  FROM (SELECT a, sum(t2.b) OVER (PARTITION BY a) AS s
          FROM t1 FULL JOIN t2 USING(a))
 WHERE CAST('1' AS TEXT) IN (a, 'z');
.check 1|30
.testcase 3440
SELECT a, typeof(a)
  FROM (SELECT a FROM (SELECT a FROM t1 FULL JOIN t2 USING(a))
        EXCEPT SELECT a FROM (SELECT a FROM t1 FULL JOIN t3 USING(a)))
 WHERE typeof(a)='real';
.check
.testcase 3450
WITH c AS MATERIALIZED (SELECT a, b FROM t1 FULL JOIN t2 USING(a))
SELECT a, sum(b) FROM c GROUP BY a HAVING a='1';
.check 1|30
.testcase 3460
SELECT a FROM t1 FULL JOIN t2 USING(a) WHERE a='1';
.check 1
CREATE TABLE t4(c TEXT, b);
INSERT INTO t4 VALUES(1,10),(1.0,20);
.testcase 3470
SELECT c, sum(b) FROM t4 GROUP BY c HAVING c='1';
.check 1|10
.testcase 3480
WITH c AS MATERIALIZED (SELECT c, b FROM t4)
SELECT c, sum(b) FROM c GROUP BY c HAVING c='1';
.check 1|10

#-----------------------------------------------------------------------------
# OSS-Fuzz issue 593613973: an assertion fault in jsonAppendString() when
# a JSON text result grows to exactly SQLITE_LIMIT_LENGTH+1 bytes.  The
# result is also reported as "too big" rather than as "malformed JSON".
#
.open :memory:
.limit length 160
.testcase 3500
SELECT length(json_set('{"a":"'||printf('%.150c','x')||'"}','$.b',1));
.check --glob '*string or blob too big*'
.limit length 164
.testcase 3510
SELECT length(json_set('{"a":"'||printf('%.150c','x')||'"}','$.b',1));
.check 164
.limit length 98
.testcase 3520
SELECT length(json_set('{"a":"'||printf('%.90c','x')||'"}','$.b',1));
.check --glob '*string or blob too big*'
.limit length 104
.testcase 3530
SELECT length(json_set('{"a":"'||printf('%.90c','x')||'"}','$.b',1));
.check 104

#-----------------------------------------------------------------------------
# Forum post sqlite.org/bugs/forumpost/3651acbe9a
# A corrupt schema contains an explicit index named the same as an implicit
# autoindex of a later table.  Loading the schema causes a use-after-free
# (or an assertion fault p==pIndex in sqlite3CreateIndex()).  Should be
# reported as a malformed schema instead.
#
.if capable('unsafe')
.open :memory:
.dbconfig defensive off
.testcase 3540
CREATE TABLE t0(x);
CREATE INDEX i0 ON t0(x);
CREATE TABLE comtax(c1 UNIQUE, c2 UNIQUE, c3 UNIQUE, c4 UNIQUE, c5 UNIQUE,
                    c6 UNIQUE, c7 UNIQUE, c8 UNIQUE, c9 UNIQUE, c10 UNIQUE);
PRAGMA writable_schema=ON;
UPDATE sqlite_schema SET name='sqlite_autoindex_comtax_10',
   sql='CREATE INDEX sqlite_autoindex_comtax_10 ON t0(x)' WHERE name='i0';
PRAGMA writable_schema=RESET;
.check
.testcase 3550
SELECT * FROM comtax;
.check --glob '*malformed database schema*'
.endif /* capable('unsafe') */

#-----------------------------------------------------------------------------
# Forum post sqlite.org/bugs/forumpost/e3ca58f316
# In an UPDATE, a correlated scalar subquery in SET on a CTE that is also
# used in a "WHERE ... IN (SELECT ...)" no longer gets an automatic index.
# The materialized CTE is scanned once per updated row.  The equivalent
# SELECT does use an automatic index.
#
.open :memory:
.testcase 3560
CREATE TABLE t(id INTEGER PRIMARY KEY, x INT);
EXPLAIN QUERY PLAN
WITH p(id, v) AS MATERIALIZED (SELECT id, x FROM t)
SELECT (SELECT v FROM p WHERE p.id = t.id) FROM t
WHERE id IN (SELECT id FROM p);
.check -glob '*SEARCH p USING AUTOMATIC COVERING INDEX (id=?)*'
.testcase 3570
EXPLAIN QUERY PLAN
WITH p(id, v) AS MATERIALIZED (SELECT id, x FROM t)
UPDATE t SET x = (SELECT v FROM p WHERE p.id = t.id)
WHERE id IN (SELECT id FROM p);
.check -glob '*SEARCH p USING AUTOMATIC COVERING INDEX (id=?)*'

#-----------------------------------------------------------------------------
# Bug 2026-12-10T14:35:43Z sqlite.org/bugs/info/8536800dde723119
#
# Interrupt a DROP TABLE of an FTS5 table after a shadow table has been
# destroyed but before the schema cookie changes.  Auto-vacuum has moved
# the root page of table "last", but the schema reset that would undo
# that change is deferred while the outer SELECT runs.  A statement
# prepared inside that SELECT must not use the stale root page.
#
.if capable('fts5')
.open :memory:
.mode list
PRAGMA auto_vacuum=INCREMENTAL;
CREATE VIRTUAL TABLE f USING fts5(a);
INSERT INTO f VALUES('one two');
CREATE TABLE last(x);
INSERT INTO last VALUES('last-row');
.testcase 3600
.progress 1 --limit 80 --once --quiet --reset
SELECT quote(tryeval('DROP TABLE f', 'FAIL', 'SELECT x FROM last'));
.check --glob "*'last-row'"
.testcase 3630
.progress 0
SELECT x FROM last;
PRAGMA integrity_check;
.check "last-row\nok"
.endif /* capable('fts5') */

#-----------------------------------------------------------------------------
# Bug 2026-12-10T14:35:43Z sqlite.org/bugs/info/8536800dde723119
#
# Fault 900 lets the first OP_Destroy of DROP TABLE s run even though
# the outer SELECT is reading.  That OP_Destroy moves the root page of
# table "last".  The second OP_Destroy then fails with SQLITE_LOCKED,
# before the schema cookie changes.  The schema reset that would undo
# the root page move is deferred while the outer SELECT runs, so the
# SELECT of "last" must not be compiled against the stale schema.  Its
# SQLITE_SCHEMA error makes the outer SELECT start over, and the second
# DROP fails without moving anything.
#
.if capable('unsafe-testing')
.open :memory:
.mode list
PRAGMA auto_vacuum=FULL;
CREATE TABLE one(y);
INSERT INTO one VALUES(1);
CREATE TABLE a0(x);
CREATE TABLE s(a, b);
CREATE INDEX s_b ON s(b);
INSERT INTO s VALUES('s-row', 1);
DROP TABLE a0;
CREATE TABLE last(x);
INSERT INTO last VALUES('last-row');
.testcase 3640
SELECT name, rootpage FROM sqlite_schema ORDER BY rootpage;
.check "one|3\ns_b|4\ns|5\nlast|6"
.testcase 3650
.testctrl fault_install -id 900 -repeat 1 on
SELECT quote(tryeval('DROP TABLE s', 'FAIL', 'SELECT x FROM last')) FROM one;
.testctrl fault_install off
.check "'last-row'"
.testcase 3660
SELECT x FROM last;
PRAGMA integrity_check;
.check "last-row\nok"
.endif /* capable('unsafe-testing') */

#-----------------------------------------------------------------------------
# Bug 2026-12-14 sqlite.org/bugs/forumpost/0fc476ef81
#
# A named window that inherits from an undefined base window
# ("WINDOW w AS (w9)") is accepted instead of raising "no such window".
#
.open :memory:
.mode list
.testcase 3700
SELECT a, count(*) OVER w FROM (SELECT 1 AS a UNION ALL SELECT 2)
  WINDOW w AS (w9);
.check -glob "*rror near line *: no such window: w9*"
.testcase 3710
SELECT a, count(*) OVER w FROM (SELECT 1 AS a UNION ALL SELECT 2)
  WINDOW w AS (w9 ORDER BY a);
.check -glob "*rror near line *: no such window: w9*"

#-----------------------------------------------------------------------------
# Bug 2026-12-14 sqlite.org/bugs/forumpost/afc4ab67b1
#
# Adding a window function to the result set causes the value returned
# by json_group_array() to lose its JSON subtype, so that json_object()
# embeds it as a quoted string instead of a nested array.
#
.open :memory:
.mode list
.testcase 3800
SELECT json_object('items', json_group_array(1));
.check '{"items":[1]}'
.testcase 3810
SELECT json_object('items', json_group_array(1)), count(*) OVER ();
.check '{"items":[1]}|1'

#-----------------------------------------------------------------------------
# Bug 2026-12-15T09:20:44Z sqlite.org/bugs/info/8f6f03901afb049c
#
# EXPLAIN of a PRAGMA on the TEMP schema fails with "SQL logic error"
# if the TEMP database has not yet been opened.
#
.open :memory:
.mode list
.testcase 3900
EXPLAIN PRAGMA temp.integrity_check;
.check --glob '*Halt*'
.testcase 3910
EXPLAIN PRAGMA temp.page_size;
.check --glob '*Halt*'
.testcase 3920
PRAGMA temp.integrity_check;
.check ok

#-----------------------------------------------------------------------------
# Bug 2026-12-15T07:15:02Z sqlite.org/bugs/info/dfd6518b362f45d6
#
# The USING column of a FULL JOIN might hold a value that does not have
# the affinity of the column.  An IN operator with three or more values
# on the right must still apply the comparison affinity to it.  Also,
# a HAVING term on such a column, reached through a LEFT JOIN, must not
# be moved into the WHERE clause.
#
.open :memory:
.mode list
CREATE TABLE t1(c TEXT);
CREATE TABLE t2(c);
INSERT INTO t2 VALUES(1);
.testcase 4000
SELECT c, count(*) FROM t1 FULL JOIN t2 USING(c) GROUP BY c
HAVING c IN (1, 2, 3);
.check 1|1
.testcase 4010
SELECT c, count(*) FROM t1 FULL JOIN t2 USING(c) GROUP BY c
HAVING c IN ('1', '2', '3');
.check 1|1
.testcase 4020
WITH cte AS MATERIALIZED (SELECT c FROM t1 FULL JOIN t2 USING(c))
SELECT c, count(*) FROM cte GROUP BY c HAVING c IN (1, 2, 3);
.check 1|1
.testcase 4030
SELECT c FROM t1 FULL JOIN t2 USING(c) WHERE c IN ('1', '2', '3');
.check 1
CREATE TABLE t4(c INT);
CREATE TABLE t5(c TEXT);
INSERT INTO t5 VALUES('1');
.testcase 4040
SELECT c, count(*) FROM t4 FULL JOIN t5 USING(c) GROUP BY c
HAVING c IN ('1', '2', '3');
.check 1|1
.testcase 4050
SELECT c FROM t4 FULL JOIN t5 USING(c) WHERE c IN (1, 2, 3);
.check 1
CREATE TABLE t6(c);
CREATE TABLE t7(x);
INSERT INTO t6 VALUES(1),(1.0);
INSERT INTO t7 VALUES(1);
.testcase 4060
WITH cte AS MATERIALIZED (SELECT c FROM t1 FULL JOIN t6 USING(c))
SELECT sub.c, count(*)
  FROM t7 LEFT JOIN (SELECT c COLLATE BINARY AS c FROM cte) AS sub ON 1
 GROUP BY sub.c
HAVING sub.c='1';
.check 1|2
.testcase 4070
WITH cte AS MATERIALIZED (SELECT c FROM t1 FULL JOIN t6 USING(c))
SELECT sub.c, count(*)
  FROM t7 LEFT JOIN (SELECT c AS c FROM cte) AS sub ON 1
 GROUP BY sub.c
HAVING sub.c='1';
.check 1|2

#-----------------------------------------------------------------------------
# Window definitions that refer to each other in a cycle are an error.
# 2026-12-15
#
.open :memory:
.testcase 4100
CREATE TEMP TABLE t1(a);
INSERT INTO t1 VALUES(1),(2);
.check
.testcase 4101
SELECT sum(a) OVER w1 FROM t1 WINDOW w1 AS (w2), w2 AS (w1);
.check -glob "*rror near line *: recursive window chain*"
.testcase 4110
SELECT sum(a) OVER w1 FROM t1 WINDOW w1 AS (w1);
.check -glob "*rror near line *: recursive window chain*"
.testcase 4120
SELECT sum(a) OVER (w1 ORDER BY a) FROM t1
WINDOW w0 AS (), w1 AS (w2), w2 AS (w3), w3 AS (w1);
.check -glob "*rror near line *: recursive window chain*"
.testcase 4130
SELECT sum(a) OVER w1 FROM t1 WINDOW w1 AS (w2), w2 AS (w3), w3 AS ();
.check 3 3

#-----------------------------------------------------------------------------
# Bug 2026-12-26T09:25:41Z sqlite.org/bugs/forumpost/2026-12-26T09:25:41Z
# The ORDER BY on a SELECT statement that is a trigger step is not
# ignored if the SELECT has a LIMIT, since the ORDER BY then determines
# which rows are computed.
#
.open :memory:
.testcase 4200
CREATE TABLE state(at INTEGER, status TEXT);
INSERT INTO state VALUES(1,'open'),(2,'closed');
CREATE TABLE fire(y);
CREATE TRIGGER tr1 BEFORE INSERT ON fire WHEN new.y=1 BEGIN
  SELECT CASE WHEN status='closed' THEN RAISE(ABORT,'orderby_limit') END
    FROM state ORDER BY at DESC LIMIT 1;
END;
CREATE TRIGGER tr2 BEFORE INSERT ON fire WHEN new.y=2 BEGIN
  SELECT CASE WHEN status='closed' THEN RAISE(ABORT,'orderby_subquery') END
    FROM (SELECT * FROM state ORDER BY at DESC LIMIT 1);
END;
CREATE TRIGGER tr3 BEFORE INSERT ON fire WHEN new.y=3 BEGIN
  WITH c AS (SELECT * FROM state ORDER BY at DESC LIMIT 1)
  SELECT CASE WHEN status='closed' THEN RAISE(ABORT,'orderby_cte') END
    FROM c;
END;
CREATE TRIGGER tr4 BEFORE INSERT ON fire WHEN new.y=4 BEGIN
  SELECT CASE WHEN status='closed' THEN RAISE(ABORT,'orderby_asc') END
    FROM state ORDER BY at LIMIT 1;
END;
CREATE TRIGGER tr5 BEFORE INSERT ON fire WHEN new.y=5 BEGIN
  SELECT CASE WHEN status='closed' THEN RAISE(ABORT,'orderby_offset') END
    FROM state ORDER BY at LIMIT 1 OFFSET 1;
END;
.check
.testcase 4210
INSERT INTO fire VALUES(1);
.check --glob *orderby_limit*
.testcase 4220
INSERT INTO fire VALUES(2);
.check --glob *orderby_subquery*
.testcase 4230
INSERT INTO fire VALUES(3);
.check --glob *orderby_cte*
.testcase 4240
INSERT INTO fire VALUES(4);
SELECT y FROM fire;
.check 4
.testcase 4250
INSERT INTO fire VALUES(5);
.check --glob *orderby_offset*
.testcase 4260
CREATE INDEX state_at ON state(at);
INSERT INTO fire VALUES(1);
.check --glob *orderby_limit*
.testcase 4270
INSERT INTO fire VALUES(4);
SELECT y FROM fire;
.check 4 4

#-----------------------------------------------------------------------------
# Bug 2026-12-28T10:00:27Z sqlite.org/bugs/forumpost/2026-12-28T10:00:27Z
# The multi-index OR optimization must not use a WHERE-clause OR term,
# or an OR term from the ON clause of some other join, on a table that is
# to the left of a RIGHT JOIN.
#
.open :memory:
.testcase 4400
CREATE TABLE u(a INTEGER PRIMARY KEY, b);
INSERT INTO u VALUES(1,1);
SELECT y.b FROM u x JOIN u y ON y.a=x.a RIGHT JOIN u z
 WHERE unlikely(y.b=2) OR unlikely(y.b IS NULL)
 ORDER BY y.b;
.check
.testcase 4410
INSERT INTO u VALUES(2,5);
SELECT y.b FROM u x JOIN u y ON y.a=x.a RIGHT JOIN u z ON z.b=y.b
 WHERE unlikely(y.b=2) OR unlikely(y.b IS NULL)
 ORDER BY y.b;
.check
.testcase 4420
SELECT y.b FROM u x JOIN u y ON y.a=x.a FULL JOIN u z ON z.b=y.b
 WHERE unlikely(y.b=2) OR unlikely(y.b IS NULL)
 ORDER BY y.b;
.check
.testcase 4430
SELECT y.b FROM u x JOIN u y ON y.a=x.a
  JOIN u w ON unlikely(y.b=2) OR unlikely(y.b IS NULL)
  RIGHT JOIN u z
 ORDER BY y.b;
.check "" ""
.testcase 4440
CREATE TABLE t(a INTEGER PRIMARY KEY, b);
INSERT INTO t VALUES(1,1),(2,1),(3,1);
ANALYZE;
SELECT DISTINCT y.b
  FROM t x JOIN t y ON y.a>x.a RIGHT JOIN t z JOIN t w
 WHERE y.b=2 OR y.b IS 3;
.check
.testcase 4450
CREATE TABLE v(a INTEGER PRIMARY KEY, b);
CREATE INDEX vb ON v(b);
INSERT INTO v VALUES(1,1),(2,5),(3,2),(4,NULL);
SELECT x.a, y.a, z.a FROM v x JOIN v y ON y.b=2 OR y.a=4
  RIGHT JOIN v z ON z.a=y.a
 ORDER BY 3, 1, 2;
.check <<END
||1
||2
1|3|3
2|3|3
3|3|3
4|3|3
1|4|4
2|4|4
3|4|4
4|4|4
END

#-----------------------------------------------------------------------------
# Bug 2026-12-27T18:30:27Z sqlite.org/bugs/forumpost/2026-12-27T18:30:27Z
#
# The USING column of a FULL JOIN has TEXT affinity but holds a REAL.
# An IN operator with three or more values on the right must compare it
# the same way as an IN operator with one or two values.
#
.open :memory:
.mode list
.null NULL
.testcase 4500
CREATE TABLE t1(c TEXT, x);
CREATE TABLE t2(c REAL, y);
INSERT INTO t2 VALUES(1,10);
INSERT INTO t1 VALUES('2',20);
.check
.testcase 4505
SELECT y FROM t1 FULL JOIN t2 USING(c) WHERE c IN (1,2);
.check NULL 10
.testcase 4510
SELECT y FROM t1 FULL JOIN t2 USING(c) WHERE c IN (1,2,3);
.check NULL 10
.testcase 4520
SELECT c FROM (SELECT c FROM t1 FULL JOIN t2 USING(c))
 WHERE c IN (1,2,3) ORDER BY 1;
.check 1.0 2
.testcase 4530
WITH s AS MATERIALIZED (SELECT c FROM t1 FULL JOIN t2 USING(c))
SELECT c FROM s GROUP BY c HAVING c IN (1,2,3) OR count(*)>5 ORDER BY 1;
.check 1.0 2
