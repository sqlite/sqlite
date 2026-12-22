-- Demonstrates: negative zero survives REAL affinity, so an index on
-- a generated column gives the same answer as the original expression.
-- atan2(Y,-1.0) is -pi for Y=-0.0 and +pi for Y=+0.0.
.if capable('ENABLE_MATH_FUNCTIONS')
.mode --reset quote
CREATE TABLE t1(n, g REAL AS (CAST(n AS REAL)) VIRTUAL);
INSERT INTO t1(n) VALUES(CAST('-0' AS REAL)), (0.0);
CREATE INDEX t1g ON t1(g, n);

.testcase 100
SELECT atan2(CAST(n AS REAL), -1.0) FROM t1 NOT INDEXED ORDER BY rowid;
.check -3.1415926535897931 3.1415926535897931

.testcase 110
SELECT atan2(CAST(n AS REAL), -1.0) FROM t1 INDEXED BY t1g ORDER BY rowid;
.check -3.1415926535897931 3.1415926535897931

.testcase 120
SELECT atan2(g, -1.0) FROM t1 INDEXED BY t1g ORDER BY rowid;
.check -3.1415926535897931 3.1415926535897931

.testcase 130
CREATE TABLE t2(r REAL);
INSERT INTO t2 VALUES(-0.0), (0.0);
SELECT atan2(r, -1.0), typeof(r) FROM t2 ORDER BY rowid;
.check -3.1415926535897931,'real' 3.1415926535897931,'real'
.endif

#-----------------------------------------------------------------------------
# Bug 2026-12-16T11:31:52Z sqlite.org/bugs/forumpost/96ff13c1bc
# Only REAL affinity preserves -0.0.  INTEGER and NUMERIC affinity
# store -0.0 as integer 0, so that STRICT INT columns accept it.
#
.open :memory:
.mode --reset quote
.testcase 200
CREATE TEMP TABLE t3(x INTEGER) STRICT;
INSERT INTO t3 VALUES(-0.0);
INSERT INTO t3 VALUES(-1*0.0);
SELECT x, typeof(x) FROM t3;
.check 0,'integer' 0,'integer'
.testcase 210
CREATE TEMP TABLE t4(i INTEGER, n NUMERIC, r REAL, b);
INSERT INTO t4 VALUES(-0.0,-0.0,-0.0,-0.0);
INSERT INTO t4 VALUES('-0.0','-0.0','-0.0','-0.0');
SELECT typeof(i), typeof(n), typeof(r), typeof(b) FROM t4;
.check "'integer','integer','real','real' 'integer','integer','real','text'"
.testcase 220
SELECT sum(i), typeof(sum(i)) FROM t4;
.check 0,'integer'
.testcase 230
CREATE TEMP TABLE t5(c ANY, e INT AS (c/2) VIRTUAL) STRICT;
INSERT INTO t5(c) VALUES(-0.0);
SELECT e, typeof(e) FROM t5;
.check 0,'integer'
