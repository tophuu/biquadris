CXX=g++-14
SDKROOT=$(shell xcrun --show-sdk-path)
CXXFLAGS=-std=c++20 -Wall -Wextra -g -fmodules-ts -I/opt/X11/include -I/usr/X11/include -isysroot $(SDKROOT)
LDFLAGS=-lX11 -L/usr/X11/lib -L/opt/X11/lib

OBJ_IFACE=src/types.o src/blocks.o src/board.o src/scoreboard.o src/level.o src/block_queue.o src/effects.o src/player.o src/display.o src/command.o src/game.o

OBJ_IMPL=src/blocks-impl.o src/board-impl.o src/level-impl.o src/effects-impl.o src/player-impl.o src/display-impl.o src/command-impl.o src/game-impl.o

OBJ=$(OBJ_IFACE) $(OBJ_IMPL) src/main.o
HEADER_GCM=.header_units_built

all: biquadris

biquadris: $(HEADER_GCM) $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $(LDFLAGS)

$(HEADER_GCM):
	$(CXX) $(CXXFLAGS) -xc++-system-header -c iostream vector memory algorithm optional variant utility tuple map random cctype fstream sstream functional string
	$(CXX) $(CXXFLAGS) -xc++-system-header -c X11/Xlib.h
	$(CXX) $(CXXFLAGS) -xc++-system-header -c X11/Xutil.h
	touch $(HEADER_GCM)

src/types.o: src/types.cc $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/blocks.o: src/blocks.cc src/types.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/board.o: src/board.cc src/types.o src/blocks.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/scoreboard.o: src/scoreboard.cc $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/level.o: src/level.cc src/types.o src/blocks.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/block_queue.o: src/block_queue.cc src/types.o src/blocks.o src/level.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/effects.o: src/effects.cc src/board.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/player.o: src/player.cc src/types.o src/blocks.o src/board.o src/block_queue.o src/level.o src/scoreboard.o src/effects.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/display.o: src/display.cc src/types.o src/board.o src/player.o src/blocks.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/command.o: src/command.cc $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/game.o: src/game.cc src/types.o src/blocks.o src/board.o src/block_queue.o src/level.o src/player.o src/display.o src/effects.o src/scoreboard.o src/command.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/blocks-impl.o: src/blocks-impl.cc src/blocks.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/board-impl.o: src/board-impl.cc src/board.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/level-impl.o: src/level-impl.cc src/level.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/effects-impl.o: src/effects-impl.cc src/effects.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/player-impl.o: src/player-impl.cc src/player.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/display-impl.o: src/display-impl.cc src/display.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/command-impl.o: src/command-impl.cc src/command.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/game-impl.o: src/game-impl.cc src/game.o $(HEADER_GCM)
	$(CXX) $(CXXFLAGS) -c $< -o $@

src/main.o: src/main.cc src/game.o
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ) biquadris gcm.cache $(HEADER_GCM)
