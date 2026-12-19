CXX ?= g++
CXXFLAGS ?= -O3
FLAGS = -std=c++17 -DNORMALIZE=1 -iquote core -iquote core/common
PROGRAMS = joint solver probe extended capped matched/matched controls/joint geometry/inspect geometry/joint geometry/diamond
CHECKS = matched/brute controls/testbounds verify_ext verify_cap example
HEADERS := $(wildcard core/*.hpp core/*.inc core/*/*.hpp core/*/*.inc core/common/search.cpp)
.PHONY: all tests
all: $(addprefix bin/,$(PROGRAMS) $(CHECKS))
tests: $(addprefix bin/,$(CHECKS))
bin/%: core/%.cpp $(HEADERS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(FLAGS) -UNDEBUG $< -o $@
