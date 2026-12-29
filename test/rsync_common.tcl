# 2026 December 7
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
# Procedures used by the rsync*.test scripts, which test the
# sqlite3_rsync program.  The program must have been built in the
# same directory as testfixture ("make sqlite3_rsync").
#

source $testdir/lock_common.tcl

# Find the sqlite3_rsync program.  If it has not been built, invoke
# [finish_test ; return] in the caller's context.
#
# sqlite3_rsync takes its file locks at 1 GiB, as any ordinary build
# does, but tester.tcl moves them to 64 KiB.  Put them back at 1 GiB, so
# that this process and the testfixture processes it starts see the locks
# sqlite3_rsync holds, and the other way round.  [rsync_finish_test] puts
# them back where tester.tcl had them.
#
proc test_find_rsync {} {
  set prog [test_find_binary sqlite3_rsync]
  if {$prog==""} { return -code return }
  if {![capable vtab]} {
    # sqlite3_rsync needs the sqlite_dbpage virtual table
    finish_test
    return -code return
  }
  db close
  sqlite3_test_control_pending_byte 0x40000000
  sqlite3 db test.db
  return $prog
}
proc rsync_finish_test {} {
  catch {db close}
  sqlite3_test_control_pending_byte 0x0010000
  finish_test
}

# Return the absolute name of file $f in the current directory.
#
proc rsync_path {f} {
  file normalize $f
}

# Delete database $f along with its -wal, -shm and -journal files.
#
proc rsync_delete {args} {
  foreach f $args {
    forcedelete $f $f-wal $f-shm $f-journal
  }
}

# Run sqlite3_rsync with arguments $args and wait for it to finish.
# Return a list of two elements: the exit status and everything the
# program wrote to stdout and stderr.
#
proc rsync_run {args} {
  set rc [catch {exec $::RSYNC {*}$args 2>@1} out opts]
  set status 0
  if {$rc} {
    regsub "\n?child process exited abnormally\$" $out {} out
    set ec [dict get $opts -errorcode]
    if {[lindex $ec 0]=="CHILDSTATUS"} {
      set status [lindex $ec 2]
    } elseif {[lindex $ec 0]=="NONE"} {
      set status 0
    } else {
      set status $ec
    }
  }
  list $status [string trim $out]
}

# Process events for $ms milliseconds.  The output of any sqlite3_rsync
# processes started by [rsync_start] is collected meanwhile.
#
proc rsync_sleep {ms} {
  set ::rsync_tick 0
  after $ms {set ::rsync_tick 1}
  vwait ::rsync_tick
}

# Return the current time in milliseconds.  SQLite is used for this, not
# [clock], which is not available in every build of testfixture.
#
set rsync_ms_sql {SELECT CAST(unixepoch('subsec')*1000 AS INT)}
proc rsync_ms {} {
  sqlite3 rsync_clk :memory:
  set ms [rsync_clk one $::rsync_ms_sql]
  rsync_clk close
  return $ms
}

# Start sqlite3_rsync with arguments $args in the background, and
# return a channel for it.  Whatever it writes is collected into
# ::rsync_out($chan).
#
proc rsync_start {args} {
  set chan [open [list | $::RSYNC {*}$args 2>@1] r]
  fconfigure $chan -blocking 0 -buffering none -translation binary
  set ::rsync_out($chan) ""
  set ::rsync_eof($chan) 0
  fileevent $chan readable [list rsync_readable $chan]
  return $chan
}
proc rsync_readable {chan} {
  append ::rsync_out($chan) [read $chan]
  if {[eof $chan]} {
    fileevent $chan readable {}
    set ::rsync_eof($chan) 1
  }
}

# Return true if the process started as $chan is still running.
#
proc rsync_running {chan} {
  expr {$::rsync_eof($chan)==0}
}

