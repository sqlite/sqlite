#!sqlite3
#
# 2026-12-16
#
# The author disclaims copyright to this source code.  In place of
# a legal notice, here is a blessing:
#
#    May you do good and not evil.
#    May you find forgiveness for yourself and forgive others.
#    May you share freely, never taking more than you give.
#

# JSON required for all these tests.
.if NOT capable('json')
.exit
.endif

.mode --reset quote --quote on
.testcase 100
SELECT json_valid(X'285c00', 8);
.check 0
.testcase 110
SELECT json_valid(X'295c00', 8);
.check 0
.testcase 120
SELECT json_valid(X'38615c00', 8);
.check 0
.testcase 130
SELECT json_valid(X'5c1761285c00', 8);
.check 0
.testcase 140
SELECT json_valid(jsonb('"\n\t\"\\\/"'), 8),
       json_valid(X'285c6e', 8);
.check 1,1
.testcase 150
SELECT json_valid(X'495c785a5a', 8);
.check 0
.testcase 160
SELECT json_valid(X'495c78305a', 8);
.check 0
.testcase 170
SELECT json_valid(X'495c785a30', 8);
.check 0
.testcase 180
SELECT json_valid(X'495c780030', 8);
.check 0
.testcase 190
SELECT json_valid(X'495c783431', 8),
       json(X'495c783431');
.check 1,'"\u0041"'

.testcase 200
SELECT json_valid(X'895c0a5c755ce24141', 8);
.check 0
.testcase 210
SELECT json_valid(X'895c0a5c754141415c', 8);
.check 0
.testcase 220
SELECT json_valid(X'895c0a5c755a5a5a5a', 8);
.check 0
.testcase 230
SELECT json_valid(X'c90e5c0a5c75443830305c7554533030', 8);
.check 0
.testcase 240
SELECT json_valid(X'895c0a5c7530303431', 8),
       json(X'895c0a5c7530303431');
.check 1,'"\u0041"'
.testcase 250
SELECT json_valid(X'c90e5c0a5c75443833445c7544453030', 8),
       json(X'c90e5c0a5c75443833445c7544453030');
.check 1,'"\uD83D\uDE00"'

.testcase 300
SELECT json('-0x8000000000000000');
.check "'-9223372036854775808'"
.testcase 310
SELECT json_pretty('[-0x8000000000000000]');
.check "unistr('[\\u000a    -9223372036854775808\\u000a]')"
.testcase 320
SELECT typeof(v), v
  FROM (SELECT json_extract('-0x8000000000000000', '$') AS v);
.check "'integer',-9223372036854775808"
.testcase 330
SELECT typeof(v), v
  FROM (SELECT json_extract('-9223372036854775808', '$') AS v);
.check "'integer',-9223372036854775808"
.testcase 340
SELECT json(X'c4132d307838303030303030303030303030303030');
.check "'-9223372036854775808'"
.testcase 350
SELECT json(X'c4142d39323233333732303336383534373735383038');
.check "'-9223372036854775808'"
.testcase 360
SELECT json('-0x7fffffffffffffff'),
       json('0x7fffffffffffffff'),
       typeof(json_extract('-0x8000000000000001', '$')),
       typeof(json_extract('0x8000000000000000', '$'));
.check "'-9223372036854775807','9223372036854775807','real','real'"
