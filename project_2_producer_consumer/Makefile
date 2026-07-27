CC = gcc
CFLAGS = -Wall -Wextra -std=gnu11 -O2
LDFLAGS = -pthread -lrt

INCLUDES = -I./include
SRC_DIR = src
OBJ_DIR = obj

# Sources
COMMON_SRCS = $(SRC_DIR)/buffer.c $(SRC_DIR)/ipc.c
PROD_SRCS = $(SRC_DIR)/producer.c $(COMMON_SRCS)
CONS_SRCS = $(SRC_DIR)/consumer.c $(COMMON_SRCS)

# Targets
PRODUCER = producer
CONSUMER = consumer

all: setup $(PRODUCER) $(CONSUMER)

setup:
	@mkdir -p $(OBJ_DIR)

$(PRODUCER):
	$(CC) $(CFLAGS) $(INCLUDES) -o $(PRODUCER) $(PROD_SRCS) $(LDFLAGS)

$(CONSUMER):
	$(CC) $(CFLAGS) $(INCLUDES) -o $(CONSUMER) $(CONS_SRCS) $(LDFLAGS)

clean:
	rm -rf $(PRODUCER) $(CONSUMER) $(OBJ_DIR)

.PHONY: all setup clean