# Send signal $sig (TERM, INT or KILL) to process $pid.  On Windows,
# where there are no signals, the process and its children are
# terminated.
#
proc rsync_signal {pid sig} {
  if {$::tcl_platform(platform)=="windows"} {
    catch {exec taskkill /F /T /PID $pid}
  } else {
    catch {exec kill -$sig $pid}
  }
}

# Wait up to $ms milliseconds for the sqlite3_rsync process started as
# $chan to exit.  If it is still running after that, kill it.  Return
# its exit status, or "killed" if it had to be killed.
#
proc rsync_finish {chan {ms 15000}} {
  set end [expr {[rsync_ms]+$ms}]
  while {[rsync_running $chan] && [rsync_ms]<$end} {
    rsync_sleep 20
  }
  set status 0
  if {[rsync_running $chan]} {
    rsync_signal [pid $chan] KILL
    set status killed
  }
  fconfigure $chan -blocking 1
  append ::rsync_out($chan) [read $chan]
  if {[catch {close $chan} msg opts] && $status==0} {
    set ec [dict get $opts -errorcode]
    if {[lindex $ec 0]=="CHILDSTATUS"} {
      set status [lindex $ec 2]
    } elseif {[lindex $ec 0]=="CHILDKILLED"} {
      set status [lindex $ec 2]
    }
  }
  set ::rsync_lastout [string trim $::rsync_out($chan)]
  unset ::rsync_out($chan) ::rsync_eof($chan)
  if {$status!=0 && $::rsync_lastout!=""} {
    puts "sqlite3_rsync exit status $status, output:\n$::rsync_lastout"
  }
  return $status
}

# Stop the sqlite3_rsync --continuous process started as $chan, the way
# a user would, and return its exit status.  On Windows the process is
# terminated, so the exit status is not meaningful there.
#
proc rsync_stop {chan} {
  if {[rsync_running $chan]} {
    rsync_signal [pid $chan] TERM
  }
  rsync_finish $chan
}

# Return the number of pages that differ between databases $a and $b,
# as seen by a reader of each.  A page that exists in only one of them
# counts as different.  The file change counter and the version-valid-for
# number in the header of page 1 are not compared: a replica that is in
# rollback mode sets its own when it commits.  Nor is the schema cookie,
# because the replica has a cookie of its own.
#
proc rsync_differ {a b} {
  sqlite3 rsync_cmp $a -readonly 1
  rsync_cmp timeout 5000
  set rc [catch {
    rsync_cmp eval {ATTACH $b AS other}
    rsync_cmp eval {
      CREATE TEMP VIEW pa(pgno, x) AS
        SELECT pgno, CASE WHEN pgno=1
                     THEN hex(substr(data,1,24)) || hex(substr(data,29,12))
                          || hex(substr(data,45,48)) || hex(substr(data,97))
                     ELSE data END FROM sqlite_dbpage('main');
      CREATE TEMP VIEW pb(pgno, x) AS
        SELECT pgno, CASE WHEN pgno=1
                     THEN hex(substr(data,1,24)) || hex(substr(data,29,12))
                          || hex(substr(data,45,48)) || hex(substr(data,97))
                     ELSE data END FROM sqlite_dbpage('other');
    }
    rsync_cmp one {
      SELECT (SELECT count(*) FROM (SELECT * FROM pa EXCEPT SELECT * FROM pb))
           + (SELECT count(*) FROM (SELECT * FROM pb EXCEPT SELECT * FROM pa))
    }
  } res]
  rsync_cmp close
  if {$rc} { return "error: $res" }
  return $res
}

# Wait up to $ms milliseconds for database $b to become identical to
# database $a.  Return the number of pages that differ at the end.
#
proc rsync_wait_same {a b {ms 15000}} {
  set end [expr {[rsync_ms]+$ms}]
  while {1} {
    set n [rsync_differ $a $b]
    if {$n==0 || [rsync_ms]>$end} { return $n }
    rsync_sleep 50
  }
}

