# Shared by every build script: where the project and the engine are. Set UE before calling if the engine lives somewhere else:
#   UE="/d/Epic/UE_5.8/Engine" Art/Milestone1/make.sh code
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; RW="$(cygpath -m "$R")"; W="$(cygpath -w "$R")"
UE="${UE:-/c/Program Files/Epic Games/UE_5.8/Engine}"
