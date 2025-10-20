CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = 

# Source files
PTP_SOURCES = ptp_net.c ptp_messages.c
MASTER_SOURCES = ptp_master.c $(PTP_SOURCES)
SLAVE_SOURCES = ptp_slave.c $(PTP_SOURCES)

# Executables
MASTER_EXEC = ptp_master
SLAVE_EXEC = ptp_slave

# Object files
MASTER_OBJECTS = $(MASTER_SOURCES:.c=.o)
SLAVE_OBJECTS = $(SLAVE_SOURCES:.c=.o)

.PHONY: all clean master slave

all: $(MASTER_EXEC) $(SLAVE_EXEC)

master: $(MASTER_EXEC)

slave: $(SLAVE_EXEC)

$(MASTER_EXEC): $(MASTER_OBJECTS)
	$(CC) $(MASTER_OBJECTS) -o $@ $(LDFLAGS)

$(SLAVE_EXEC): $(SLAVE_OBJECTS)
	$(CC) $(SLAVE_OBJECTS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(MASTER_OBJECTS) $(SLAVE_OBJECTS) $(MASTER_EXEC) $(SLAVE_EXEC)

install: all
	cp $(MASTER_EXEC) /usr/local/bin/
	cp $(SLAVE_EXEC) /usr/local/bin/

uninstall:
	rm -f /usr/local/bin/$(MASTER_EXEC) /usr/local/bin/$(SLAVE_EXEC)

