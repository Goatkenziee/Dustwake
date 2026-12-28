# The game as a web page: the real game code and the stand-in, compiled to WebAssembly by Emscripten. Called by web.sh.
OUT := Saved/Web
INC := Saved/Bench/include
GAME := $(wildcard Source/Dustwake/*.cpp)
HOSTS := $(wildcard Bench/web/*.cpp)
FAST ?= -O2
FLAGS := -std=c++20 -IBench -I$(INC) -ISource/Dustwake -DUE_BUILD_SHIPPING=0 -DWITH_EDITORONLY_DATA=0 -DWITH_EDITOR=0 -fno-char8_t -w $(FAST) -msimd128 -fwasm-exceptions
OBJ := $(patsubst Source/Dustwake/%.cpp,$(OUT)/obj/%.o,$(GAME)) $(patsubst Bench/web/%.cpp,$(OUT)/obj/web_%.o,$(HOSTS)) $(OUT)/obj/ue.o $(OUT)/obj/bodies.o $(OUT)/obj/clips.o $(OUT)/obj/stage.o
LINK := $(FAST) -fwasm-exceptions -msimd128 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456 -sMAXIMUM_MEMORY=2147483648 -sSTACK_SIZE=4194304 -sMODULARIZE=1 -sEXPORT_NAME=Dustwake -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS,HEAPF32,HEAPU8,UTF8ToString -sFORCE_FILESYSTEM=1 -sENVIRONMENT=web,worker,node -sEXIT_RUNTIME=0
all: $(OUT)/page/game.js $(OUT)/page/mixer.wasm
# the mixer by itself, for the thread of the loudspeakers
$(OUT)/page/mixer.wasm: Bench/web/thread/mixer.cpp Source/Dustwake/Mixer.inl Source/Dustwake/Hearing.h Source/Dustwake/Takes.h $(OUT)/web.pch
	@mkdir -p $(OUT)/page
	@em++ $(FLAGS) -include-pch $(OUT)/web.pch $< -o $@ --no-entry -sSTANDALONE_WASM=1 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=16777216 -sMAXIMUM_MEMORY=536870912 -sSTACK_SIZE=1048576
$(OUT)/page/game.js: $(OBJ) Bench/web/Makefile
	@mkdir -p $(OUT)/page
	@em++ $(LINK) $(OBJ) -o $@
$(OUT)/web.pch: $(wildcard Bench/ue/*.h) Bench/web/Makefile
	@mkdir -p $(OUT)/obj
	@em++ $(FLAGS) -x c++-header Bench/ue/Actors.h -o $@
COMPILE = @em++ $(FLAGS) -include-pch $(OUT)/web.pch -MMD -MP -MF $(@:.o=.d) -c $< -o $@
$(OUT)/obj/%.o: Source/Dustwake/%.cpp $(OUT)/web.pch
	$(COMPILE)
$(OUT)/obj/web_%.o: Bench/web/%.cpp $(OUT)/web.pch
	$(COMPILE)
$(OUT)/obj/clips.o: Bench/clips.cpp $(OUT)/web.pch
	$(COMPILE)
$(OUT)/obj/stage.o: Bench/tests/stage.cpp $(OUT)/web.pch
	$(COMPILE)
$(OUT)/obj/ue.o: Bench/ue.cpp Bench/web/Makefile
	@em++ $(FLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@
$(OUT)/obj/bodies.o: $(INC)/bodies.cpp $(OUT)/web.pch
	$(COMPILE)
-include $(wildcard $(OUT)/obj/*.d)
.PHONY: all