# Check the database in file $f, as seen by a reader.  It must pass
# "PRAGMA integrity_check", and the value in meta.n must be the number
# of rows in table t.  The writers used by these tests keep that true
# at every commit, so it is false only if a reader sees part of a
# transaction.  Return "ok", or "busy" if the database could not be
# read, or a description of what is wrong.
#
proc rsync_check {f} {
  if {![file exists $f]} { return busy }
  sqlite3 rsync_chk $f -readonly 1
  rsync_chk timeout 2000
  set rc [catch {
    rsync_chk eval BEGIN
    set n [rsync_chk one {SELECT n FROM meta}]
    set cnt [rsync_chk one {SELECT count(*) FROM t}]
    set ok [rsync_chk one {PRAGMA integrity_check}]
    rsync_chk eval COMMIT
  } msg]
  rsync_chk close
  if {$rc} {
    if {[string match {*locked*} $msg] || [string match {*busy*} $msg]} {
      return busy
    }
    return "error: $msg"
  }
  if {$ok!="ok" || $n!=$cnt} {
    return "integrity=$ok meta.n=$n count=$cnt"
  }
  return ok
}

# Create a new origin database in file $f, in WAL mode unless $wal is
# false, holding $nRow rows in table t, each with a blob of $sz bytes.
#
proc rsync_make_origin {f nRow {sz 400} {wal 1}} {
  # Bind these as integers, not text
  set nRow [expr {int($nRow)}]
  set sz [expr {int($sz)}]
  rsync_delete $f
  sqlite3 rsync_mk $f
  if {$wal} { rsync_mk eval {PRAGMA journal_mode=WAL} }
  rsync_mk eval {
    CREATE TABLE t(id INTEGER PRIMARY KEY, k INT, v BLOB);
    CREATE INDEX tk ON t(k);
    CREATE TABLE meta(n INT, ts INT);
    BEGIN;
    WITH RECURSIVE c(i) AS (VALUES(1) UNION ALL SELECT i+1 FROM c WHERE i<$nRow)
    INSERT INTO t(k,v) SELECT i, randomblob($sz) FROM c;
    INSERT INTO meta VALUES($nRow, 0);
    COMMIT;
  }
  rsync_mk close
}

