#!/usr/bin/env bash
# Builds LivingStarfield.dll (release and the dev density-test DLL) with the local MSVC (msvc-wine) and
# LivingStarfield.esm, and runs every check that needs no running game (Docs/PLAN-DENSITY-CHANCES.md 8.1,
# Docs/PLAN-STARTER.md 12.1).
# Nothing is installed anywhere: the results stay in native/build/ and esm/build/.
#
# Set before running:
#   MSVC_BIN   folder with cl/link/dumpbin from msvc-wine
#   SF_EXE     Starfield.exe 1.16.244
#   SF_LIB     versionlib-1-16-244-0.bin (Address Library)
#   SF_ESM     Starfield.esm (default: Data/Starfield.esm next to SF_EXE)
# Optional:
#   MO2_LIST   the MO2 list folder (esm/verify.py: POI Cooldown's option layout, the overlap report)
#   LS_STAGE   D, R, W or A (default A): which ESM is built and verified
#   LS_DEV=0   skip the dev density-test DLL (built by default into build/msvc-dev, never shipped)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
OUT=$HERE/build
MSVC=${MSVC_BIN:?set MSVC_BIN}
SF_EXE=${SF_EXE:?set SF_EXE}
SF_LIB=${SF_LIB:?set SF_LIB}
SF_ESM=${SF_ESM:-$(dirname "$SF_EXE")/Data/Starfield.esm}
STAGE=${LS_STAGE:-A}
DEV=${LS_DEV:-1}
JOBS=4

mkdir -p "$OUT/tmp"
export TMPDIR=$OUT/tmp WINEDEBUG=-all PATH=$MSVC:$PATH

echo "== guards"
# Engine Fixes owns the Actor mask vtable slot. Only Patch.h may name it (to refuse it); HostTest checks against it.
if grep -rniE '4CB9BE8|451614' "$HERE/src" --include='*.cpp' --include='*.h' | grep -v '^'"$HERE"'/src/core/Patch.h:'; then
	echo "FAIL the mask vtable slot is named outside Patch.h"; exit 1
fi
echo "ok   the mask vtable slot 0x4CB9BE8 is named only by its guard"
# One file may change page rights and one may write game code; everything else goes through core/Seats.cpp's table and checks.
if grep -rnE 'VirtualProtect|WriteProcessMemory' "$HERE/src" --include='*.cpp' --include='*.h' | grep -v '^'"$HERE"'/src/core/PatchMemory.cpp:'; then
	echo "FAIL VirtualProtect is named outside core/PatchMemory.cpp"; exit 1
fi
if grep -rnE 'ReplaceBytes *\(' "$HERE/src" --include='*.cpp' --include='*.h' | grep -vE '^'"$HERE"'/src/core/(Seats\.cpp|PatchMemory\.cpp|Patch\.h):'; then
	echo "FAIL ReplaceBytes is called outside core/Seats.cpp"; exit 1
fi
echo "ok   only core/PatchMemory.cpp names VirtualProtect; only core/Seats.cpp calls ReplaceBytes"
# MIT only: the one third-party header is SFSE's PluginAPI.h.
if grep -rhoE '#include *[<"][^>"]+[>"]' "$HERE/src" --include='*.cpp' --include='*.h' | sort -u \
	| grep -vE '"(AddressLibrary|Apply|CampaignId|Charge|Checks|Clock|ConsolePeek|CoSave|DataEpoch|Density|Dev|DevInternal|DevTable|Factions|Files|FormDisk|FormRef|FrameGate|Game|Gate|GroupRows|Identity|JobGate|LandSeats|Landing|Ledger|LoadGuard|LoadWatch|Log|MapView|Notice|Options|PairWrite|Patch|PluginAPI|PresenceSeats|PresenceTables|ProtectedSet|Records|Ring|Rules|SaveFiles|SaveSeats|SeatTable|Seats|Session|SettingLimits|SiteSeats|Spine|SpineSeats|SpineTables|State|Store|Systems|Thunks|Tick|Travel|TravelSeats|Tunables|Version|Watcher|WorldRecords)\.h"' \
	| grep -vE '<[a-z_]+>|<(Windows|ShlObj|Psapi|bcrypt|intrin)\.h>'; then
	echo "FAIL an include that is not ours, SFSE's PluginAPI.h, Windows or the C++ library"; exit 1
