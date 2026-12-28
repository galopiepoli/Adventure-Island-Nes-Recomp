CXX ?= g++
BUILD ?= build
CXXFLAGS ?= -O2
CPPFLAGS += -std=c++17 -Icore -Igenerated -DNDEBUG -DNST_NO_ZLIB -ffunction-sections -fdata-sections -fno-strict-aliasing
SDL_CFLAGS ?= $(shell sdl2-config --cflags)
SDL_LIBS ?= $(shell sdl2-config --libs)
LDFLAGS += -Wl,--gc-sections
CORE = $(patsubst %.cpp,$(BUILD)/%.o,$(wildcard core/*.cpp)) $(BUILD)/src/Game.o
ifeq ($(REFERENCE),1)
CPPFLAGS += -DISLAND_REFERENCE
else
CORE += $(BUILD)/generated/Island.o
endif
all: $(BUILD)/AdventureIsland$(EXE)

generated/Island.cpp:
	@test -n "$(ROM_PATH)" || (echo 'Define ROM_PATH con la ruta de la ROM europea.'; exit 1)
	python3 tools/translate.py "$(ROM_PATH)"
$(CORE) $(BUILD)/src/Play.o $(BUILD)/tests/Compare.o: generated/Island.cpp
$(BUILD)/AdventureIsland$(EXE): $(CORE) $(BUILD)/src/Play.o
	$(CXX) $(LDFLAGS) -o $@ $^ $(SDL_LIBS)
$(BUILD)/test$(EXE): $(CORE) $(BUILD)/tests/Compare.o
	$(CXX) $(LDFLAGS) -o $@ $^
$(BUILD)/src/Play.o: CPPFLAGS += $(SDL_CFLAGS)
$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
-include $(wildcard $(BUILD)/*/*.d)

.PHONY: all check check-all check-sdl windows
check check-all:
	$(MAKE) BUILD=build REFERENCE=0 build/test
	$(MAKE) BUILD=ref REFERENCE=1 ref/test
	python3 tests/verify.py $(if $(filter check-all,$@),--all)
check-sdl: all
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(BUILD)/AdventureIsland$(EXE) --test
# Point SDL_ROOT at the x86_64-w64-mingw32 folder of the SDL2 development archive.
WIN_CXX ?= x86_64-w64-mingw32-g++
windows:
	$(MAKE) BUILD=win EXE=.exe CXX="$(WIN_CXX)" SDL_CFLAGS="-I$(SDL_ROOT)/include/SDL2" SDL_LIBS="-L$(SDL_ROOT)/lib -l:libSDL2.dll.a -lcomdlg32 -mwindows -static -s" all
	cp "$(SDL_ROOT)/bin/SDL2.dll" win/
