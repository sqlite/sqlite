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
.mode -reset test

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

# The --data-only option omits shadow tables, since they are populated by
# the inserts into the virtual table.  Ordinary tables with similar names
# are not omitted.  https://sqlite.org/bugs/forumpost/f378895d03
#
.if NOT capable('fts5')
.exit
.endif
.open :memory:
.testcase 200
CREATE VIRTUAL TABLE ft USING fts5(c);
CREATE TABLE ft_other(x);
INSERT INTO ft VALUES('common one'),('common two');
INSERT INTO ft_other VALUES(3);
.dump --data-only
.check <<END
INSERT INTO ft VALUES('common one');
INSERT INTO ft VALUES('common two');
INSERT INTO ft_other VALUES(3);
END
.testcase 210
.dump --data-only ft
.check <<END
INSERT INTO ft VALUES('common one');
INSERT INTO ft VALUES('common two');
INSERT INTO ft_other VALUES(3);
END

# Without --data-only, the shadow tables are still part of the output.
#
.testcase 220
.dump ft
.check --glob "/* WARNING*INSERT INTO ft_data *INSERT INTO ft_config *"