fi
echo "ok   includes: own files, SFSE PluginAPI.h (MIT), Windows and the C++ library only"
if grep -rniE 'commonlib|/home/|/mnt/|marth@|C:\\\\Users' "$HERE/src" "$HERE/tests" "$HERE/CMakeLists.txt" "$ROOT/esm" "$ROOT/tools" "$ROOT/README.md" \
	--include='*.cpp' --include='*.h' --include='*.py' --include='*.toml' --include='*.txt' --include='*.md'; then
	echo "FAIL a CommonLib reference or a personal path in the sources"; exit 1
fi
echo "ok   no CommonLib reference and no local path in the sources"
# Format 1 of the per-save file is frozen (Docs/PLAN-STARTER.md 3.4). Its reader as a whole, and of the writer the functions of its
# sections and their rows in the table, which end with OPTS: what a new section needs goes below them.
frozen() {  # $1 = name, $2 = its hash; the text on stdin
	local got
	got=$(tr -d '\r' | sha256sum | cut -d' ' -f1)
	[ "$got" = "$2" ] || { echo "FAIL $1 has changed ($got): format 1 is frozen, new state gets a section of its own (Docs/PLAN-STARTER.md 3.4)"; exit 1; }
}
frozen "save/readers/V1.cpp" 4a7638ea594ef92f146721245400a531bf7c13620339c3883844e481b818ae74 < "$HERE/src/save/readers/V1.cpp"
frozen "the writer of format 1's sections (save/CoSaveWrite.cpp)" 4af4ebc7fbd791e25b253feefbe48c00496c017b26ec66f4e0d4488000d3d17b \
	< <(sed -n -e '/^\t\t\/\/ Each appends its payload/,/^\t\tstd::uint32_t Opts(/p' -e '/^\t\tconstexpr Section kSections/,/{ "OPTS"/p' "$HERE/src/save/CoSaveWrite.cpp")
echo "ok   the frozen reader and writer of format 1 are as they were at the freeze"
# What the numbers in those records mean is frozen as well: Records.h holds them in static_asserts. Each exchange must not build.
meanings() {  # $1 = a sed script over sites/Records.h
	rm -rf "$OUT/tmp/meanings"
	mkdir -p "$OUT/tmp/meanings"
	sed -E "$1" "$HERE/src/sites/Records.h" > "$OUT/tmp/meanings/Records.h"
	g++ -std=c++20 -fsyntax-only -I"$OUT/tmp/meanings" -I"$HERE/src/save" -x c++ - <<< '#include "Records.h"' 2> /dev/null
}
meanings '' || { echo "FAIL sites/Records.h does not build by itself"; exit 1; }
for swap in 's/(kSite_Gone) = 8,/\1 = 16,/;s/(kSite_Protected) = 16,/\1 = 8,/' 's/(kRoute_Left) = 0,/\1 = 7,/' "s/(kRoute_Scan) = 'S'/\\1 = 'L'/;s/(kRoute_Arrival) = 'L'/\\1 = 'S'/" \
	's/(kKind_Generated) = 1,/\1 = 4,/;s/(kKind_Quest) = 4,/\1 = 1,/' 's/(kTouch_Discovered) = 1,/\1 = 2,/;s/(kTouch_Examined) = 2,/\1 = 1,/' \
	's/(kRemoval_Missing) = 16,/\1 = 17,/;s/(kRemoval_Limit) = 17,/\1 = 16,/'; do
	if meanings "$swap" || cmp -s "$OUT/tmp/meanings/Records.h" "$HERE/src/sites/Records.h"; then
		echo "FAIL the meaning of a number in the frozen records can be changed: $swap"; exit 1
	fi
done
echo "ok   the numbers of kind, flag, removal, touch and route are fixed: six planted exchanges do not build"
# The density test is reached from the release sources only through `#ifdef LS_DEV_DENSITYTEST` blocks (no #else, no
# #ifndef, no `#if defined`), and nothing outside those blocks names the dev code.
if grep -rn 'LS_DEV_DENSITYTEST' "$HERE/src" --exclude-dir=dev | grep -vE ':[0-9]+:#ifdef LS_DEV_DENSITYTEST$'; then
	echo "FAIL the density-test macro is used other than as a plain #ifdef in the release sources"; exit 1
