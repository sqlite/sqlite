#!sqlite3
#
# 2026-10-08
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
# Test cases for the "shell_complete_sql()" function in the CLI.
#
#   ./sqlite3 test/complete_sql.sql
#
#
.open :memory:
.mode -reset list
.testcase 100
.mode line --limits off
SELECT shell_complete_sql('CREATE TABLE t1(a) /*') AS out;
.check <<END
out: CREATE TABLE t1(a) /**/
END

.testcase 110
SELECT shell_complete_sql('CREATE TABLE t1(a) --') AS out;
.check <<END
out: CREATE TABLE t1(a) --

END

.testcase 120
SELECT shell_complete_sql('CREATE TABLE t1(a CHECK(a<>''/*''))') AS out;
.check <<END
out: CREATE TABLE t1(a CHECK(a<>'/*'))
END

.testcase 130
SELECT shell_complete_sql('CREATE TABLE t1(a) ''one') AS out;
.check <<END
out: CREATE TABLE t1(a) 'one'
END

.testcase 140
SELECT shell_complete_sql('CREATE TABLE t1(a) "one') AS out;
.check <<END
out: CREATE TABLE t1(a) "one"
END

.testcase 150
SELECT shell_complete_sql('CREATE TABLE t1(a) `one') AS out;
.check <<END
out: CREATE TABLE t1(a) `one`
END

.testcase 160
SELECT shell_complete_sql('CREATE TABLE t1(a) [one') AS out;
.check <<END
out: CREATE TABLE t1(a) [one]
END

.testcase 170
SELECT shell_complete_sql('CREATE TRIGGER t1(a) [one') AS out;
.check <<END
out: CREATE TRIGGER t1(a) [one];END
END

.testcase 180
SELECT shell_complete_sql('CREATE TRIGGER t1(a) [one]') AS out;
.check <<END
out: CREATE TRIGGER t1(a) [one];END
END

.testcase 190
SELECT shell_complete_sql('CREATE TRIGGER t1(a) [one];') AS out;
.check <<END
out: CREATE TRIGGER t1(a) [one];END
END

.testcase 200
SELECT shell_complete_sql('CREATE TABLE t1(a);') AS out;
.check <<END
out: CREATE TABLE t1(a);
END

.testcase 210
SELECT shell_complete_sql(' ') AS out;
.check <<END
out:  
END

.testcase 220
SELECT shell_complete_sql(' /* only') AS out;
.check <<END
out:  /* only*/
END

.testcase 300
SELECT shell_complete_sql('SELECT (((''',1) AS out;
.check <<END
out: SELECT ((('')));
END

.testcase 310
SELECT shell_complete_sql('SELECT (((/*',1) AS out;
.check <<END
out: SELECT (((/**/)));
END

.testcase 320
SELECT shell_complete_sql('SELECT (((/*',3) AS out;
.check <<END
out: */)));
END

# Flag 0x08 keeps only the first statement.  The trailing ";" is omitted
# unless the 0x01 flag is also set.
#
.testcase 400
SELECT shell_complete_sql('CREATE TABLE t1(a); DROP TABLE t2',8) AS out;
.check <<END
out: CREATE TABLE t1(a)
END

.testcase 410
SELECT shell_complete_sql('CREATE TABLE t1(a); DROP TABLE t2',9) AS out;
.check <<END
out: CREATE TABLE t1(a);
END

.testcase 420
SELECT shell_complete_sql('CREATE TABLE t1(a DEFAULT '';'', b /* ; */)',8) AS out;
.check <<END
out: CREATE TABLE t1(a DEFAULT ';', b /* ; */)
END

.testcase 430
SELECT shell_complete_sql(
  'CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT 1; SELECT 2; END; DROP TABLE t1',8
) AS out;
.check <<END
out: CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT 1; SELECT 2; END
END

.testcase 440
SELECT shell_complete_sql('CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT 1; SELECT 2; END',9) AS out;
.check <<END
out: CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT 1; SELECT 2; END;
END

.testcase 450
SELECT shell_complete_sql('CREATE TABLE t1(a) -- ; DROP TABLE t2',9) AS out;
.check <<END
out: CREATE TABLE t1(a) -- ; DROP TABLE t2
     ;
END

.testcase 460
SELECT shell_complete_sql('CREATE TABLE t1(a); DROP TABLE t2',10) AS out;
.check <<END
out:
END

