# IC lab work 2 -- image codecs
#   make          builds bin/*  (needs g++ with C++20)
#   make clean

CXX      ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wshadow
BIN       = bin
HEADERS   = $(wildcard src/*.h)
PROGRAMS  = img_hist img_quant img_cmp img_lossless_enc img_lossless_dec img_lossy_enc img_lossy_dec

.PHONY: all clean

all: $(addprefix $(BIN)/,$(PROGRAMS))

$(BIN):
	mkdir -p $(BIN)

$(BIN)/%: src/%.cpp $(HEADERS) | $(BIN)
	$(CXX) $(CXXFLAGS) -Isrc $< -o $@

clean:
	rm -rf $(BIN)
