CC = cc
CFLAGS = -O2 -std=c11 -Wall -Wextra -Wpedantic
LDLIBS = -pthread
BUILD = build

all: $(BUILD)/matrix

$(BUILD)/matrix: matrix/matrix.c
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

run: all
	cd $(BUILD) && ./matrix -t 4

demo: all
	cd $(BUILD) && ./matrix -t 4 < ../example/input.txt

clean:
	rm -rf $(BUILD)

.PHONY: all run demo clean
