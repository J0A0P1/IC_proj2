# IC lab work 2 -- image codecs, build on Linux (g++ with C++20 and GNU make)
#   make          builds the programs into bin/
#   make deps     installs what the build and the scripts need, on Ubuntu/Debian (uses sudo)
#   make clean    removes bin/

CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wshadow
BIN       = bin
HEADERS   = $(wildcard src/*.h)
PROGRAMS  = img_hist img_quant img_cmp img_lossless_enc img_lossless_dec img_lossy_enc img_lossy_dec

.PHONY: all deps clean

all: $(addprefix $(BIN)/,$(PROGRAMS))

$(BIN):
	mkdir -p $(BIN)

$(BIN)/%: src/%.cpp $(HEADERS) | $(BIN)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

deps:
	sudo apt-get update
	sudo apt-get install -y g++ make python3 python3-matplotlib

clean:
	rm -rf $(BIN)
