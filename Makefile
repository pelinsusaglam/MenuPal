CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS += -Iinclude
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1

BUILD_DIR = build
SRC_DIR = src
TEST_DIR = tests

CORE_SRCS = $(SRC_DIR)/menu.c \
            $(SRC_DIR)/order_queue.c \
            $(SRC_DIR)/nav_stack.c \
            $(SRC_DIR)/payment_bst.c \
            $(SRC_DIR)/ui.c

CORE_OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(CORE_SRCS))
MAIN_OBJ  = $(BUILD_DIR)/main.o

TARGET    = $(BUILD_DIR)/menupal
TEST_BIN  = $(BUILD_DIR)/test_datastructures
SAN_BIN   = $(BUILD_DIR)/menupal_san
SAN_TEST  = $(BUILD_DIR)/test_datastructures_san

.PHONY: all run test sanitize clean help

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(TARGET): $(CORE_OBJS) $(MAIN_OBJ)
	$(CC) $(CFLAGS) $^ -o $@

run: $(TARGET)
	./$(TARGET)

$(TEST_BIN): $(TEST_DIR)/test_datastructures.c $(CORE_SRCS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@

test: $(TARGET) $(TEST_BIN)
	./$(TEST_BIN)
	@chmod +x $(TEST_DIR)/smoke_test.sh
	$(TEST_DIR)/smoke_test.sh ./$(TARGET)

sanitize: | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANFLAGS) $(SRC_DIR)/main.c $(CORE_SRCS) -o $(SAN_BIN)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SANFLAGS) $(TEST_DIR)/test_datastructures.c $(CORE_SRCS) -o $(SAN_TEST)
	./$(SAN_TEST)
	@chmod +x $(TEST_DIR)/smoke_test.sh
	$(TEST_DIR)/smoke_test.sh ./$(SAN_BIN)

clean:
	rm -rf $(BUILD_DIR)

help:
	@echo "MenuPal Build Targets:"
	@echo "  make          Build the MenuPal binary (build/menupal)"
	@echo "  make run      Build and launch MenuPal interactively"
	@echo "  make test     Run unit tests and CLI smoke test"
	@echo "  make sanitize Run unit & CLI tests with ASan + UBSan"
	@echo "  make clean    Remove build artifacts"
