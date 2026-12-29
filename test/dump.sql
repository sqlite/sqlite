#!sqlite3
#
# 2026-10-20
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#
#***********************************************************************
#
# Test cases for the .dump CLI command
#
.open :memory:
.mode -reset list

.if NOT capable('fkey') OR NOT capable('vtab')
.testcase setup
.check ''
.exit
.endif

.open :memory:
.testcase 100
CREATE TABLE customer(RowID TEXT, name TEXT);
INSERT INTO customer VALUES('C-1001','Ann');
.dump --preserve-rowids
.check <<END
PRAGMA foreign_keys=OFF;
BEGIN TRANSACTION;
CREATE TABLE customer(RowID TEXT, name TEXT);
INSERT INTO customer(_rowid_,RowID,name) VALUES(1,'C-1001','Ann');
COMMIT;
END

# Bug 001a304074.  A corrupt sqlite_schema can contain CREATE TABLE AS SELECT
# if IF NOT EXISTS hides it when the schema is loaded.  Entry V1 below is an
# example.  It must not be copied into the output, because running the output
# would then run the SELECT.
#
.open --hexdb
| size 1024 pagesize 512 filename h.db
| page 1 offset 0
|      0: 53 51 4c 69 74 65 20 66 6f 72 6d 61 74 20 33 00   SQLite format 3.
|     16: 02 00 01 01 00 40 20 20 00 00 00 03 00 00 00 02   .....@  ........
|     32: 00 00 00 00 00 00 00 00 00 00 00 02 00 00 00 04   ................
|     48: 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00   ................
|     80: 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 03   ................
|     96: 00 2e a1 80 0d 00 00 00 03 01 6c 00 01 dc 01 ad   ..........l.....
|    112: 01 6c 00 00 00 00 00 00 00 00 00 00 00 00 00 00   .l..............
|    352: 00 00 00 00 00 00 00 00 00 00 00 00 3f 03 06 17   ............?...
|    368: 11 11 01 6b 74 61 62 6c 65 56 31 56 31 02 43 52   ...ktableV1V1.CR
|    384: 45 41 54 45 20 54 41 42 4c 45 20 49 46 20 4e 4f   EATE TABLE IF NO
|    400: 54 20 45 58 49 53 54 53 20 76 31 20 41 53 20 53   T EXISTS v1 AS S
|    416: 45 4c 45 43 54 20 39 39 20 41 53 20 78 2d 02 06   ELECT 99 AS x-..
|    432: 15 11 11 08 4b 76 69 65 77 76 31 76 31 43 52 45   ....Kviewv1v1CRE
|    448: 41 54 45 20 56 49 45 57 20 76 31 20 41 53 20 53   ATE VIEW v1 AS S
|    464: 45 4c 45 43 54 20 31 20 41 53 20 61 22 01 06 17   ELECT 1 AS a....
|    480: 11 11 01 31 74 61 62 6c 65 74 31 74 31 02 43 52   ...1tablet1t1.CR
|    496: 45 41 54 45 20 54 41 42 4c 45 20 74 31 28 61 29   EATE TABLE t1(a)
| page 2 offset 512
|      0: 0d 00 00 00 00 02 00 00 00 00 00 00 00 00 00 00   ................
| end h.db

.testcase 200
.dump
.check <<END
PRAGMA foreign_keys=OFF;
BEGIN TRANSACTION;
CREATE TABLE t1(a);
/****** CORRUPT SCHEMA ENTRY OMITTED ******/;
CREATE VIEW v1 AS SELECT 1 AS a;
COMMIT;
END

.testcase 210
.schema
.check --nowhere 'AS SELECT 99'

.testcase 220
.schema --indent
.check --nowhere 'AS SELECT 99'

.testcase 230
.fullschema
.check --nowhere 'AS SELECT 99'

.testcase 240
.dump --unsafe
.check --glob '*CREATE TABLE IF NOT EXISTS v1 AS SELECT 99 AS x;*'