fi
STRIP=$OUT/pp/strip
rm -rf "$OUT/pp"
mkdir -p "$STRIP"
cp -r "$HERE/src" "$STRIP/src"
rm -rf "$STRIP/src/dev"
ln -s "$HERE/third_party" "$STRIP/third_party"
while IFS= read -r -d '' f; do
	awk '
		/^[ \t]*#[ \t]*ifdef[ \t]+LS_DEV_DENSITYTEST[ \t]*$/ { if (depth) bad = 1; depth = 1; nest = 0; next }
		depth && /^[ \t]*#[ \t]*if/ { nest++; next }
		depth && /^[ \t]*#[ \t]*(else|elif)/ { if (!nest) bad = 1; next }
		depth && /^[ \t]*#[ \t]*endif/ { if (nest) { nest--; next } depth = 0; next }
		depth { next }
		{ print }
		END { if (bad || depth) exit 1 }' "$f" > "$f.tmp" || { echo "FAIL unbalanced or #else density-test block in ${f##*/}"; exit 1; }
	mv "$f.tmp" "$f"
done < <(find "$STRIP/src" -type f \( -name '*.cpp' -o -name '*.h' \) -print0)
if grep -rnE 'dev::|"Dev\.h"|DT ' "$STRIP/src"; then
	echo "FAIL a release source names the density test outside an #ifdef LS_DEV_DENSITYTEST block"; exit 1
fi
echo "ok   release sources reach the density test only inside #ifdef LS_DEV_DENSITYTEST blocks"

echo "== ESM (stage $STAGE) and its checks against Starfield.esm"
python3 -I "$ROOT/esm/generate.py" --stage "$STAGE" "$SF_ESM"
python3 -I "$ROOT/esm/generate.py" --stage "$STAGE" "$SF_ESM" > /dev/null
cp "$ROOT/esm/build/LivingStarfield.esm" "$OUT/tmp/esm.first"
python3 -I "$ROOT/esm/generate.py" --stage "$STAGE" "$SF_ESM" > /dev/null
cmp -s "$OUT/tmp/esm.first" "$ROOT/esm/build/LivingStarfield.esm" || { echo "FAIL two ESM builds differ"; exit 1; }
echo "ok   two ESM builds are byte-identical"
STARFIELD_ESM=$SF_ESM python3 -I "$ROOT/esm/verify.py" --stage "$STAGE" $([ -z "${MO2_LIST:-}" ] && echo --no-list) > "$OUT/esmverify.txt" \
	|| { cat "$OUT/esmverify.txt"; exit 1; }
grep -c '^PASS' "$OUT/esmverify.txt" | sed 's/^/ok   esm checks passed: /'
grep -A100 '== Overlap report' "$OUT/esmverify.txt" || true

echo "== data tables"
DATA=$(dirname "$SF_ESM")
tables() { python3 -I "$HERE/data/tables.py" --check --game "$DATA" "$@"; }
tables
echo "ok   src/spine/SpineTables.h and src/presence/PresenceTables.h are what the files in data/ give; the game closes every body that a row closes for good"
{ cat "$HERE/data/factions.toml"; printf '\n[[faction]]\nid = 64\nkey = "TooMany"\nname = "one too many"\n'; } > "$OUT/tmp/factions64.toml"
if tables --factions "$OUT/tmp/factions64.toml" 2> "$OUT/tmp/factions64.txt" || ! grep -q 'above 63' "$OUT/tmp/factions64.txt"; then
	echo "FAIL a faction id of 64 is accepted"; exit 1
fi
echo "ok   a faction id of 64 is refused"
{ cat "$HERE/data/mission_bodies.toml"; printf '\n[[body]]\nname = "Niira"\nplugin = "Starfield.esm"\nform = 0x05E555\nquests = []\n'; } > "$OUT/tmp/niira.toml"
if tables --bodies "$OUT/tmp/niira.toml" 2> "$OUT/tmp/niira.txt" || ! grep -q 'Niira: the game does not close it' "$OUT/tmp/niira.txt"; then
	echo "FAIL a row that closes Niira is accepted"; exit 1
