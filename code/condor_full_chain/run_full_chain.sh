#!/bin/bash
# Full chain of one run on a Condor node: .trc -> bin2tree -> MakeTree -> AnalyseTree
# Everything is written on the local disk of the node. Only the results are copied to OUT, at the end.
# The existing files on EOS are only read.
#
# run_full_chain.sh CAMPAIGN TAG MAKETREE RUN POOL OUT [NFILES]
#   CAMPAIGN  2023_August_h4     TAG  2023_August     MAKETREE  MakeTreefromRawTreePicosecAugust23
#   OUT       output directory on EOS
#   NFILES    use only the first NFILES files of each channel, for tests (0: all)
CAMPAIGN=$1; TAG=$2; MAKETREE=$3; RUN=$4; POOL=$5; OUT=$6; NFILES=${7:-0}
RRR=$(printf %03d "$((10#$RUN))"); NAME=Run$RRR-Pool$POOL
EOS=/eos/project-p/picosec
TOP=$PWD; B=$TOP/data; CODE=$TOP/code
LCG=/cvmfs/sft.cern.ch/lcg/views/LCG_106/x86_64-el9-gcc13-opt/setup.sh

step(){ echo; echo "=== $(date '+%F %T')  $*"; df -h "$TOP" | tail -1; }
save_logs(){ mkdir -p "$OUT/logs" && cp "$TOP"/*.log "$OUT/logs/" 2>/dev/null; }
fail(){ echo "FAILED: $*"; tail -n 25 "$TOP"/*.log 2>/dev/null; for l in "$TOP"/*.log; do mv "$l" "${l%.log}_$NAME.log"; done; save_logs; exit 1; }
entries(){ /usr/bin/root -l -b -q -e "TFile f(\"$1\"); auto t=(TTree*)f.Get(\"$2\"); printf(\"\nENTRIES %lld\n\", (!f.IsZombie() && !f.TestBit(TFile::kRecovered) && t) ? t->GetEntries() : -1LL);" 2>/dev/null | awk '/^ENTRIES/{print $2}'; }

# memory record of the job: total of the cgroup (with the file cache), program memory, file cache, and the largest process
memory_record(){
  local cg=/sys/fs/cgroup$(cut -d: -f3 /proc/self/cgroup | tail -1)
  while sleep "${MEMSTEP:-60}"; do
    echo "$(date +%T) total $(( $(cat "$cg/memory.current" 2>/dev/null || echo 0)/1048576 )) anon $(awk '/^anon /{a=$2} /^file /{f=$2} /^file_dirty /{d=$2} END{printf "%d file %d dirty %d",a/1048576,f/1048576,d/1048576}' "$cg/memory.stat" 2>/dev/null) MB | $(ps -u "$USER_ID" -o rss=,args= --sort=-rss | head -2 | awk '{printf "%d MB %s %s %s; ",$1/1024,$2,$NF,""}')"
  done > "$TOP/memory.log"
}
USER_ID=$(id -u); [ "$NFILES" -gt 0 ] && MEMSTEP=2
memory_record & MEMPID=$!; trap 'kill $MEMPID 2>/dev/null' EXIT

step "start $NAME of $CAMPAIGN on $(hostname)"
[ -x /usr/bin/root ] || fail "no /usr/bin/root on this node"
mkdir -p "$CODE/Bin2Tree" "$B"/{wdir/tmp,plots,dataTrees,processedTrees/ParameterTrees} "$TOP/in/Pool$POOL/Run$RRR" || fail "local directories"
mv bin2tree.cxx readLeCroyBinary.h makefile "$CODE/Bin2Tree/" && mv ./*.C ./*.cpp MyFunctions_"$TAG".h "$CODE/" || fail "code files missing"

# same code, but with the local directories
H=$CODE/MyFunctions_$TAG.h
for d in "CODEDIR $CODE" "BASEDIRNAME $B" "WORKDIR $B/wdir" "PLOTDIR $B/plots" "DATADIRNAME $B/dataTrees" "OUTDIRNAME $B/processedTrees" \
         "PARAMDIRNAME $B/processedTrees/ParameterTrees" "DATA_PATH_NAME $TOP/in" "TRACKDIRNAME $EOS/testbeam/$CAMPAIGN/tracker/reconstructed"; do
  set -- $d; sed -i -E "s#^(const char \*$1=).*#\1\"$2\";#" "$H"; grep -q "^const char \*$1=\"$2\";" "$H" || fail "could not set $1"
done
cp "$H" "$CODE/MyFunctions.h"

# the oscilloscope setup of this run only
SETUP=$EOS/analysis/Saclay/data/$CAMPAIGN/OsciloscopeSetup_LogbookAll.txt
(head -1 "$SETUP"; grep -P "^$RUN\s+$POOL\s" "$SETUP") > "$B/OsciloscopeSetup.txt"
[ "$(wc -l < "$B/OsciloscopeSetup.txt")" = 2 ] || fail "run $RUN pool $POOL: expected one line in $SETUP"
cat "$B/OsciloscopeSetup.txt"

# links to the raw files
RAW=$EOS/testbeam/$CAMPAIGN/Pool$POOL/Run$RRR
for c in 1 2 3 4; do
  ls "$RAW" | grep "^C$c.*\.trc$" | { [ "$NFILES" -gt 0 ] && head -n "$NFILES" || cat; } | while read -r f; do ln -s "$RAW/$f" "$TOP/in/Pool$POOL/Run$RRR/$f"; done
done
NTRC=$(ls "$TOP/in/Pool$POOL/Run$RRR" | wc -l); echo "$NTRC raw files"; [ "$NTRC" -gt 0 ] || fail "no raw files in $RAW"

step bin2tree
( source $LCG; cd "$CODE/Bin2Tree" && make ) > build.log 2>&1
[ -x "$CODE/Bin2Tree/bin2tree" ] || fail "compilation of bin2tree"
( source $LCG; "$CODE/Bin2Tree/bin2tree" "$RUN" "$POOL" ) > bin2tree.log 2>&1 || fail "bin2tree"
RAWTREE=$(ls "$B"/dataTrees/*.root); ls -l "$B"/dataTrees
N=$(entries "$RAWTREE" TreeWithRawData); echo "raw tree: $N events"; [ "${N:-0}" -gt 0 ] || fail "raw tree"

step MakeTree
cd "$CODE"
/usr/bin/root -l -b -q "MyFunctions_$TAG.C++" > "$TOP/compile.log" 2>&1
/usr/bin/time -f "MEM %M kB" /usr/bin/root -l -b -q "$MAKETREE.C++($RUN,$POOL)" > "$TOP/maketree.log" 2>&1 || fail "MakeTree"
grep -a '^MEM' "$TOP/maketree.log"; ls -l "$B"/processedTrees
PROC=$(ls "$B"/processedTrees/*.root); M=$(entries "$PROC" RawDataTree); echo "processed tree: $M events"; [ "$M" = "$N" ] || fail "processed tree has $M of $N events"
rm -f "$RAWTREE"

step AnalyseTree
/usr/bin/time -f "MEM %M kB" /usr/bin/root -l -b -q "AnalyseTreePicosec_$TAG.C++($RUN,$POOL)" > "$TOP/analysetree.log" 2>&1 || fail "AnalyseTree"
grep -a '^MEM' "$TOP/analysetree.log"
PAR=$(ls "$B"/processedTrees/ParameterTrees/*.root); M=$(entries "$PAR" ParameterTree); echo "parameter tree: $M events"; [ "$M" = "$N" ] || fail "parameter tree has $M of $N events"
cd "$TOP"

step "copy to $OUT"
mkdir -p "$OUT"/processedTrees/ParameterTrees "$OUT/plots" "$OUT/logs" || fail "can not create $OUT"
for f in "$PAR" "$PROC"; do
  t=$OUT/${f#"$B"/}
  for i in 1 2 3; do cp "$f" "$t.part" && [ "$(stat -c %s "$f")" = "$(stat -c %s "$t.part")" ] && mv "$t.part" "$t" && break; sleep 60; done
  [ "$(stat -c %s "$f")" = "$(stat -c %s "$t" 2>/dev/null)" ] || fail "copy of $f"
done
cp -r "$B"/plots/. "$OUT/plots/"
for l in *.log; do mv "$l" "${l%.log}_$NAME.log"; done; save_logs
ls -l "$OUT"/processedTrees "$OUT"/processedTrees/ParameterTrees
step "FINISHED OK: $NAME, $N events"
