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
#-----------------------------------------------------------------------------
# Test cases for btree handling corrupt pages.  Derived from the
# OSS Scanner report bug 14
# 
.mode --reset list

.if NOT capable('vtab')
.testcase setup
.check
.exit
.endif

# defragmentPage(): "iFree+sz>usableSize" is true.
# The only freeblock is at offset 504, inside the payload of row 1, and is
# valid when free space is computed.  The UPDATE overwrites row 1 in place,
# which sets the freeblock size to 256.  The freeblock is too close to
# the end of the page for pageFindSlot() to use, so the INSERT goes to
# the fast path of defragmentPage().
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA auto_vacuum=0;
PRAGMA page_size=512;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(200)),(2,zeroblob(272)),
                            (3,x'00112233');
UPDATE sqlite_dbpage SET data=unhex('0D01F8' || substr(hex(data),7,1002)
  || '00000008' || substr(hex(data),1017)) WHERE pgno=2;
.open cov-20261218.db
.testcase 100
DELETE FROM t WHERE rowid=3;
UPDATE t SET a=unhex(hex(zeroblob(192))||'00000100'||hex(zeroblob(4)))
 WHERE rowid=1;
INSERT INTO t(rowid,a) VALUES(3,zeroblob(16));
.check --glob '*rror near line *: database disk image is malformed*'

# allocateSpace(): "gap>top" with top!=0, so the condition
# "top==0 && usableSize==65536" is false.  The UPDATE sets the next pointer
# of a freeblock inside row 1 to 3.  The first INSERT uses that whole
# freeblock, so the page header now says the freelist starts at offset 3.
# The second INSERT takes its space from that "freeblock", which writes
# 10 over the content-area offset.  The third INSERT then sees top<gap.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA auto_vacuum=0;
PRAGMA page_size=512;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(200)),(2,x'00112233');
UPDATE sqlite_dbpage SET data=unhex('0D0190' || substr(hex(data),7,794)
  || '01B80014' || substr(hex(data),809,72) || '0000003C'
  || substr(hex(data),889)) WHERE pgno=2;
.open cov-20261218.db
.testcase 200
DELETE FROM t WHERE rowid=2;
UPDATE t SET a=unhex(hex(zeroblob(88))||'00030014'||hex(zeroblob(36))
                     ||'0000003C'||hex(zeroblob(68))) WHERE rowid=1;
INSERT INTO t(rowid,a) VALUES(3,zeroblob(16));
INSERT INTO t(rowid,a) VALUES(4,zeroblob(290));
INSERT INTO t(rowid,a) VALUES(5,zeroblob(4));
.check --glob '*rror near line *: database disk image is malformed*'

# allocateSpace(): "top>usableSize" is true.  Same idea as
# the previous case, but the freelist is moved to offset 2 so that the
# second INSERT writes 0x0105 at offset 4.  That makes the content-area
# offset 0x056A, which is past the end of the 1024-byte page.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA auto_vacuum=0;
PRAGMA page_size=1024;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(400)),(2,x'00112233');
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,2) || '0320'
  || substr(hex(data),7,1594) || '00000014' || substr(hex(data),1609))
 WHERE pgno=2;
.open cov-20261218.db
.testcase 300
DELETE FROM t WHERE rowid=2;
UPDATE t SET a=unhex(hex(zeroblob(176))||'00020014'||hex(zeroblob(220)))
 WHERE rowid=1;
INSERT INTO t(rowid,a) VALUES(3,zeroblob(16));
INSERT INTO t(rowid,a) VALUES(4,zeroblob(247));
INSERT INTO t(rowid,a) VALUES(5,zeroblob(4));
.check --glob '*rror near line *: database disk image is malformed*'

# copyNodeContent(): the new "iData>usableSize" test is true.
# Same as the previous case, except that the last INSERT overflows the
# root page and so balance_deeper() copies it to a new child page.
# Without the new test this is a memcpy() of nearly 4 GiB.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA auto_vacuum=0;
PRAGMA page_size=1024;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(400)),(2,x'00112233');
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,2) || '0320'
  || substr(hex(data),7,1594) || '00000014' || substr(hex(data),1609))
 WHERE pgno=2;
.open cov-20261218.db
.testcase 310
DELETE FROM t WHERE rowid=2;
UPDATE t SET a=unhex(hex(zeroblob(176))||'00020014'||hex(zeroblob(220)))
 WHERE rowid=1;
INSERT INTO t(rowid,a) VALUES(3,zeroblob(16));
INSERT INTO t(rowid,a) VALUES(4,zeroblob(247));
INSERT INTO t(rowid,a) VALUES(5,zeroblob(400));
.check --glob '*rror near line *: database disk image is malformed*'