fi
sed 's/^form = 0x05E3E6$/form = 0x05DEB5/' "$HERE/data/mission_bodies.toml" > "$OUT/tmp/porrima.toml"
if tables --bodies "$OUT/tmp/porrima.toml" 2> "$OUT/tmp/porrima.txt" || ! grep -q '05e3e6): its location is closed to people' "$OUT/tmp/porrima.txt"; then
	echo "FAIL the row of Porrima II can go"; exit 1
fi
echo "ok   a row that closes a body the game leaves open (Niira) is refused, and so is a missing row (Porrima II)"

echo "== offline checks against the exe"
g++ -std=c++20 -O2 -Wall -Wextra -Werror -I"$HERE/src/core" -I"$HERE/src/frame" -I"$HERE/src/settings" -I"$HERE/src/dev" -I"$HERE/src/game" \
	-I"$HERE/src/presence" -I"$HERE/src/save" -I"$HERE/src/sites" -I"$HERE/src/spine" -I"$HERE/src/travel" -isystem "$HERE/third_party/sfse" -o "$OUT/HostTest" \
	"$HERE/tests/HostTest.cpp" "$HERE/tests/HostTestSave.cpp" "$HERE/tests/HostTestSeats.cpp" "$HERE/tests/HostTestSites.cpp" "$HERE/tests/HostTestSpine.cpp" "$HERE/tests/HostTestTravel.cpp" "$HERE/tests/HostTestMap.cpp" "$HERE/tests/HostTestRules.cpp" "$HERE/tests/HostTestReset.cpp" "$HERE/tests/HostTestPresence.cpp" "$HERE/tests/HostTestPresenceSeats.cpp" \
	"$HERE/src/dev/"{ConsolePeek,DevTable}.cpp \
	"$HERE/src/core/"{AddressLibrary,Checks,GroupRows,LandRows,Notice,PatchBytes,PresenceRows,ResetRows,RuleRows,Seats,SiteRows,SpineRows,TravelRows}.cpp \
	"$HERE/src/presence/"{Gate,PresenceSeats,State}.cpp \
	"$HERE/src/save/"{CampaignId,CoSaveRead,CoSaveWrite,FormDisk,Retention,Session}.cpp "$HERE/src/save/readers/V1.cpp" \
	"$HERE/src/sites/"{Backfill,Create,Discovery,Guards,Ledger,Limit,MapView,Reconcile,Reflag,Touch,Travel}.cpp "$HERE/src/spine/"{Spine,Store,Systems,Tick}.cpp "$HERE/src/travel/"{Landing,Rules,Watcher}.cpp
python3 -I "$HERE/tests/trips.py" "$SF_ESM" > "$OUT/tmp/trips.txt"
python3 -I "$HERE/tests/presence_facts.py" "$DATA" "$ROOT/esm/build/LivingStarfield.esm" > "$OUT/tmp/presence.txt"
"$OUT/HostTest" "$SF_EXE" "$SF_LIB" "$ROOT/esm/ids.toml" "$HERE/tests/golden" "$OUT/tmp/trips.txt" "$OUT/tmp/presence.txt" > "$OUT/hosttest.txt" || { cat "$OUT/hosttest.txt"; exit 1; }
grep -c '^ok' "$OUT/hosttest.txt" | sed 's/^/ok   host test checks passed: /'
tail -n 1 "$OUT/hosttest.txt"

# Configures and builds one DLL. $1 = build folder, $2 = ON/OFF for the density test.
build_dll() {
	if [ ! -f "$1/build.ninja" ]; then
		nice cmake -S "$HERE" -B "$1" -G Ninja -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl.exe > /dev/null
	fi
	nice cmake -S "$HERE" -B "$1" -DLS_DEV_DENSITYTEST="$2" > /dev/null
	nice cmake --build "$1" -j "$JOBS"
}

