
NAME = libhash.a

CC = clang
AR = ar

CFLAGS = -Wall -Wextra -Werror -std=c17

SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

SRC = \
	$(SRC_DIR)/hash.c \
	$(SRC_DIR)/hash_utils.c

OBJ = $(SRC:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

MAIN = main.c
EXAMPLE = $(BUILD_DIR)/example.out

#=================
#       Reglas
#=================

all: $(BUILD_DIR)/$(NAME)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/$(NAME): $(OBJ) | $(BUILD_DIR)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) -c $< -o $@

#=================
#     Ejemplo
#=================

example: $(EXAMPLE)

$(EXAMPLE): $(MAIN) $(BUILD_DIR)/$(NAME)
	$(CC) $(CFLAGS) -I$(INC_DIR) -I$(SRC_DIR) $(MAIN) $(BUILD_DIR)/$(NAME) -o $@

#=================
#     Limpieza
#=================

clean:
	rm -f $(BUILD_DIR)/*.o

fclean:
	rm -rf $(BUILD_DIR)

re: fclean all

.PHONY: all example clean fclean re
