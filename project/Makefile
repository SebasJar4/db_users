
CC = gcc
AR = ar

LIBS_DIR = libs
LIBS = $(LIBS_DIR)/build/master.a

INCLUDE = -Iinclude \
         -I$(LIBS_DIR)/lib_basic_inputs/include \
         -I$(LIBS_DIR)/lib_hash/include \
         -I$(LIBS_DIR)/lib_input_string/include

CFLAGS = -Wall -Wextra $(INCLUDE)

SRC_DIR = src
BUILD_DIR = build


TARGET = $(BUILD_DIR)/app

SRCS = $(SRC_DIR)/app.c \
			 $(SRC_DIR)/get_stdin_user.c \
			 $(SRC_DIR)/get_stdin_student.c 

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
	$(TARGET)
clean:
	rm -rf $(BUILD_DIR)
	$(MAKE) -C $(LIBS_DIR) clean
