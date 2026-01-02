OUTDIR = build
OBJDIR = $(OUTDIR)/objects
SOURCES = main.cpp
CXXFLAGS = -Wall -Wextra `pkg-config --cflags x11`
LDFLAGS = `pkg-config --libs x11`
OUTFILENAME = cvX11-OpenGL
CXX = g++
CC = gcc
LD = g++

OUTNAME = $(OUTDIR)/$(OUTFILENAME)

.PHONY: run
run: x11ogl
	cd $(OUTDIR); ./$(OUTFILENAME)

.PHONY: x11ogl
x11ogl: OBJECTS := $(SOURCES:%=$(OBJDIR)/%.o)
x11ogl: $(OUTNAME)

$(OUTNAME): $(SOURCES:%=$(OBJDIR)/%.o)
	$(LD) $(OBJECTS) $(LDFLAGS) -o $@

$(OBJDIR)/%.cpp.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

.PHONY: init
init:
	mkdir -p $(OBJDIR)
	mkdir -p $(OUTDIR)

.PHONY: clean
clean:
	rm -rf $(OUTDIR)

.PHONY: refresh
refresh: clean init
