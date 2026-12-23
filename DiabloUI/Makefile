VC5_DIR ?= $(HOME)/DevStudio_5.10/VC

# The $(VS6_DIR) directory is a copy of the "Microsoft Visual Studio" directory.
#
# To get a working setup on Linux or other "portable" copies of VS,
# the following DLLs have to be copied to the
# $(VS6_DIR)/VC98/Bin directory.
#
#     - $(VS6_DIR)/Common/MSDev98/Bin/MSPDB60.DLL
#
# And to the $(VC5_DIR)/bin directory.
#
#     - $(VC5_DIR)/SharedIDE/bin/MSDIS100.DLL
#     - $(VC5_DIR)/SharedIDE/bin/MSPDB50.DLL
VS6_DIR ?= $(HOME)/VS6

VC6_DIR     = $(VS6_DIR)/VC98

VC6_BIN_DIR = $(VC6_DIR)/Bin
VC6_INC_DIR = $(VC6_DIR)/Include
VC6_LIB_DIR = $(VC6_DIR)/Lib

VC5_LIB_DIR = $(VC5_DIR)/lib

IDE_DIR ?= $(VS6_DIR)/Common/MSDev98
IDE_BIN_DIR = $(IDE_DIR)/bin
ifeq ($(OS),Windows_NT)
	CL = $(VC6_BIN_DIR)/CL.EXE
	RC = $(IDE_BIN_DIR)/RC.EXE
	VC5_LINK = $(VC5_DIR)/bin/link.exe
	VC6_LINK = $(VC6_BIN_DIR)/link.exe
else
	CL = wine $(VC6_BIN_DIR)/CL.EXE
	RC = wine $(IDE_BIN_DIR)/RC.EXE
	VC5_LINK = wine $(VC5_DIR)/bin/link.exe
	VC6_LINK = wine $(VC6_BIN_DIR)/link.exe
endif

CFLAGS=/nologo /c /GX /W3 /O1 /I $(VC6_INC_DIR) /FD /MT /D "NDEBUG" /D "WIN32" /D "_WINDOWS" /YX /Gm /Zi
LINKFLAGS=/nologo /subsystem:windows /machine:I386 /incremental:no

VC_LINK=$(VC5_LINK)
LINKFLAGS+= /LIBPATH:$(VC5_LIB_DIR)

all: diabloui.lib

DIABLOUI_SRC=diabloui.cpp
DIABLOUI_OBJS=$(DIABLOUI_SRC:.cpp=.obj)

diabloui.lib: $(DIABLOUI_OBJS) ../3rdParty/Storm/storm.lib
	$(VC5_LINK) $^ /nologo /dll /subsystem:windows /machine:I386 /LIBPATH:$(VC5_LIB_DIR) /LIBPATH:../3rdParty/Storm diabloui.res advapi32.lib gdi32.lib shell32.lib user32.lib version.lib storm.lib /def:"diabloui.def" /out:diabloui.dll

# Diablo 1.08's: named in lower case, without UiSelectRegion (as 1.07's diabloui.dll)
diabloui108.lib: $(DIABLOUI_OBJS) ../3rdParty/Storm/storm.lib
	sed -e 's/^LIBRARY "DiabloUI"/LIBRARY "diabloui"/' -e '/UiSelectRegion/d' diabloui.def >diabloui108.def
	$(VC5_LINK) $^ /nologo /dll /subsystem:windows /machine:I386 /LIBPATH:$(VC5_LIB_DIR) /LIBPATH:../3rdParty/Storm diabloui.res advapi32.lib gdi32.lib shell32.lib user32.lib version.lib storm.lib /def:"diabloui108.def" /out:diabloui108.dll

# Hellfire's hellfrui.dll: an import stub with the exports Hellfire 1.01 uses (its own arguments)
hellfrui.lib: hellfrui.obj
	$(VC5_LINK) $^ /nologo /dll /subsystem:windows /machine:I386 /LIBPATH:$(VC5_LIB_DIR) /def:"hellfrui.def" /out:hellfrui.dll

hellfrui.obj: hellfrui.cpp diabloui.h
	$(CL) $(filter-out /YX /Gm,$(CFLAGS)) /Fo$@ $<

# Hellfire 1.00's hellfrui.dll: the hero dialogs take no Barbarian flag
hellfrui100.lib: hellfrui100.obj
	$(VC5_LINK) $^ /nologo /dll /subsystem:windows /machine:I386 /LIBPATH:$(VC5_LIB_DIR) /def:"hellfrui.def" /out:hellfrui100.dll

hellfrui100.obj: hellfrui.cpp diabloui.h
	$(CL) $(filter-out /YX /Gm,$(CFLAGS)) /D HELLFIRE_VERSION=100 /Fo$@ $<

../3rdParty/Storm/storm.lib:
	make -C ../3rdParty/Storm

%.obj: %.cpp
	$(CL) $(CFLAGS) /Fo$@ $<

clean:
	@$(RM) -v $(DIABLOUI_OBJS) diabloui.{exp,lib,dll} diabloui108.{def,exp,lib,dll} hellfrui.{obj,exp,lib,dll} hellfrui100.{obj,exp,lib,dll} vc50.{idb,pch,pdb}

.PHONY: clean all
