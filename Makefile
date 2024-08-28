# SETTINGS
COMPILER = gcc
FLAGS = -Wall -Werror -std=c17 -lpthread
COMP = $(COMPILER) $(FLAGS) $^ -o $@
default: all

# COMMANDS
.PHONY: all
all: mmcopier # mscopier

.PHONY: clean
clean:
	rm -f mmcopier
	rm -f mscopier

.PHONY: valgrind
valgrind: mmcopier mscopier
# TODO

.PHONY: re
re:
	./remove_txt.sh

# EXECUTABLE FILES
mmcopier: mmcopier.c
	$(COMP)

mscopier: mscopier.c
	$(COMP)

t1: task_1a.c
	$(COMPILER) -Wall -Werror -std=c17 -lpthread $^ -o $@

t2: task_2a.c
	$(COMPILER) -std=c17 -lpthread $^ -o $@