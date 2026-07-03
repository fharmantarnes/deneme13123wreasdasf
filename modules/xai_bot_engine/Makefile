##
## compiling under ubuntu:
##  for compiling linux: make
##  for compiling win32: make OSTYPE=win32
##
## Supported hotfix release artifact:
##   xai_system_metahook{.dll,_i386.so} -- 32-bit SSE3 build
##
## Build it explicitly with:
##   make OSTYPE=win32 VARIANT=sse3
##
## Override per-variant flags via SHIM_TARGETFLAGS / X87_TARGETFLAGS /
## SSE3_TARGETFLAGS / AVX2FMA_TARGETFLAGS on the command line.
##

UNAME_S := $(shell uname -s 2>/dev/null)
IS_MINGW := $(if $(filter MINGW% MSYS%,$(UNAME_S)),1,0)

ifeq ($(OSTYPE),win32)
	CXX = i686-w64-mingw32-g++ -m32
	CC = i686-w64-mingw32-gcc -m32
	AR = i686-w64-mingw32-ar rc
	RANLIB = i686-w64-mingw32-ranlib
	LINKFLAGS = -mdll -lm -Xlinker --add-stdcall-alias -g
	LDLIBS = -lws2_32 -lwinhttp
	DLLEND = .dll
	ZLIB_OSFLAGS = -DZ_PREFIX
	OS_DIR = win32
else ifeq ($(IS_MINGW),1)
	CXX ?= g++ -m32
	CC ?= gcc -m32
	AR ?= ar rc
	RANLIB ?= ranlib
	ARCHFLAG = -fPIC
	LINKFLAGS = -fPIC -shared -lm -g
	LDLIBS = -lws2_32
	DLLEND = _i386.so
	ZLIB_OSFLAGS = -DZ_PREFIX
	OS_DIR = linux
else
	CXX ?= g++ -m32
	CC ?= gcc -m32
	AR ?= ar rc
	RANLIB ?= ranlib
	ARCHFLAG = -fPIC
	LINKFLAGS = -fPIC -shared -lm -g
	LDLIBS = -ldl
	DLLEND = _i386.so
	ZLIB_OSFLAGS = -DZ_PREFIX
	OS_DIR = linux
endif

# Override make's built-in defaults (origin 'default') which ?= won't catch
ifeq ($(origin CC),default)
CC = gcc -m32
endif
ifeq ($(origin AR),default)
AR = ar rc
endif

TARGET = xai_system_metahook

ifneq ($(findstring clang,$(shell $(firstword $(CXX)) --version 2>/dev/null)),)
COMPILER_IS_CLANG := 1
endif

SHIM_TARGETFLAGS    ?= -march=i686 -mtune=generic
X87_TARGETFLAGS     ?= -march=i686 -mtune=generic
ifeq ($(COMPILER_IS_CLANG),1)
SSE3_TARGETFLAGS    ?= -march=i686 -mtune=generic -msse3
AVX2FMA_TARGETFLAGS ?= -march=i686 -mtune=generic -mavx2 -mfma
else
SSE3_TARGETFLAGS    ?= -march=i686 -mtune=generic -msse3 -mfpmath=sse
AVX2FMA_TARGETFLAGS ?= -march=i686 -mtune=generic -mavx2 -mfma -mfpmath=sse
endif
VALGRIND_TARGETFLAGS ?= $(SSE3_TARGETFLAGS)

SHIM_OUT := $(TARGET)_shim$(DLLEND)
X87_OUT  := $(TARGET)_x87$(DLLEND)
SSE3_OUT := $(TARGET)$(DLLEND)
AVX_OUT  := $(TARGET)_avx2fma$(DLLEND)

ifeq ($(VARIANT),)
# ============================================================================
# Top-level: dispatch variant builds via recursive make.
# ============================================================================

.PHONY: all variants shim x87 sse3 avx2fma test valgrind sanitize coverage clean distclean depend

all: sse3

variants: sse3

shim:
	+$(MAKE) VARIANT=shim _build

x87:
	+$(MAKE) VARIANT=x87 _build

sse3:
	+$(MAKE) VARIANT=sse3 _build

avx2fma:
	+$(MAKE) VARIANT=avx2fma _build

test:
	+$(MAKE) VARIANT=sse3 _test

