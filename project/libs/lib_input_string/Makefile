SHELL := /bin/bash

NAME := lib_input_string.a

CC := clang
AR := ar
ARFLAGS := rcs

CFLAGS := -Wall -Wextra -Werror -std=c17
CPPFLAGS := -Iinclude -Isrc

SRC_DIR := src
INC_DIR := include
BUILD_DIR := build

SRC := $(SRC_DIR)/input_string.c \
			 $(SRC_DIR)/general_input_functions.c
			 
OBJ := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRC))

LIB := $(BUILD_DIR)/$(NAME)

# Example
EXAMPLE_SRC := example.c
EXAMPLE_OBJ := $(BUILD_DIR)/example.o
EXAMPLE_BIN := $(BUILD_DIR)/example.out

#=================
# Reglas principales
#=================

all: $(LIB)
	@printf "Libreria %s ✅\n" "$(NAME)"

debug:
	@$(MAKE) fclean
	@$(MAKE) CFLAGS="$(CFLAGS) -g -O0 -DDEBUG" all

build-lib: $(LIB)

$(BUILD_DIR):
	@mkdir -p $@

#=================
# Biblioteca
#=================

$(LIB): $(OBJ) | $(BUILD_DIR)
	@rm -f $@
	@$(AR) $(ARFLAGS) $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

#=================
# Example
#=================

example: $(EXAMPLE_BIN)
	@printf "Ejemplo compilado correctamente ✅\n"

$(EXAMPLE_OBJ): $(EXAMPLE_SRC) | $(BUILD_DIR)
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(EXAMPLE_BIN): $(EXAMPLE_OBJ) $(LIB)
	@$(CC) $(CFLAGS) $^ -o $@

#=================
# Tests
#=================

test: $(EXAMPLE_BIN)
	@./$(EXAMPLE_BIN)

#=================
# Limpieza
#=================

clean:
	@rm -f $(BUILD_DIR)/*.o

fclean:
	@rm -rf $(BUILD_DIR)

re:
	@$(MAKE) fclean
	@$(MAKE) all

.PHONY: all debug build-lib example test clean fclean re