
CC = gcc
AR = ar

CFLAGS = -Wall -Wextra -Iinclude

SRC_DIR = src
BUILD_DIR = build

LIBS_DIR = libs
LIBS = $(LIBS_DIR)/build/master.a

TARGET = $(BUILD_DIR)/app

SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/app.c

OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

.PHONY: all clean libs

all: libs $(TARGET)

libs:
	$(MAKE) -C $(LIBS_DIR)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS) $(LIBS)
	$(CC) $(OBJS) $(LIBS) -o $(TARGET)

clean:
	rm -rf $(BUILD_DIR)
	$(MAKE) -C $(LIBS_DIR) clean
