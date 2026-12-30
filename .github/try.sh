#!/bin/bash
# try.sh <av>: uses `av` as a new user would. Each example must print the same when it is run and when it is built.
set -u
root=$PWD
case "$1" in *.exe) exe=.exe ;; *) exe= ;; esac
mkdir -p /tmp/try/bin /tmp/try/out
cp "$1" /tmp/try/bin/av$exe
chmod +x /tmp/try/bin/av$exe
export PATH=/tmp/try/bin:$PATH NO_COLOR=1
bad=0
fail() { echo "WRONG: $*"; bad=1; }

av --version || fail "av does not start"
cd /tmp/try
av new hello > /dev/null || fail "av new"
cd hello
av run || fail "av run"
av test || fail "av test"
av build && ./dist/main$exe || fail "av build"

cd "$root"
for f in hello any async_tasks bitops bytes classes2 collections closures edge_cases enums everyday everyday2 \
    everyday3 features finally generics inheritance interfaces json json2 lambdas maps math nulls order patterns primes \
    regex sized stdlib strings structs tuples; do
    [ -f examples/$f.av ] || continue
    av examples/$f.av > /tmp/try/out/$f.run 2>&1 || fail "$f stops with an error: $(tail -3 /tmp/try/out/$f.run)"
    if av build examples/$f.av -o /tmp/try/out/$f > /tmp/try/out/$f.log 2>&1; then
        /tmp/try/out/$f/$f$exe > /tmp/try/out/$f.built 2>&1
        if diff --strip-trailing-cr /tmp/try/out/$f.run /tmp/try/out/$f.built > /tmp/try/out/$f.diff 2>&1; then
            echo "same: $f"
        else
            fail "$f prints something else when it is built"
            head -10 /tmp/try/out/$f.diff
        fi
    else
        fail "$f does not build: $(tail -5 /tmp/try/out/$f.log)"
    fi
done

cp examples/hello.av /tmp/try/types.av
av fix --static --dry-run /tmp/try/types.av > /dev/null || fail "av fix --static"
exit $bad
