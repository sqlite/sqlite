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