# Loads a DLL into the stand-in for the game. $1 = build folder, $2 = log name.
load_test() {
	local RUN=$OUT/loadtest
	rm -rf "$RUN"
	mkdir -p "$RUN/Data/SFSE/Plugins" "$RUN/home"
	cp "$1/LoadTest.exe" "$RUN/"
	cp "$SF_LIB" "$RUN/Data/SFSE/Plugins/"  # a copy: the test writes a corrupted one for a while
	(
		export HOME=$RUN/home WINEPREFIX=$RUN/prefix WINEDLLOVERRIDES="winemenubuilder.exe=d;mscoree=d;mshtml=d"
		unset DISPLAY WAYLAND_DISPLAY
		timeout 900 wine "$RUN/LoadTest.exe" "Z:${1//\//\\}\\LivingStarfield.dll" "Z:${SF_EXE//\//\\}"
	) | tee "$OUT/$2.txt" || true  # judged below, after the log is copied
	WINEPREFIX=$RUN/prefix wineserver -w 2> /dev/null || true
	find "$RUN" -name 'LivingStarfield.log' -exec cp {} "$OUT/$2.log" \;
	rm -rf "$RUN/prefix"
	grep -q 'LoadTest: 0 failure(s)' "$OUT/$2.txt" || { echo "FAIL load test"; exit 1; }
	grep 'LS READY' "$OUT/$2.log"
}

# Exports and imports of a DLL. $1 = DLL, $2 = output file.
dll_check() {
	dumpbin.exe /nologo /exports /imports "$1" | tr -d '\r' > "$2"
	grep -q 'SFSEPlugin_Load' "$2" && grep -q 'SFSEPlugin_Version' "$2" || { echo "FAIL $1 does not export both SFSE entry points"; exit 1; }
	if grep -iE '^ +[A-Za-z0-9_-]+\.dll$' "$2" | grep -viE '^ +(KERNEL32|SHELL32|ole32|bcrypt)\.dll$'; then
		echo "FAIL unexpected import in $1"; exit 1
	fi
	# The static UCRT (libucrt.lib, winapi_thunks.obj) imports VirtualProtect too, so the import table alone proves nothing.
	# The rule is that of our own objects only core/PatchMemory.cpp refers to it.
	# The objects are those of this build (build.ninja), not what an older source layout left in the folder.
	if (cd "$(dirname "$1")" && grep -oE 'CMakeFiles/LivingStarfield\.dir/[^ :|]+\.obj' build.ninja | sort -u | xargs grep -l 'VirtualProtect') \
		| grep -v '/src/core/PatchMemory\.cpp\.obj$'; then
		echo "FAIL an object other than PatchMemory refers to VirtualProtect"; exit 1
	fi
	echo "ok   $(basename "$(dirname "$1")")/LivingStarfield.dll exports SFSEPlugin_Load and SFSEPlugin_Version; imports KERNEL32, SHELL32, ole32 and bcrypt only; of our objects only PatchMemory refers to VirtualProtect"
}

# Occurrences of a string (ASCII or UTF-16) in a file. $1 = file, $2 = string.
strings_in() {
	python3 -I -c 'import sys; d = open(sys.argv[1], "rb").read(); s = sys.argv[2]; print(d.count(s.encode()) + d.count(s.encode("utf-16-le")))' "$1" "$2"
}

