CC = gcc
AR = ar

LIBS_DIR = libs
LIBS = $(LIBS_DIR)/build/master.a

INCLUDE = -Iinclude \
          -I$(LIBS_DIR)/lib_basic_inputs/include \
          -I$(LIBS_DIR)/lib_hash/include \
          -I$(LIBS_DIR)/lib_input_string/include

BASE_CFLAGS = -Wall -Wextra $(INCLUDE)
CFLAGS ?= $(BASE_CFLAGS) -O2

SRC_DIR = src
BUILD_DIR = build

TARGET = $(BUILD_DIR)/app

SRCS = $(SRC_DIR)/app.c \
       $(SRC_DIR)/get_stdin_user.c \
       $(SRC_DIR)/get_stdin_student.c \
       $(SRC_DIR)/user.c \
       $(SRC_DIR)/utils.c \
			 $(SRC_DIR)/admin.c \
       $(SRC_DIR)/save_info.c \
       $(SRC_DIR)/notas.c \
			 $(SRC_DIR)/student_profile.c \
			 $(SRC_DIR)/administrator_profile.c \
			 $(SRC_DIR)/professor_profile.c \
			 $(SRC_DIR)/professor_students.c \
			 $(SRC_DIR)/professor.c \
			 $(SRC_DIR)/student.c \
			 $(SRC_DIR)/session.c \
			 $(SRC_DIR)/recover_info.c \
			 $(SRC_DIR)/login.c

OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

.PHONY: all debug clean libs libs-debug valgrind

all: libs $(TARGET)

libs:
	$(MAKE) -C $(LIBS_DIR)

libs-debug:
	$(MAKE) -C $(LIBS_DIR) debug

debug: CFLAGS = $(BASE_CFLAGS) -g -O0 -DDEBUG
debug: clean libs-debug
	$(MAKE) CFLAGS="$(BASE_CFLAGS) -g -O0 -DDEBUG" $(TARGET)

$(LIBS):
	$(MAKE) -C $(LIBS_DIR)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS) $(LIBS)
	$(CC) $(CFLAGS) $(OBJS) $(LIBS) -o $(TARGET)
# gdb $(TARGET)

valgrind: all
	valgrind $(TARGET)

clean:
	rm -rf $(BUILD_DIR)
	$(MAKE) -C $(LIBS_DIR) clean