valgrind:
	$(MAKE) -C tests clean
	+$(MAKE) VARIANT=sse3 TARGETFLAGS_OVERRIDE="$(VALGRIND_TARGETFLAGS)" _valgrind

sanitize:
	+$(MAKE) VARIANT=sse3 _sanitize

coverage:
	+$(MAKE) VARIANT=sse3 _coverage

depend:
	+$(MAKE) VARIANT=sse3 _depend

clean:
	rm -rf obj
	rm -f $(SHIM_OUT) $(X87_OUT) $(SSE3_OUT) $(AVX_OUT)
	$(MAKE) -C tests clean

distclean:
	rm -rf obj
	rm -f $(SHIM_OUT) $(X87_OUT) $(SSE3_OUT) $(AVX_OUT)
	rm -f $(TARGET).dll $(TARGET)_x87.dll $(TARGET)_sse3.dll $(TARGET)_avx2fma.dll
	rm -f $(TARGET)_i386.so $(TARGET)_x87_i386.so $(TARGET)_sse3_i386.so $(TARGET)_avx2fma_i386.so

else
# ============================================================================
# Variant build (VARIANT is set).
# ============================================================================

ifeq ($(VARIANT),shim)
	TARGETFLAGS := $(SHIM_TARGETFLAGS)
	VARIANT_SUFFIX :=
else ifeq ($(VARIANT),x87)
	TARGETFLAGS := $(X87_TARGETFLAGS)
	VARIANT_SUFFIX := _x87
else ifeq ($(VARIANT),sse3)
	TARGETFLAGS := $(SSE3_TARGETFLAGS)
	VARIANT_SUFFIX :=
else ifeq ($(VARIANT),avx2fma)
	TARGETFLAGS := $(AVX2FMA_TARGETFLAGS)
	VARIANT_SUFFIX := _avx2fma
else
	$(error Unknown VARIANT=$(VARIANT) (valid: shim, x87, sse3, avx2fma))
endif

# Expose the variant tag to the C++ code (Plugin_info.version string).
ifneq ($(VARIANT_SUFFIX),)
	VERFLAGS_EXTRA = -DVARIANT_VERSION_SUFFIX=\"$(VARIANT_SUFFIX)\"
endif

# Allow top-level targets (e.g. valgrind) to force alternate flags.
ifneq ($(TARGETFLAGS_OVERRIDE),)
	TARGETFLAGS := $(TARGETFLAGS_OVERRIDE)
endif

OBJDIR := obj/$(OS_DIR)-$(VARIANT)
OUTPUT := $(TARGET)$(VARIANT_SUFFIX)$(DLLEND)
AR_CMD := $(firstword $(AR))
RANLIB_CMD := $(firstword $(RANLIB))

