#!/bin/bash
# git bisect run step: build this tree, run b30 55 s (twice at most), good if tick+render < 4.0 ms a frame
# (BISECT_TREE, RUNS; LINK_SH: a link script given the tree, which prints LINKOK)
B=${BISECT_TREE:?the tree git bisect runs in}; R=${RUNS:?a folder for the runs}; here=$(cd "$(dirname "$0")" && pwd)
cd $B || exit 125
h=$(git rev-parse --short HEAD)
python3 configure.py --portable --lto off --pgo off > $R/bisect-configure.log 2>&1 || exit 125
ninja -j 4 build/linux/halo > $R/bisect-build.log 2>&1
grep -q 'error:' <(grep -v 'linker command\|skipping incompat' $R/bisect-build.log | grep 'error:') && { echo "$h build fail" >> $R/bisect.txt; exit 125; }
[ -z "$LINK_SH" ] || [ "$($LINK_SH $B 2>&1 | tail -1)" = LINKOK ] || { echo "$h link fail" >> $R/bisect.txt; exit 125; }
[ -x build/linux/halo ] || exit 125
cd $R; s=0
for r in 1 2; do
$here/ce.sh $B bis-b30 55 "30:map_name levels\\b30\\b30" > /dev/null
v=$(python3 -c "
import re
t=[]
for l in open('bis-b30/run.log',errors='replace'):
    m=re.search(r'frame-timing: game tick (\d+).*?\| ticks [\d.]+ ms/frame ([\d.]+) ms/tick \| render ([\d.]+)',l)
    if m and int(m.group(1))>300: t.append(float(m.group(2))+float(m.group(3)))
t.sort(); t=t[:-1] if len(t)>3 else t
print('%.2f'%(sum(t)/len(t)) if t else 'none')")
echo "$h run$r $v $(git -C $B log -1 --format=%s | cut -c1-80)" >> bisect.txt
[ "$v" = none ] && exit 125
python3 -c "import sys; sys.exit(0 if $v < 4.0 else 1)" && exit 0
done
exit 1