echo "== build (release)"
build_dll "$OUT/msvc" OFF
cp "$OUT/msvc/LivingStarfield.dll" "$OUT/tmp/release.first"
rm -f "$OUT/msvc/LivingStarfield.dll" "$OUT/msvc/CMakeFiles/LivingStarfield.dir/src/"*.obj "$OUT/msvc/CMakeFiles/LivingStarfield.dir/src/"*/*.obj \
	"$OUT/msvc/CMakeFiles/LivingStarfield.dir/src/"*/*/*.obj
nice cmake --build "$OUT/msvc" -j "$JOBS" > /dev/null
cmp -s "$OUT/tmp/release.first" "$OUT/msvc/LivingStarfield.dll" || { echo "FAIL two release builds differ (/Brepro)"; exit 1; }
echo "ok   two release builds are byte-identical (/Brepro)"

echo "== the release DLL holds nothing of the density test"
want=$(printf '%s\n' src/Main.cpp.obj src/core/AddressLibrary.cpp.obj src/core/Checks.cpp.obj src/core/GroupRows.cpp.obj src/core/LandRows.cpp.obj src/core/Log.cpp.obj \
	src/core/Notice.cpp.obj src/core/PatchBytes.cpp.obj src/core/PatchMemory.cpp.obj src/core/PresenceRows.cpp.obj src/core/ResetRows.cpp.obj src/core/RuleRows.cpp.obj src/core/Seats.cpp.obj src/core/SiteRows.cpp.obj src/core/SpineRows.cpp.obj src/core/Thunks.cpp.obj src/core/TravelRows.cpp.obj src/presence/{Gate,PresenceSeats,State}.cpp.obj src/save/CampaignId.cpp.obj \
	src/save/CoSaveRead.cpp.obj src/save/CoSaveWrite.cpp.obj src/save/FormDisk.cpp.obj src/save/Retention.cpp.obj src/save/SaveFiles.cpp.obj \
	src/save/SaveSeats.cpp.obj src/save/Session.cpp.obj src/save/readers/V1.cpp.obj src/settings/Apply.cpp.obj src/settings/Options.cpp.obj \
	src/sites/{Backfill,Create,Discovery,Guards,Ledger,Limit,MapView,Reconcile,Reflag,SiteSeats,Touch,Travel}.cpp.obj src/spine/{Spine,SpineSeats,Store,Systems,Tick}.cpp.obj src/travel/{Landing,LandSeats,Rules,TravelSeats,Watcher}.cpp.obj | sort)
got=$(grep -oE 'CMakeFiles/LivingStarfield\.dir/[^ :|]+\.obj' "$OUT/msvc/build.ninja" | sed 's,CMakeFiles/LivingStarfield\.dir/,,' | sort -u)
if [ "$want" != "$got" ] || grep -q 'LS_DEV_DENSITYTEST=1' "$OUT/msvc/build.ninja" \
	|| ! grep -q '^LS_DEV_DENSITYTEST:BOOL=OFF$' "$OUT/msvc/CMakeCache.txt"; then
	echo "FAIL the release target's sources or definitions changed:"; diff <(echo "$want") <(echo "$got") || true; exit 1
fi
echo "ok   release target: option OFF, the same $(echo "$want" | wc -l) sources, no density-test definition"
# Every release translation unit, preprocessed without the define, equals the same sources with the blocks removed.
RELEASE_SOURCES="Main core/AddressLibrary core/Checks core/GroupRows core/LandRows core/Log core/Notice core/PatchBytes core/PatchMemory core/PresenceRows core/ResetRows core/RuleRows core/Seats core/SiteRows core/SpineRows core/Thunks core/TravelRows presence/Gate presence/PresenceSeats presence/State
	save/CampaignId save/CoSaveRead save/CoSaveWrite save/FormDisk save/Retention save/SaveFiles save/SaveSeats save/Session save/readers/V1
	settings/Apply settings/Options sites/Backfill sites/Create sites/Discovery sites/Guards sites/Ledger sites/Limit sites/MapView sites/Reconcile
	sites/Reflag sites/SiteSeats sites/Touch sites/Travel spine/Spine spine/SpineSeats spine/Store spine/Systems spine/Tick travel/Landing travel/LandSeats travel/Rules travel/TravelSeats travel/Watcher"
preprocess() {  # $1 = folder holding src/ and third_party/, rest = source names; output on stdout
	local dir=$1; shift
	(cd "$dir" && for n in "$@"; do echo "src/$n.cpp"; done | xargs cl.exe /nologo /EP /std:c++20 /utf-8 /EHsc \
		/DWIN32_LEAN_AND_MEAN /DNOMINMAX /DUNICODE /D_UNICODE /Isrc/core /Isrc/game /Isrc/frame /Isrc/presence /Isrc/save /Isrc/settings /Isrc/sites /Isrc/spine /Isrc/travel /Ithird_party/sfse 2> /dev/null) \
		| tr -d '\r' | grep -v '^[[:space:]]*$'
}
# shellcheck disable=SC2086
preprocess "$HERE" $RELEASE_SOURCES > "$OUT/pp/release.i"
# shellcheck disable=SC2086
preprocess "$STRIP" $RELEASE_SOURCES > "$OUT/pp/stripped.i"
if [ ! -s "$OUT/pp/release.i" ] || ! cmp -s "$OUT/pp/release.i" "$OUT/pp/stripped.i"; then
	echo "FAIL release translation units change when the density-test blocks are removed"; diff "$OUT/pp/release.i" "$OUT/pp/stripped.i" | head -20; exit 1
fi
echo "ok   release translation units token-identical with and without the density-test blocks ($(wc -l < "$OUT/pp/release.i") lines)"
for s in LS_DEV ls\ travel DT\ block DT\ auto DensityTest W6\ done ls_w6_ bTempleClear uTempleKeyword \(dev\); do
	if [ "$(strings_in "$OUT/msvc/LivingStarfield.dll" "$s")" != 0 ]; then
		echo "FAIL the release DLL holds the string \"$s\""; exit 1
	fi
done
echo "ok   the release DLL holds no \"LS_DEV\", \"ls travel\", \"DT block\", \"DT auto\", \"DensityTest\", \"W6 done\", \"ls_w6_\", \"bTempleClear\", \"uTempleKeyword\" or \"(dev)\" string (ASCII or UTF-16)"
dll_check "$OUT/msvc/LivingStarfield.dll" "$OUT/dll.txt"

echo "== load test (own Wine prefix and home, so its log stays in the build folder)"
load_test "$OUT/msvc" loadtest
# The seats the finished release DLL installs, from its own log, against the table of Docs/PLAN-STARTER.md 10.1 (4.1, 4.3, 5.2, 6.3, 6.6, 16.3) and Docs/PLAN-ALPHA.md 2.1.
want_seats="R1 0x1897535
R2 0x1897B19
SV1 0x183C987
LD2 0x184177A
LD1 0x18417EF
P1 0x18B31BA
P2 0x18B1DCB
P3 0x18B9FF5
P4 0x18BA02B
P5 0x77DA3A
P6 0x77DA65
P7 0x18B9E88
T2 0x18AD67F
T3 0x18AEDAA
T4 0x18BA947
TT1 0x17BD0E6
TT2 0x21125F5
TT3 0x16D4C7A
TT4 0x16D4F5F
TT5 0x16BC5A6
TT6 0x1A28E49
T5 0x1886327
T1 0x76E18A"
release_seats() {  # $1 = log
	local got
	got=$(tr -d '\r' < "$1" | sed -nE 's/^\[[0-9:.]+\] LS installed ([A-Z0-9]+) .* at (0x[0-9A-F]+)$/\1 \2/p')
	[ "$got" = "$want_seats" ] || { echo "FAIL the installed release seats are not the plan's:"; diff <(echo "$want_seats") <(echo "$got") || true; exit 1; }
}
release_seats "$OUT/loadtest.log"
grep -q 'patches=23 ' "$OUT/loadtest.log" || { echo "FAIL the release READY line does not say patches=23"; exit 1; }
echo "ok   the release DLL installs exactly the 23 seats of the plan's table"

if [ "$DEV" = 1 ]; then
	echo "== build (dev density-test DLL, build/msvc-dev: never ship it)"
	build_dll "$OUT/msvc-dev" ON
	if [ "$(strings_in "$OUT/msvc-dev/LivingStarfield.dll" "DT block")" = 0 ]; then
		echo "FAIL the dev DLL holds no density test (wrong configure?)"; exit 1
	fi
	dll_check "$OUT/msvc-dev/LivingStarfield.dll" "$OUT/dll-dev.txt"
	echo "== load test of the dev DLL"
	load_test "$OUT/msvc-dev" loadtest-dev
	grep -q 'DEV BUILD (density test) - never ship' "$OUT/loadtest-dev.log" || { echo "FAIL the dev DLL's log does not say DEV BUILD"; exit 1; }
	release_seats "$OUT/loadtest-dev.log"
	grep -q 'patches=24 ' "$OUT/loadtest-dev.log" || { echo "FAIL the dev READY line does not say patches=24 (23 release seats, T4b)"; exit 1; }
	echo "ok   the dev DLL installs the 23 release seats and its own T4b"
fi

echo "build.sh: every check passed (release build$([ "$DEV" = 1 ] && echo " and dev density-test build"), ESM stage $STAGE)"
sha256sum "$OUT/msvc/LivingStarfield.dll"
if [ "$DEV" = 1 ]; then
	sha256sum "$OUT/msvc-dev/LivingStarfield.dll"
fi
sha256sum "$ROOT/esm/build/LivingStarfield.esm"
