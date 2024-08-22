# SETTINGS
COMPILER = gcc
FLAGS = -Wall -Werror -std=c++20 -lpthread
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
mmcopier: task_1.cpp
	$(COMP)

mscopier: task_2.cpp
	$(COMP)

t1: task_1a.c
	$(COMPILER) -Wall -Werror -std=c17 -lpthread $^ -o $@

t2: task_2a.c
	$(COMPILER) -Wall -Werror -std=c17 -lpthread $^ -o $@