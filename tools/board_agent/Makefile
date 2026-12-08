CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -std=c11

all: board_agent

board_agent: board_agent.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f board_agent
