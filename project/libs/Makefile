# General para todas las libs


CC = gcc
AR = ar

LIBS = libhash

BUILD_DIR = build
MASTER_LIB = $(BUILD_DIR)/master.a

.PHONY: all clean $(LIBS)

all: $(MASTER_LIB)

$(LIBS):
	$(MAKE) -C $@ 

$(MASTER_LIB): $(LIBS)
	mkdir -p $(BUILD_DIR)
	rm -f $(MASTER_LIB)

	for lib in $(LIBS); do \
		for obj in $$lib/build/*.o; do \
			if [ -f "$$obj" ]; then \
				$(AR) rcs $(MASTER_LIB) "$$obj"; \
			fi; \
		done; \
	done

clean:
	for lib in $(LIBS); do \
		$(MAKE) -C $$lib clean; \
	done
	rm -rf $(BUILD_DIR)
