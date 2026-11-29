SHELL := /bin/bash

NAME = lib_hash.a

CC = clang
AR = ar

CFLAGS = -Wall -Wextra -Werror -std=c17

SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

SRC = $(SRC_DIR)/hash.c \
			$(SRC_DIR)/hash_utils.c

OBJ = $(SRC:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

#=================
# Reglas
#=================

all:
	@err_file=$$(mktemp); \
	if $(MAKE) -s build-lib 2> "$$err_file"; then \
		printf "Libreria %s ✅\n" "$(NAME)"; \
	else \
		printf "Libreria %s x\n" "$(NAME)"; \
		cat "$$err_file"; \
		rm -f "$$err_file"; \
		exit 1; \
	fi; \
	rm -f "$$err_file"

debug:
	@$(MAKE) fclean
	@$(MAKE) CFLAGS="$(CFLAGS) -g -O0 -DDEBUG" all

build-lib: $(BUILD_DIR)/$(NAME)

$(BUILD_DIR):
	@mkdir -p $@

$(BUILD_DIR)/$(NAME): $(OBJ) | $(BUILD_DIR)
	@$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	@$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -c $< -o $@

#=================
# Ejemplo
#=================

example: $(EXAMPLE)

$(EXAMPLE): $(MAIN) $(BUILD_DIR)/$(NAME)
	@$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) $(MAIN) $(BUILD_DIR)/$(NAME) -o $@

#=================
# Limpieza
#=================

clean:
	@rm -f $(BUILD_DIR)/*.o

fclean:
	@rm -rf $(BUILD_DIR)

re: fclean all

.PHONY: all debug build-lib example clean fclean re