# allocateSpace(): "g2<=gap" is true.  The UPDATE sets the
# next pointer of a freeblock inside row 1 to 12, which is in the unused
# space just after the cell pointer array.  Bytes 12..15 were set up to
# look like a 20-byte freeblock.  The second INSERT is given that slot,
# which is not past the end of the cell pointer array.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA auto_vacuum=0;
PRAGMA page_size=512;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(400)),(2,x'00112233');
UPDATE sqlite_dbpage SET data=unhex('0D00C80002006200006A0062' || '00000014'
  || substr(hex(data),33,368) || '00000014' || substr(hex(data),409))
 WHERE pgno=2;
.open cov-20261218.db
.testcase 400
DELETE FROM t WHERE rowid=2;
UPDATE t SET a=unhex(hex(zeroblob(88))||'000C0014'||hex(zeroblob(308)))
 WHERE rowid=1;
INSERT INTO t(rowid,a) VALUES(3,zeroblob(16));
INSERT INTO t(rowid,a) VALUES(4,zeroblob(16));
.check --glob '*rror near line *: database disk image is malformed*'

# freeSpace(): "iFreeBlk==0" is false, so a freeblock list
# that is not in ascending order is reported.  The UPDATE sets the next
# pointer of the freeblock at offset 400, inside row 2, to 256.  The DELETE
# of row 1, which is past offset 400, then walks the freeblock list.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA auto_vacuum=0;
PRAGMA page_size=512;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,x'00112233'),(2,zeroblob(200)),(3,x'00112233');
UPDATE sqlite_dbpage SET data=unhex('0D0190' || substr(hex(data),7,794)
  || '00000010' || substr(hex(data),809)) WHERE pgno=2;
.open cov-20261218.db
.testcase 500
DELETE FROM t WHERE rowid=3;
UPDATE t SET a=unhex(hex(zeroblob(96))||'01000010'||hex(zeroblob(100)))
 WHERE rowid=2;
DELETE FROM t WHERE rowid=1;
.check --glob '*rror near line *: database disk image is malformed*'

# editPage(): "pData>pPg->aDataEnd" is true, and then
# rebuildPage(): "j>usableSize" is true.  This is the same as the
# top>usableSize case above, but on a non-root leaf, page 3, so the
# overflow is handled by balance_nonroot().  The NEVER() that used to be on
# the editPage() test failed an assert() here.  The page is rebuilt, so
# there is no error.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA page_size=1024;
PRAGMA auto_vacuum=0;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(400)),(2,zeroblob(400)),
                            (3,zeroblob(400));
DELETE FROM t WHERE rowid=3;
INSERT INTO t(rowid,a) VALUES(10,zeroblob(400)),(11,x'00112233');
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,2) || '0320'
  || substr(hex(data),7,1594) || '00000014' || substr(hex(data),1609))
 WHERE pgno=3;
.open cov-20261218.db
.testcase 600
DELETE FROM t WHERE rowid=11;
UPDATE t SET a=unhex(hex(zeroblob(176))||'00020014'||hex(zeroblob(220)))
 WHERE rowid=10;
INSERT INTO t(rowid,a) VALUES(12,zeroblob(16));
INSERT INTO t(rowid,a) VALUES(13,zeroblob(247));
INSERT INTO t(rowid,a) VALUES(11,zeroblob(500));
SELECT count(*) FROM t;
.check 6

# sqlite3BtreeDelete(): "pCell<&pPage->aCellIdx[nCell]" is
# true.  The only cell pointer on page 2 is 8, which points at the cell
# pointer array itself.  That is read as a cell with rowid 8.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA page_size=512;
PRAGMA auto_vacuum=0;
CREATE TABLE t(a);
UPDATE sqlite_dbpage
   SET data=unhex('0D0000000102000000080000'||hex(zeroblob(500)))
 WHERE pgno=2;
.open cov-20261218.db
.testcase 800
DELETE FROM t WHERE rowid=8;
.check --glob '*rror near line *: database disk image is malformed*'

# OSS Scanner report bug 38.
# sqlite3BtreeDelete(): "pCell+nCell>pLeaf->aDataEnd" is true.  Index i
# has root page 3 with leaf children.  The entry for rowid 9 is in a cell
# on page 3, so deleting it moves the last cell of leaf page 4 up to
# page 3.  Change the last cell pointer on page 4 to 4000, where the bytes
# 87 68 read as a payload size of 1000.  The cell then runs about 900
# bytes past the end of the page, and moving it used to read them.
# Reading table u first fills the initial bulk allocation of the page
# cache, so that page 4 gets a buffer of its own and the over-read is
# visible to memory checkers.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA page_size=4096;
PRAGMA auto_vacuum=0;
CREATE TABLE t(a);
CREATE INDEX i ON t(a);
WITH RECURSIVE c(n) AS (SELECT 1 UNION ALL SELECT n+1 FROM c WHERE n<40)
INSERT INTO t SELECT unhex(printf('%04X',n)
                           || replace(hex(zeroblob(250)),'00','8768')) FROM c;
