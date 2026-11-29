ifeq ($(origin CXX),default)
CXX := c++
endif
CXXFLAGS ?= -O2
GEN := build/generated
CPPFLAGS += -I$(GEN) -Isrc
CHECKER_OBJS := $(GEN)/Printer.o build/inference.o build/program.o build/pattern.o build/type.o
PARSER_OBJS := $(addprefix $(GEN)/,Absyn.o Buffer.o Parser.o Lexer.o)

.PHONY: all check
all: build/stella-type

$(GEN)/.bnfc: grammar/Stella.cf grammar/lexer.patch
	mkdir -p $(GEN)
	bnfc --cpp -m -o $(GEN) $<
	patch -F 0 $(GEN)/Stella.l < grammar/lexer.patch
	touch $@

$(GEN)/.parser: $(GEN)/.bnfc
	# BNFC's Makefile lists the two Bison outputs as independent targets.
	# Produce both before requesting objects from the parallel submake.
	$(MAKE) -C $(GEN) Parser.C
	$(MAKE) -C $(GEN) CC="$(CXX)" $(notdir $(PARSER_OBJS))
	touch $@

$(GEN)/Printer.o: $(GEN)/.parser
	$(MAKE) -C $(GEN) CC="$(CXX)" Printer.o

build:
	mkdir -p $@

build/main.o build/inference.o build/program.o build/pattern.o: src/program.hpp src/pattern.hpp src/inference.hpp $(GEN)/.parser

build/%.o: src/%.cpp src/type.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -c $< -o $@

build/stella-type: build/main.o $(CHECKER_OBJS) $(GEN)/.parser
	$(CXX) $(LDFLAGS) -o $@ build/main.o $(CHECKER_OBJS) $(PARSER_OBJS) $(LDLIBS)

build/test-extensions: tests/extensions.cpp src/program.hpp $(CHECKER_OBJS) $(GEN)/.parser
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) -o $@ $< $(CHECKER_OBJS) $(PARSER_OBJS) $(LDLIBS)

build/test-types: tests/types.cpp build/type.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/test-inference: tests/inference.cpp src/inference.hpp $(CHECKER_OBJS) $(GEN)/.parser
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) -o $@ $< $(CHECKER_OBJS) $(PARSER_OBJS) $(LDLIBS)

check: build/stella-type build/test-extensions build/test-types build/test-inference
	./build/test-inference
	./build/test-types
	./build/test-extensions
	sh tests/cli.sh ./build/stella-type
	sh tests/core.sh ./build/stella-type
	sh tests/products.sh ./build/stella-type
	sh tests/sums.sh ./build/stella-type
	sh tests/lists.sh ./build/stella-type
	sh tests/extra.sh ./build/stella-type
	sh tests/stage2.sh ./build/stella-type
	sh tests/stage3.sh ./build/stella-type
