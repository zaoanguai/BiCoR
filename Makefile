CXX ?= g++
CXXFLAGS ?= -O3
FLAGS = -std=c++17 -DNORMALIZE=1 -iquote core -iquote core/common
PROGRAMS = draw joint solver probe extended matched/matched controls/joint geometry/inspect geometry/diamond
CHECKS = checkextra postcheck matched/brute controls/testbounds verify_ext mpcheck example roadmap/partition
HEADERS := $(wildcard core/*.hpp core/*.inc core/*/*.hpp core/*/*.inc core/common/search.cpp)
.PHONY: all tests
all: $(addprefix bin/,$(PROGRAMS) $(CHECKS))
tests: $(addprefix bin/,$(CHECKS))
bin/%: core/%.cpp $(HEADERS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(FLAGS) -UNDEBUG $< -o $@