CREATE TABLE u(x);
INSERT INTO u SELECT zeroblob(4000) FROM t;
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,44) || '0FA0'
  || substr(hex(data),49)) WHERE pgno=4;
.open cov-20261218.db
.testcase 900
SELECT count(*) FROM u;
DELETE FROM t WHERE rowid=9;
.check --glob "40\n*rror near line *: database disk image is malformed*"

# OSS Scanner report bug 32.
# insertCellFast() is called with i>pPage->nCell.  Make the right child
# of the root of index ib be page 3, the root of sqlite_autoindex_t_1.  The
# INSERT checks ib for a conflict, which leaves the ib cursor at the end of
# page 3.  The REPLACE then deletes a cell from page 3 using a different
# cursor, so the ib cursor position is stale when the new ib entry is
# inserted.  This used to cause an assertion fault.  The file is already
# corrupt, so further damage to it is acceptable.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA page_size=512;
PRAGMA auto_vacuum=0;
CREATE TABLE t(a UNIQUE ON CONFLICT REPLACE, b, c);
CREATE UNIQUE INDEX ib ON t(b) WHERE c;
WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i+1 FROM n WHERE i<20)
INSERT INTO t SELECT i, printf('%.100c',char(64+i)), 1 FROM n;
INSERT INTO t VALUES(100, NULL, 0);
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,16) || '00000003'
  || substr(hex(data),25)) WHERE pgno=4;
.open cov-20261218.db
.testcase 1000
INSERT INTO t VALUES(100, 'zzz', 1);
SELECT count(*) FROM t;
.check 22

# OSS Scanner report bug 46.
# sqlite3BtreeTransferRow(): the payload needs more overflow pages than the
# database holds.  Row 1 of t claims a payload of 131072 bytes, and its
# only overflow page, page 3, names itself as the next page.  VACUUM used
# to follow that loop for as many pages as the payload size called for.
# With a payload size near 4 GiB, that wrote 4 GiB for one row.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA page_size=512;
PRAGMA auto_vacuum=0;
CREATE TABLE t(a);
INSERT INTO t(rowid,a) VALUES(1,zeroblob(500));
UPDATE sqlite_dbpage SET data=unhex('0D0000000101D10001D1'
  || hex(zeroblob(455)) || '8880000104908004'
  || hex(zeroblob(35)) || '00000003') WHERE pgno=2;
UPDATE sqlite_dbpage SET data=unhex('00000003' || hex(zeroblob(508)))
 WHERE pgno=3;
.open cov-20261218.db
.testcase 1100
VACUUM;
.check --glob '*rror near line *: database disk image is malformed*'

# OSS Scanner report bug 48.
# sqlite3BtreeRowCountEst(): the product of the cell counts along the
# path to the first leaf overflows a 64-bit integer.  Table t is made 12
# levels deep.  Each of the 11 interior pages, 2 through 12, holds 71
# cells, and all 72 of its child pointers name the next page.  The
# estimate used to wrap around to a negative number, which failed an
# assert() in OP_IfSizeBetween.
#
.open --new cov-20261218.db
.dbconfig defensive off
PRAGMA page_size=512;
PRAGMA auto_vacuum=0;
CREATE TABLE t(a);
INSERT INTO t VALUES(1);
INSERT INTO sqlite_dbpage(pgno,data) SELECT 13, data FROM sqlite_dbpage
 WHERE pgno=2;
WITH RECURSIVE
  pg(n) AS (SELECT 2 UNION ALL SELECT n+1 FROM pg WHERE n<12),
  c(i) AS (SELECT 0 UNION ALL SELECT i+1 FROM c WHERE i<70)
INSERT OR REPLACE INTO sqlite_dbpage(pgno,data)
  SELECT n, unhex('0500000047009D00' || printf('%08X',n+1)
    || (SELECT group_concat(printf('%04X',157+5*i),'') FROM c)
    || hex(zeroblob(3))
    || (SELECT group_concat(printf('%08X%02X',n+1,i+1),'') FROM c))
  FROM pg;
UPDATE sqlite_dbpage SET data=unhex(substr(hex(data),1,56) || '0000000D'
  || substr(hex(data),65)) WHERE pgno=1;
.open cov-20261218.db
.testcase 1200
PRAGMA optimize=0x10003;
.check 'ANALYZE "main"."t"'
