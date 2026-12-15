#!/usr/bin/make -f
NAME = EmbrilChords

FILES_DSP = EmbrilChords.cpp
FILES_UI  = EmbrilChordsUI.cpp \
	../../widgets/opengl/DearImGui.cpp

UI_TYPE = opengl
include ../../dpf/Makefile.plugins.mk

BUILD_CXX_FLAGS += -I../../widgets/opengl -I../../widgets/opengl/DearImGuiKnobs -O2

TARGETS = au vst3
all: $(TARGETS)
