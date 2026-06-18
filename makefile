CC = clang

CFLAGS = --target=wasm32 -O3 -nostdlib \
     -Wl,--no-entry \
     -Wl,--export=initSimulation \
     -Wl,--export=getPath \
     -Wl,--export=resetVolatileMemory \
     -Wl,--export=memory \
     -Wl,--allow-undefined \
     -Wall -Wextra \
     -Wl,--initial-memory=1048576 \
     -I src

SOURCE_DIR = src
OUTPUT_DIR = public
TARGET = $(OUTPUT_DIR)/dynamic_astar.wasm

SRC = $(SOURCE_DIR)/dynamic_astar.c

all: $(TARGET)

$(TARGET): $(SRC)
	@echo "Creating output directory..."
	mkdir -p $(OUTPUT_DIR)
	@echo "Compiling Dynamic A* Simulator..."
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)
	@echo "Build successful! Binary placed in $(OUTPUT_DIR)/"

clean:
	@echo "Cleaning up..."
	rm -f $(TARGET)

serve:
	@echo "Starting server at http://localhost:8000"
	python3 -m http.server 8000 --directory $(OUTPUT_DIR)

.PHONY: all clean serve