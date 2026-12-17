#!/usr/bin/env bash
# Use the measurements in the lab kit or supply CASES=<a freshly calculated run>.
set -eu
export CASES=${CASES:-main}
export OUT=${OUT:-movie}
export OMP_NUM_THREADS=1
export OPENBLAS_NUM_THREADS=1
bash art/build.sh
python3 study.py "$CASES" --film
# The annotations describe the supplied experiment and must be checked after any changes.
python3 - <<'PY'
import csv, os
from pathlib import Path
with (Path(os.environ['CASES'])/'film.csv').open() as fin:
    rows=list(csv.DictReader(fin))
    for row in rows:
        assert row['first_0p10_s'] and .71<=float(row['first_0p10_s'])<=.79, "Check the narration against this result."
    v=[float(row['outside_080_ml']) for row in rows]
    assert 0<max(v)<2 and max(v[2:])<min(v[:2]), "Review the final card before rendering."
PY
python3 art/movie.py
