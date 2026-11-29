SHELL := /bin/bash

# General para todas las libs

CC = gcc
AR = ar

LIBS = lib_hash lib_basic_inputs lib_input_string

BUILD_DIR = build
MASTER_LIB = $(BUILD_DIR)/master.a

.PHONY: all debug clean build-master build-master-debug $(LIBS) $(addsuffix -debug,$(LIBS))

all:
	@err_file=$$(mktemp); \
	if $(MAKE) -s build-master 2> "$$err_file"; then \
		printf "Libreria %s ✅\n" "$(MASTER_LIB)"; \
	else \
		printf "Libreria %s x\n" "$(MASTER_LIB)"; \
		cat "$$err_file"; \
		rm -f "$$err_file"; \
		exit 1; \
	fi; \
	rm -f "$$err_file"

debug:
	@err_file=$$(mktemp); \
	if $(MAKE) -s build-master-debug 2> "$$err_file"; then \
		printf "Libreria %s (debug) ✅\n" "$(MASTER_LIB)"; \
	else \
		printf "Libreria %s (debug) x\n" "$(MASTER_LIB)"; \
		cat "$$err_file"; \
		rm -f "$$err_file"; \
		exit 1; \
	fi; \
	rm -f "$$err_file"

build-master: $(LIBS)
	mkdir -p $(BUILD_DIR)
	rm -f $(MASTER_LIB)
	for lib in $(LIBS); do \
		for obj in $$lib/build/*.o; do \
			if [ -f "$$obj" ]; then \
				$(AR) rcs $(MASTER_LIB) "$$obj"; \
			fi; \
		done; \
	done

build-master-debug: $(addsuffix -debug,$(LIBS))
	mkdir -p $(BUILD_DIR)
	rm -f $(MASTER_LIB)
	for lib in $(LIBS); do \
		for obj in $$lib/build/*.o; do \
			if [ -f "$$obj" ]; then \
				$(AR) rcs $(MASTER_LIB) "$$obj"; \
			fi; \
		done; \
	done

$(LIBS):
	$(MAKE) -C $@

%-debug:
	$(MAKE) -C $* debug

clean:
	for lib in $(LIBS); do \
		$(MAKE) -C $$lib clean; \
	done
	rm -rf $(BUILD_DIR)