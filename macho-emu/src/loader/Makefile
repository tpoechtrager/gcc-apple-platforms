# emu-run: the C++ loader of macho-emu. With an installed Unicorn 2.1 or newer (pkg-config unicorn), it takes the
# headers from it and loads libunicorn with dlopen when Unicorn mode starts (--native never loads it).
# Otherwise Unicorn 2.1.4 is built from source (static, ARM, AArch64 and x86 only) into tmp/ of macho-emu and linked.
# The objects and the program go into build/loader/ (both ignored by git).
#   make            build Unicorn (once, if there is none of the system) and emu-run
#   make UNICORN_SYSTEM=0   build Unicorn 2.1.4 even if the system has one
#   make UNICORN_DLOPEN=0   link the system libunicorn directly (it must then be installed to run --native too)
#   (macOS: Unicorn mode only; cmake must be in PATH, see README)
#   make UNICORN=0  build without Unicorn (only a native runner)
CXX ?= g++
CXXFLAGS ?= -std=c++14 -O2 -Wall
UNICORN ?= 1
UNICORN_SYSTEM ?= 1
UNICORN_DLOPEN ?= 1
EMU := ../..
TMP := $(EMU)/tmp
OUT := $(EMU)/build/loader
UC_SRC := $(TMP)/unicorn-src
UC_BUILD := $(TMP)/unicorn-build
UC_LIB := $(UC_BUILD)/libunicorn.a
HOST_OS := $(shell uname -s)
CPPFLAGS += -I.
SRCS := main.cpp $(wildcard core/*.cpp driver/*.cpp syscalls/*.cpp support/*.cpp \
                     macho/*.cpp cpu/*.cpp cpu/native/*.cpp)
ifeq ($(UNICORN),1)
SRCS += $(wildcard cpu/unicorn/*.cpp)
UC_SYS := $(if $(filter 1,$(UNICORN_SYSTEM)),$(shell pkg-config --atleast-version=2.1.0 unicorn 2>/dev/null && \
            pkg-config --modversion unicorn))
ifneq ($(UC_SYS),)
$(info emu-run: Unicorn $(UC_SYS) of the system)
CPPFLAGS += -DHAVE_UNICORN=1 $(shell pkg-config --cflags unicorn)
ifeq ($(UNICORN_DLOPEN),1)
CPPFLAGS += -DUNICORN_DLOPEN=1
# dlopen is in libc on macOS, FreeBSD, OpenBSD and glibc 2.34 or newer; older glibc needs libdl.
LIBS := -lpthread -lm
ifeq ($(HOST_OS),Linux)
LIBS += -ldl
endif
else
LIBS := $(shell pkg-config --libs unicorn) -lpthread -lm
endif
DEPLIB :=
else
CPPFLAGS += -DHAVE_UNICORN=1 -I$(UC_SRC)/include
# Unicorn uses 16-byte atomics, which GCC and Clang compile into calls to libatomic. g++ links it by
# itself, clang++ does not. macOS has no libatomic and does not need it.
LIBS := $(UC_LIB) -lpthread -lm
ifneq ($(HOST_OS),Darwin)
LIBS += -latomic
endif
DEPLIB := $(UC_LIB)
endif
endif
OBJS := $(SRCS:%.cpp=$(OUT)/obj/%.o)

# Everything is built again when the choice of Unicorn changes (other headers, other library).
UC_CHOICE := $(if $(filter 1,$(UNICORN)),$(if $(UC_SYS),system-$(UC_SYS)-dlopen$(UNICORN_DLOPEN),2.1.4),none)
UC_STAMP := $(OUT)/unicorn-choice
$(shell mkdir -p $(OUT); [ "$$(cat $(UC_STAMP) 2>/dev/null)" = "$(UC_CHOICE)" ] || echo "$(UC_CHOICE)" > $(UC_STAMP))

all: $(OUT)/emu-run

$(OUT)/emu-run: $(OBJS) $(DEPLIB) $(UC_STAMP)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LIBS)

$(OUT)/obj/%.o: %.cpp Makefile $(DEPLIB) $(UC_STAMP)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -MMD -MP -c -o $@ $<

$(UC_SRC)/CMakeLists.txt:
	git clone -q --depth 1 --branch 2.1.4 https://github.com/unicorn-engine/unicorn $(UC_SRC)

# macOS: Unicorn builds a universal library unless ARCHFLAGS names one architecture. Its configure script insists on
# a pkg-config binary that it never uses, so PKG_CONFIG=false stands in for it when there is none.
UC_ENV :=
ifeq ($(HOST_OS),Darwin)
UC_ENV := ARCHFLAGS="-arch $(shell uname -m)" $(if $(shell command -v pkg-config 2>/dev/null),,PKG_CONFIG=false)
endif

$(UC_LIB): $(UC_SRC)/CMakeLists.txt
	$(UC_ENV) cmake -S $(UC_SRC) -B $(UC_BUILD) -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF \
	  -DUNICORN_ARCH="arm;aarch64;x86" -DUNICORN_BUILD_TESTS=OFF
	cmake --build $(UC_BUILD) -j$(shell getconf _NPROCESSORS_ONLN)

# Removes the objects and the program; keeps the Unicorn library.
clean:
	rm -rf $(OUT)
# Removes the Unicorn build directory (the library) and its source.
distclean: clean
	rm -rf $(UC_BUILD) $(UC_SRC)

.PHONY: all clean distclean

-include $(OBJS:.o=.d)