# Quotes and brackets inside of a TCL-style variable name are not special.
#
.testcase 470
SELECT shell_complete_sql(
  'CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT $a([); END; SELECT 2; --]',8
) AS out;
.check <<END
out: CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT $a([); END
END

# No line of the result may begin with ".", in case an older CLI that
# splits statements differently reads it back.  Bug 41 of anthropic-20261216.
#
.testcase 480
SELECT replace(shell_complete_sql(
  'CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT $a('') /* '';END;'
  || char(10) || '.print INJECTED' || char(10) || '*/; END; SELECT 2;',8
),char(10),'|') AS out;
.check <<END
out: CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT $a(') /* ';END;| .print INJECTED|*/; END
END
.testcase 490
SELECT replace(shell_format_schema(shell_complete_sql(
  'CREATE TABLE t1(a,' || char(10) || '.b)',8),1),char(10),'|') AS out;
.check <<END
out: CREATE TABLE t1(a,| .b)
END
.testcase 500
SELECT replace(shell_add_schema(
  'create view v1 AS SELECT a' || char(10) || '.b FROM t1',NULL,'v1'
),char(10),'|') AS out;
.check <<END
out: create view v1 AS SELECT a| .b FROM t1;
END

# The --unsafe option to .schema, .fullschema, and .dump turns off the
# insertion of a space before a "." at the start of a line.  It is
# needed when the newline is inside a string literal, as here.
#
.testcase 510
CREATE VIEW v1 AS SELECT 'a
.b' AS x;
.schema v1
.schema --unsafe v1
.check <<END
CREATE VIEW v1 AS SELECT 'a
 .b' AS x;
/* v1(x) */
CREATE VIEW v1 AS SELECT 'a
.b' AS x;
/* v1(x) */
END
.testcase 520
.fullschema --unsafe
.dump --unsafe
.dump
.check <<END
CREATE VIEW v1 AS SELECT 'a
.b' AS x;
/* No STAT tables available */
PRAGMA foreign_keys=OFF;
BEGIN TRANSACTION;
CREATE VIEW v1 AS SELECT 'a
.b' AS x;
COMMIT;
PRAGMA foreign_keys=OFF;
BEGIN TRANSACTION;
CREATE VIEW v1 AS SELECT 'a
 .b' AS x;
COMMIT;
END

# Flag 0x10 omits any statement that SQLite would not store in the
# sqlite_schema table.  Bug 001a304074.
#
CREATE TABLE ok(id INTEGER PRIMARY KEY, x TEXT);
INSERT INTO ok(x) VALUES
  ('CREATE TABLE t1(a)'),
  ('create table t1 (a)'),
  ('CREATE TABLE "a b"(a)'),
  ('CREATE TABLE "a""("(a)'),
  ('CREATE TABLE [a b](a)'),
  ('CREATE TABLE `a``b`(a)'),
  ('CREATE TABLE ''a''''b''(a)'),
  ('CREATE TABLE $t_1 /* ( */ -- AS' || char(10) || '(a AS (1))'),
  ('CREATE TABLE main.t1(a)'),
  ('CREATE TABLE if(a)'),
  ('CREATE TABLE IF NOT EXISTS t1(a)'),
  ('CREATE TABLE IF NOT EXISTS main.t1(a)'),
  ('CREATE TEMP TABLE t1(a)'),
  ('CREATE TEMPORARY TABLE t1(a)'),
  ('CREATE TABLE ' || char(0xfc) || '(a)'),
  ('CREATE VIRTUAL TABLE t1 USING fts5'),
  ('CREATE INDEX i1 ON t1(a)'),
  ('CREATE UNIQUE INDEX i1 ON t1(a)'),
  ('CREATE VIEW v1 AS SELECT 1'),
  ('CREATE TRIGGER r1 AFTER INSERT ON t1 BEGIN SELECT 1; END');
CREATE TABLE bad(id INTEGER PRIMARY KEY, x TEXT);
INSERT INTO bad(x) VALUES
  ('SELECT 1'),
  ('CREATE'),
  ('CREATE TABLE'),
  ('CREATE TABLE t1'),
  ('CREATE TABLE t1 AS SELECT (1)'),
  ('CREATE TABLE main.t1 AS SELECT (1)'),
  ('CREATE TABLE "t1("AS SELECT (1)'),
  ('CREATE TABLE "t""1(" AS SELECT (1)'),
  ('CREATE TABLE [t1(]AS SELECT (1)'),
  ('CREATE TABLE t1/*(*/AS SELECT (1)'),
  ('CREATE TABLE t1--(' || char(10) || 'AS SELECT (1)'),
  ('CREATE TABLE t1 ' || char(0xfeff) || 'AS SELECT (1)'),
  ('CREATE TABLE IF NOT EXISTS t1 AS SELECT (1)'),
  ('create/**/temp/**/table/**/if/**/not/**/exists/**/t1/**/as select(1)'),
  ('CREATE TABLE IF NOT EXISTS main.t1 AS SELECT (1)'),
  ('CREATE TABLE "t1'),
  ('CREATE TABLE t1 /* (a)'),
  ('DROP TABLE t1');
.testcase 510
SELECT id, x FROM ok WHERE shell_complete_sql(x,24)<>x;
SELECT id, x FROM bad
 WHERE shell_complete_sql(x,24) NOT GLOB '/[*]*OMITTED*[*]/';
.check ''

.testcase 520
SELECT shell_complete_sql('SELECT 1; SELECT 2',8) AS out;
.check <<END
out: SELECT 1
END

.testcase 530
SELECT shell_add_schema('CREATE TABLE t1 AS SELECT 1','main','t1') AS out;
.check <<END
out: /****** CORRUPT SCHEMA ENTRY OMITTED ******/
END