# The body of a writer process.  Write random transactions into database
# $path for $secs seconds.  If $pauses is true, pause for 0.9 seconds in
# every 3.  Each commit leaves meta.n equal to the number of rows in t.
# Return a list: the number of commits and the number of transactions
# that failed because the database was busy.
#
proc rsync_writer {path secs seed pauses} {
  expr {srand($seed)}
  sqlite3 wdb $path
  wdb timeout 5000
  set ac [lindex {10 50 200} [expr {$seed%3}]]
  wdb eval "PRAGMA wal_autocheckpoint=$ac; PRAGMA cache_size=20"
  set now {SELECT CAST(unixepoch('subsec')*1000 AS INT)}
  set end [expr {[wdb one $now]+int($secs*1000)}]
  set nCommit 0
  set nBusy 0
  set nLoop 0
  while {[set t [wdb one $now]]<$end} {
    if {$pauses && $t%3000<900} {
      after 50
      continue
    }
    incr nLoop
    set x [expr {rand()}]
    set rc [catch {
      if {$nLoop%50==0 && [wdb one {SELECT count(*) FROM t}]>3000} {
        wdb eval {
          BEGIN IMMEDIATE;
          DELETE FROM t WHERE id IN (SELECT id FROM t ORDER BY id LIMIT 1500);
        }
        set commit 1
      } elseif {$x<0.70} {
        wdb eval {BEGIN IMMEDIATE}
        for {set i [expr {int(rand()*5)}]} {$i>=0} {incr i -1} {
          set k [expr {int(rand()*1000000)}]
          set sz [expr {10+int(rand()*890)}]
          if {rand()<0.6} {
            wdb eval {INSERT INTO t(k,v) VALUES($k, randomblob($sz))}
          } else {
            wdb eval {
              UPDATE t SET k=$k, v=randomblob($sz)
               WHERE id=(SELECT min(id) FROM t WHERE id>=
                          (SELECT abs(random())%(max(id)+1) FROM t))
            }
          }
        }
        set commit 1
      } elseif {$x<0.82} {
        set n [expr {200+int(rand()*400)}]
        wdb eval {
          BEGIN IMMEDIATE;
          WITH RECURSIVE c(i) AS (VALUES(1) UNION ALL SELECT i+1 FROM c WHERE i<$n)
          INSERT INTO t(k,v) SELECT abs(random())%1000000, randomblob(500) FROM c;
        }
        set commit [expr {rand()>=0.3}]
      } elseif {$x<0.995} {
        set lo [expr {int(rand()*100000)}]
        set hi [expr {$lo+20+int(rand()*180)}]
        wdb eval {
          BEGIN IMMEDIATE;
          DELETE FROM t WHERE id BETWEEN $lo AND $hi;
        }
        set commit 1
      } else {
        wdb eval VACUUM
        set commit -1
      }
      if {$commit==1} {
        wdb eval {
          UPDATE meta SET n=(SELECT count(*) FROM t), ts=1;
          COMMIT;
        }
        incr nCommit
      } elseif {$commit==0} {
        wdb eval ROLLBACK
      }
    }]
    if {$rc} {
      incr nBusy
      catch {wdb eval ROLLBACK}
    }
    if {rand()<0.5} { after [expr {int(rand()*3)}] }
  }
  wdb close
  list $nCommit $nBusy
}

# The body of a checkpointer process.  Run checkpoints of random kinds
# on database $path for $secs seconds.  Return the number run.
#
proc rsync_checkpointer {path secs seed} {
  expr {srand($seed)}
  sqlite3 cdb $path
  cdb timeout 50
  set now {SELECT CAST(unixepoch('subsec')*1000 AS INT)}
  set end [expr {[cdb one $now]+int($secs*1000)}]
  set n 0
  while {[cdb one $now]<$end} {
    after [expr {5+int(rand()*55)}]
    set mode [lindex {PASSIVE FULL RESTART TRUNCATE} [expr {int(rand()*4)}]]
    catch {cdb eval "PRAGMA wal_checkpoint($mode)"}
    incr n
  }
  cdb close
  return $n
}

# Run [$proc {*}$args] in a new testfixture process, without waiting.
# When it is done, its result is stored in ::rsync_result($name).
#
proc rsync_spawn {name proc args} {
  set chan [launch_testfixture]
  set script [list proc $proc [info args $proc] [info body $proc]]
  append script "\n" [list $proc {*}$args]
  set ::rsync_child($name) $chan
  testfixture $chan $script [list rsync_spawn_done $name]
}
proc rsync_spawn_done {name res} {
  set ::rsync_result($name) $res
  # The caller still uses the channel, so close it later
  after idle [list catch [list close $::rsync_child($name)]]
  unset ::rsync_child($name)
}

# Wait up to $ms milliseconds for the processes started by [rsync_spawn]
# to finish.
#
proc rsync_spawn_wait {{ms 60000}} {
  set end [expr {[rsync_ms]+$ms}]
  while {[array size ::rsync_child]>0 && [rsync_ms]<$end} {
    rsync_sleep 50
  }
  rsync_sleep 10
}
array set ::rsync_child {}


#-------------------------------------------------------------------------
# Procedures used by the tests of --continuous: rsync2.test, rsync4.test,
# rsync5.test and rsync6.test.  These expect the global RSYNC, set from
# [test_find_rsync], and the globals set by [rsync_continuous_init].
#

