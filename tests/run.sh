#!/bin/bash

set -u

dir="$(cd "$(dirname "$0")" && pwd)"
status=0

"$dir/unit/run.sh" || status=1
echo
"$dir/integration/run.sh" || status=1

exit "$status"
