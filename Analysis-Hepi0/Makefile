CXX ?= g++
ROOT_CONFIG ?= root-config
CXXFLAGS ?= -O2 -Wall -Wextra
CXXFLAGS += -std=c++11 $(shell $(ROOT_CONFIG) --cflags)
LDLIBS += $(shell $(ROOT_CONFIG) --libs)

TARGETS := reconstruct_pi0 analyse_pi0

.PHONY: all clean

all: $(TARGETS)

reconstruct_pi0: Reconstruct_pi0.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

analyse_pi0: Analyse_pi0.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDLIBS)

clean:
	$(RM) $(TARGETS)
