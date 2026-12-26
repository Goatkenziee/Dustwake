# Bench: what depends on what, so that only changed files are compiled again. Called by bench.sh.
ifeq ($(origin CXX),default)
CXX := clang++
endif
OUT := Saved/Bench
INC := $(OUT)/include
GAME := $(wildcard Source/Dustwake/*.cpp)
TEST := $(wildcard Bench/tests/*.cpp)
FLAGS := -std=c++20 -IBench -I$(INC) -ISource/Dustwake -DUE_BUILD_SHIPPING=0 -DWITH_EDITORONLY_DATA=0 -ferror-limit=30 -fno-char8_t
# The warnings Unreal turns into errors on Windows, and the ones that find real mistakes.
WARN := -Wall -Wextra -Werror=shadow -Werror=shadow-uncaptured-local -Werror=return-type -Werror=uninitialized -Werror=format -Werror=switch -Werror=unused-result \
  -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function -Wno-unused-but-set-variable -Wno-unused-private-field -Wno-missing-field-initializers \
  -Wno-sign-compare -Wno-unused-lambda-capture -Wno-unused-const-variable -Wno-missing-braces -Wno-unused-local-typedef -Wno-char-subscripts \
  -Wno-misleading-indentation -Wno-dangling-else -Wno-parentheses -Wno-comment
RUN := $(patsubst Source/Dustwake/%.cpp,$(OUT)/run/%.o,$(GAME)) $(patsubst Bench/tests/%.cpp,$(OUT)/run/test_%.o,$(TEST)) $(OUT)/run/ue.o $(OUT)/run/clips.o $(OUT)/run/bodies.o
LINK := $(shell command -v ld.lld >/dev/null && echo -fuse-ld=lld)
all: $(OUT)/dustwake
game: $(patsubst Source/Dustwake/%.cpp,$(OUT)/game/%.ok,$(GAME))
editor: $(patsubst Source/Dustwake/%.cpp,$(OUT)/editor/%.ok,$(GAME))
$(OUT)/dustwake: $(RUN)
	@$(CXX) -g1 $(LINK) $(RUN) -o $@
# one precompiled copy of the stand-in per kind of build
$(OUT)/game.pch: KIND := -DWITH_EDITOR=0
$(OUT)/editor.pch: KIND := -DWITH_EDITOR=1
$(OUT)/run.pch: KIND := -DWITH_EDITOR=0 -O0 -g1
$(OUT)/%.pch: $(wildcard Bench/ue/*.h) Bench/Makefile
	@$(CXX) $(FLAGS) $(KIND) -w -x c++-header Bench/ue/Actors.h -o $@
$(OUT)/game/%.ok: Source/Dustwake/%.cpp $(OUT)/game.pch
	@$(CXX) $(FLAGS) $(WARN) -DWITH_EDITOR=0 -include-pch $(OUT)/game.pch -fsyntax-only -MMD -MP -MT $@ -MF $(@:.ok=.d) $< > $(@:.ok=.log) 2>&1 && touch $@ || true
$(OUT)/editor/%.ok: Source/Dustwake/%.cpp $(OUT)/editor.pch
	@$(CXX) $(FLAGS) $(WARN) -DWITH_EDITOR=1 -include-pch $(OUT)/editor.pch -fsyntax-only -MMD -MP -MT $@ -MF $(@:.ok=.d) $< > $(@:.ok=.log) 2>&1 && touch $@ || true
OBJ = @$(CXX) $(FLAGS) -DWITH_EDITOR=0 -w -O0 -g1 -include-pch $(OUT)/run.pch -MMD -MP -MF $(@:.o=.d) -c $< -o $@
$(OUT)/run/%.o: Source/Dustwake/%.cpp $(OUT)/run.pch
	$(OBJ)
$(OUT)/run/test_%.o: Bench/tests/%.cpp $(OUT)/run.pch
	$(OBJ)
# the stand-in itself runs fast code, the game stays quick to compile
$(OUT)/run/ue.o: Bench/ue.cpp
	@$(CXX) $(FLAGS) -DWITH_EDITOR=0 -w -O2 -g1 -MMD -MP -MF $(@:.o=.d) -c $< -o $@
# the mixer works on every single sample of sound
$(OUT)/run/Hearing.o: Source/Dustwake/Hearing.cpp
	@$(CXX) $(FLAGS) -DWITH_EDITOR=0 -w -O2 -g1 -include Bench/ue/Actors.h -MMD -MP -MF $(@:.o=.d) -c $< -o $@
$(OUT)/run/clips.o: Bench/clips.cpp $(OUT)/run.pch
	$(OBJ)
$(OUT)/run/bodies.o: $(INC)/bodies.cpp $(OUT)/run.pch
	$(OBJ)
-include $(wildcard $(OUT)/*/*.d)
.PHONY: all game editor
