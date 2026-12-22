# Shared by every build script: where the project and the engine are. Set UE before calling if the engine lives somewhere else:
#   UE="/d/Epic/UE_5.8/Engine" Art/Milestone1/make.sh code
# The art and sound tools also build outside Windows, with g++ (CXX=clang++ for another compiler). Everything that needs Unreal does not.
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) HOST=windows ;;
  *) HOST=unix; cygpath(){ echo "${@: -1}"; }; command -v python > /dev/null || python(){ python3 "$@"; } ;;
esac
gxx(){ local out="$1"; shift; "${CXX:-g++}" -O2 -fopenmp -ffast-math -fno-finite-math-only -mavx2 -mfma -std=c++17 -w "$@" -o "$out" 2>&1 | grep -E "error|undefined|sorry" | head -20 | cut -c1-260; return ${PIPESTATUS[0]}; }
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; RW="$(cygpath -m "$R")"; W="$(cygpath -w "$R")"
UE="${UE:-/c/Program Files/Epic Games/UE_5.8/Engine}"