VER_MAJOR ?= 0
VER_MINOR ?= 0
VER_NOTE  ?= git$(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
VERFLAGS   = -DVER_MAJOR=$(VER_MAJOR) -DVER_MINOR=$(VER_MINOR) -DVER_NOTE=\"$(VER_NOTE)\" $(VERFLAGS_EXTRA)

BASEFLAGS  = -Wall -Wno-write-strings $(VERFLAGS)
BASEFLAGS += -fno-strict-aliasing -fno-strict-overflow
BASEFLAGS += -fvisibility=hidden
ifneq ($(COMPILER_IS_CLANG),1)
BASEFLAGS += -Wno-class-memaccess
endif
ARCHFLAG  += $(TARGETFLAGS)

ifeq ($(DBG_FLGS),1)
	OPTFLAGS = -O0 -g
else
	OPTFLAGS  = -O2 -fomit-frame-pointer -g
	OPTFLAGS += -fno-semantic-interposition
endif

INCLUDES = -I"./metamod" \
	-I"./common" \
	-I"./dlls" \
	-I"./engine" \
	-I"./pm_shared"

CFLAGS    = $(BASEFLAGS) $(OPTFLAGS) $(ARCHFLAG) $(INCLUDES)
CXXFLAGS  = -fno-rtti -fno-exceptions
CXXFLAGS += $(CFLAGS)

.PHONY: _build _test _valgrind _sanitize _coverage _depend

# ----------------------------------------------------------------------------
# Shim variant: single-file forwarder, no zlib.
# ----------------------------------------------------------------------------
ifeq ($(VARIANT),shim)

_build: $(OUTPUT)

$(OBJDIR)/shim.o: shim.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(OUTPUT): $(OBJDIR)/shim.o
	$(CC) -o $@ $< $(LINKFLAGS) $(LDLIBS)

$(OBJDIR):
	mkdir -p $@

else
# ----------------------------------------------------------------------------
# Full-plugin variants (sse, avx2fma): compile all C++ sources + zlib.
# ----------------------------------------------------------------------------

SRC = 	bot.cpp \
	bot_chat.cpp \
	bot_client.cpp \
	bot_combat.cpp \
	bot_trace.cpp \
	bot_config_init.cpp \
	bot_models.cpp \
	bot_navigate.cpp \
	bot_query_hook.cpp \
	bot_query_hook_linux.cpp \
	bot_query_hook_win32.cpp \
	bot_skill.cpp \
	bot_sound.cpp \
	bot_weapons.cpp \
	commands.cpp \
	dll.cpp \
	engine.cpp \
	h_export.cpp \
	random_num.cpp \
	safe_snprintf.cpp \
	util.cpp \
	waypoint.cpp \
	xaibot_atmosphere.cpp \
	xaibot_banter.cpp \
	xaibot_bridge_queue.cpp \
	xaibot_config.cpp \
	xaibot_emotion.cpp \
	xaibot_fallback_chat.cpp \
	xaibot_gameplay_profile.cpp \
	xaibot_groq_key.cpp \
	xaibot_groq_http.cpp \
	xaibot_language.cpp \
	xaibot_menu.cpp \
	xaibot_personality.cpp \
	xaibot_prompt_builder.cpp
SRC += xaibot_runtime.cpp xaibot_startup.cpp xai_core_utils.cpp \
	xai_goldsrc_menu.cpp xai_bot_bridge.cpp xai_groq_bridge_export.cpp

OBJ      = $(SRC:%.cpp=$(OBJDIR)/%.o)
ZLIB_LIB = $(OBJDIR)/zlib/libz.a
ZLIB_SOURCES = $(wildcard zlib/*.c zlib/*.h) zlib/configure
DEP_FILE = $(OBJDIR)/Rules.depend

_build: $(OUTPUT)

$(OUTPUT): $(ZLIB_LIB) $(OBJ)
	$(CC) -o $@ $(OBJ) $(ZLIB_LIB) $(LINKFLAGS) $(LDLIBS)

$(ZLIB_LIB): $(ZLIB_SOURCES) | $(OBJDIR)/zlib
	(cd $(OBJDIR)/zlib; AR="$(AR_CMD)" ARFLAGS="rc" RANLIB="$(RANLIB_CMD)" CC="$(CC) $(OPTFLAGS) $(ARCHFLAG) $(ZLIB_OSFLAGS)" $(CURDIR)/zlib/configure --static; $(MAKE) libz.a CC="$(CC) $(OPTFLAGS) $(ARCHFLAG) $(ZLIB_OSFLAGS)" AR="$(AR_CMD)" ARFLAGS="rc" RANLIB="$(RANLIB_CMD)")

_test: $(ZLIB_LIB)
	$(MAKE) -C tests CXXFLAGS="$(CXXFLAGS)" ZLIB_LIB="../$(ZLIB_LIB)" run

_valgrind: $(ZLIB_LIB)
	$(MAKE) -C tests CXXFLAGS="$(CXXFLAGS)" ZLIB_LIB="../$(ZLIB_LIB)" valgrind

_sanitize: $(ZLIB_LIB)
	$(MAKE) -C tests CXXFLAGS="$(CXXFLAGS)" ZLIB_LIB="../$(ZLIB_LIB)" sanitize

_coverage: $(ZLIB_LIB)
	$(MAKE) -C tests CXXFLAGS="$(CXXFLAGS)" ZLIB_LIB="../$(ZLIB_LIB)" coverage

_depend: $(DEP_FILE)

$(DEP_FILE): Makefile $(SRC) | $(OBJDIR)
	$(CXX) -MM $(INCLUDES) $(SRC) | sed 's|^\([^ ]\)|$(OBJDIR)/\1|' > $@

$(OBJDIR)/%.o: %.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/%.o: %.c | $(OBJDIR)
	$(CXX) $(CFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $@

$(OBJDIR)/zlib:
	mkdir -p $@

-include $(DEP_FILE)

endif # VARIANT=shim

endif # VARIANT set