# Set the globals ODB (the origin), RDB (the replica), SECS and UNIX
# used by the tests of --continuous.  Database names begin with $prefix.
# The tests that run writers for a while take about SECS seconds each
# (default 8).  Set the RSYNC_SECONDS environment variable to run them
# for longer.
#
proc rsync_continuous_init {prefix} {
  global ODB RDB SECS UNIX env tcl_platform
  set ODB [rsync_path $prefix-o.db]
  set RDB [rsync_path $prefix-r.db]
  set SECS 8
  if {[info exists env(RSYNC_SECONDS)]} { set SECS $env(RSYNC_SECONDS) }
  set UNIX [expr {$tcl_platform(platform)=="unix"}]
}

# Wait up to $ms milliseconds for [rsync_check $f] to return something
# other than "busy".  Return what it returns.
#
proc check_replica {f {ms 10000}} {
  set end [expr {[rsync_ms]+$ms}]
  while {[set res [rsync_check $f]]=="busy" && [rsync_ms]<$end} {
    rsync_sleep 50
  }
  return $res
}

# Run SQL $sql on database $f.
#
proc dbdo {f sql} {
  sqlite3 dbx $f
  dbx timeout 5000
  set res [dbx eval $sql]
  dbx close
  return $res
}

# Add one row with a blob of $sz bytes to table t of database $f, and
# update meta.n to match, in one transaction.
#
proc add_row {f sz} {
  sqlite3 dbx $f
  dbx timeout 5000
  dbx eval {
    BEGIN;
    INSERT INTO t(k,v) VALUES(-1, randomblob($sz));
    UPDATE meta SET n=(SELECT count(*) FROM t);
    COMMIT;
  }
  dbx close
}

# Return the process ids of the replica side of the sqlite3_rsync run
# on channel $chan.
#
proc replica_pids {chan} {
  if {$::UNIX} {
    return [exec pgrep -f "sqlite3_rsync --replica .*$::RDB"]
  }
  # PowerShell can fail now and then on a busy machine, so try again
  for {set i 0} {$i<5} {incr i} {
    set rc [catch {
      exec powershell -NoProfile -Command "(Get-CimInstance Win32_Process\
         -Filter 'ParentProcessId=[pid $chan]').ProcessId"
    } res]
    if {$rc==0 && [regexp {^[0-9]} $res]} { return $res }
    rsync_sleep 1000
  }
  error "could not find the replica side: $res"
}

# Write a stand-in for ssh to $file.  It runs the remote command on this
# machine, after applying [string map $map] to it.
#
proc make_ssh {file map} {
  set fd [open $file w]
  puts $fd "#![info nameofexecutable]"
  puts $fd {set i [lsearch -exact $argv --]}
  puts $fd {set cmd [join [lrange $argv [expr {$i+2}] end] " "]}
  puts $fd [list set cmd2 [list string map $map]]
  puts $fd {set cmd [{*}$cmd2 $cmd]}
  # Exit with a failure if the remote command fails, as ssh does
  puts $fd {exit [catch {exec /bin/sh -c $cmd <@ stdin >@ stdout 2>@ stderr}]}
  close $fd
  file attributes $file -permissions 0755
}

# Return the number of frames in the WAL of database $f.
#
proc wal_frames {f} {
  lindex [dbdo $f {PRAGMA wal_checkpoint}] 1
}

# Wait up to $ms milliseconds for every frame in the WAL of database $f
# to be checkpointed by some other process.  This uses a NOOP checkpoint,
# so it does not checkpoint anything itself.  Return 0 if successful, or
# 1 if the time runs out.
#
proc rsync_wait_ckpt {f {ms 30000}} {
  set end [expr {[rsync_ms]+$ms}]
  while {1} {
    lassign [dbdo $f {PRAGMA wal_checkpoint(NOOP)}] busy nLog nCkpt
    if {$busy==0 && $nLog==$nCkpt} { return 0 }
    if {[rsync_ms]>$end} { return 1 }
    rsync_sleep 50
  }
}
