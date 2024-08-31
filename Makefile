# SETTINGS
COMPILER = gcc
FLAGS = -Wall -Werror -std=c11 -lpthread
COMP = $(COMPILER) $(FLAGS) $^ -o $@
default: all

# COMMANDS
.PHONY: all
all: mmcopier mscopier

.PHONY: clean
clean:
	rm -f mmcopier
	rm -f mscopier

# EXECUTABLE FILES
mmcopier: mmcopier.c
	$(COMP)

mscopier: mscopier.c
	$(COMP)