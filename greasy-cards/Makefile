CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -pthread
TARGET  = greasy_cards

all: $(TARGET)

$(TARGET): greasy_cards.c
	$(CC) $(CFLAGS) -o $(TARGET) greasy_cards.c

# Quick test: seed=42, 6 players, 30 chips/bag  (assignment spec run)
run: $(TARGET)
	./$(TARGET) 42 6 30

# Five independent runs with different seeds (for report)
runs: $(TARGET)
	@for seed in 42 123 777 9999 31415; do \
	    echo "=== seed=$$seed ==="; \
	    ./$(TARGET) $$seed 6 30; \
	    cp greasy_cards.log greasy_cards_seed$$seed.log; \
	    echo ""; \
	done

clean:
	rm -f $(TARGET) greasy_cards*.log

.PHONY: all run runs clean
