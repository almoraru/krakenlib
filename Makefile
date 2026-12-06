# ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; #
#                                                                              #
#                        ______                                                #
#                     .-"      "-.                                             #
#                    /            \                                          #
#        _          |              |          _                                #
#       ( \         |,  .-.  .-.  ,|         / )                               #
#        > "=._     | )(__/  \__)( |     _.=" <                                #
#       (_/"=._"=._ |/     /\     \| _.="_.="\_)                               #
#              "=._ (_     ^^     _)"_.="                                      #
#                  "=\__|IIIIII|__/="                                          #
#                 _.="| \IIIIII/ |"=._                                         #
#       _     _.="_.="\          /"=._"=._     _                              #
#      ( \_.="_.="     `--------`     "=._"=._/ )                              #
#       > _.="                            "=._ <                               #
#      (_/                                    \_)                              #
#                                                                              #
#      Filename: Makefile                                                      #
#      By: espadara <espadara@pirate.capn.gg>                                  #
#                                                                              #
# ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; #
#
# 🐙 KRAKENLIB BUILD SYSTEM — HOW IT WORKS 🐙
#
#   The library is split into four modules under srcs/:
#
#     srcs/core/    ⚓ sea_* string / memory / list / arena utilities
#     srcs/printf/  🖨️  sea_printf — buffered formatted output
#     srcs/gnl/     📖 sea_get_line — buffered line reader
#     srcs/malloc/  💾 sea_malloc/free/realloc/calloc — slab + tcache allocator
#
#   Build pipeline (what `make` does):
#
#     srcs/**/*.c  ──►  objs/**/*.o  ──►  krakenlib.a   (static library, default)
#                          │                    libkraken.so (via `make shared`)
#                          ▼
#              each .c compiles with $(FLAGS) and -I includes,
#              and emits a .d dependency file (-MMD -MP) so header edits
#              trigger the right recompiles automatically.
#
#   Tests live in tests/ and link against krakenlib.a. Each test-xxx target
#   builds one test binary from its .c file and runs it. test-all runs every
#   module test plus the assertion-based regression suite (test_regression),
#   which checks every function against expected results.
#
#   Quick reference:  make help
#
# ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; #

# ============================================================================ #
#                              CONFIGURATION                                   #
# ============================================================================ #

# 🐙 Compiler and tools
CC      = gcc
AR      = ar rcs
RM      = rm -rf

# ⚓ Flags explained:
#   -Wall -Wextra -Werror  all warnings on, warnings are fatal (clean code only)
#   -O3 -march=native       max optimization, tuned for the build machine's CPU
#   -msse2                 baseline x86-64 SIMD level
#   -fPIC                  position-independent code (needed for the .so)
#   -g                     debug symbols
#   -MMD -MP               auto-generate .d dependency files (see -include below)
FLAGS = -Wall -Wextra -Werror -O3 -march=native -msse2 -fPIC -g -MMD -MP

# 📦 What we produce
NAME     = krakenlib.a     # static library (default target)
NAME_SO  = libkraken.so    # shared library (make shared)

# 📂 Layout
SRCS_PATH = srcs/
OBJ_PATH  = objs/
INC       = -I ./includes
TEST_DIR  = tests/

# 🎨 Terminal colors for the pirate-grade output
GREEN   = \033[0;32m
BLUE    = \033[0;34m
CYAN    = \033[0;36m
YELLOW  = \033[0;33m
RED     = \033[0;31m
MAGENTA = \033[0;35m
NC      = \033[0m

# ============================================================================ #
#                          SOURCES (auto-discovered)                           #
# ============================================================================ #
# Every module is just a wildcard over its directory — drop a .c file into
# srcs/<module>/ and it is built automatically. No lists to maintain.

CORE_SRCS    = $(wildcard $(SRCS_PATH)core/*.c)
PRINTF_SRCS  = $(wildcard $(SRCS_PATH)printf/*.c)
GNL_SRCS     = $(wildcard $(SRCS_PATH)gnl/*.c)
MALLOC_SRCS  = $(wildcard $(SRCS_PATH)malloc/*.c)

ALL_SRCS = $(CORE_SRCS) $(PRINTF_SRCS) $(GNL_SRCS) $(MALLOC_SRCS)
# Mirror the srcs/ tree into objs/:  srcs/core/sea_strlen.c -> objs/core/sea_strlen.o
ALL_OBJS = $(patsubst $(SRCS_PATH)%.c,$(OBJ_PATH)%.o,$(ALL_SRCS))

# ============================================================================ #
#                          TESTS                                               #
# ============================================================================ #
# One test binary per module, plus test_runner (quick smoke test) and
# test_regression (the assertion suite checking every function).

TEST_SEALIB     = $(TEST_DIR)test_sealib.c
TEST_ARENA      = $(TEST_DIR)test_arena.c
TEST_PRINTF     = $(TEST_DIR)test_printf.c
TEST_GNL        = $(TEST_DIR)test_gnl.c
TEST_MALLOC     = $(TEST_DIR)test_malloc.c
TEST_ALL        = $(TEST_DIR)test_all.c
TEST_REGRESSION = $(TEST_DIR)test_regression.c

TEST_SEALIB_BIN     = test_sealib
TEST_ARENA_BIN      = test_arena
TEST_PRINTF_BIN     = test_printf
TEST_GNL_BIN        = test_gnl
TEST_MALLOC_BIN     = test_malloc
TEST_ALL_BIN        = test_runner
TEST_REGRESSION_BIN = test_regression

# Libraries the tests link against: -lbsd (strlcpy/strlcat), -lm, -lpthread
TEST_LIBS = -lbsd -lm -lpthread

# ============================================================================ #
#                          BUILD RULES                                         #
# ============================================================================ #

# Default target: print the banner, then build the static library
all: banner $(NAME)
	@echo -e "$(GREEN)⚓ Krakenlib is ready to unleash! 🐙$(NC)"

# 🐙 The kraken banner
banner:
	@echo -e "$(CYAN)"
	@echo -e "                       ______"
	@echo -e "                    .-\"      \"-."
	@echo -e "                   /            \\"
	@echo -e "       _          |              |          _"
	@echo -e "      ( \\         |,  .-.  .-.  ,|         / )"
	@echo -e "       > \"=._     | )(__/  \\__)( |     _.=\" <"
	@echo -e "      (_/\"=._\"=._ |/     /\\     \\| _.=\"_.=\"\\_)"
	@echo -e "             \"=._ (_     ^^     _)\"_.=\""
	@echo -e "                 \"=\\__|IIIIII|__/=\""
	@echo -e "                _.=\"| \\IIIIII/ |\"=._"
	@echo -e "      _     _.=\"_.=\"\\          /\"=._\"=._     _"
	@echo -e "     ( \\_.=\"_.=\"     \`--------\`     \"=._\"=._/ )"
	@echo -e "      > _.=\"                            \"=._ <"
	@echo -e "     (_/                                    \\_)"
	@echo -e ""
	@echo -e "          🐙 KRAKENLIB v2.0.0 🏴‍☠️"
	@echo -e "       \"Release the Kraken!\""
	@echo -e "$(NC)"

# 📚 Archive all objects into the static library
$(NAME): $(ALL_OBJS)
	@echo -e "$(MAGENTA)📚 Archiving krakenlib...$(NC)"
	@$(AR) $(NAME) $(ALL_OBJS)
	@echo -e "$(GREEN)✅ Static library '$(NAME)' created!$(NC)"

# 🔗 Link all objects into the shared library
$(NAME_SO): $(ALL_OBJS)
	@echo -e "$(MAGENTA)🔗 Creating shared library...$(NC)"
	@$(CC) -shared -o $(NAME_SO) $(ALL_OBJS) -lm -lpthread
	@echo -e "$(GREEN)✅ Shared library '$(NAME_SO)' created!$(NC)"

# ⚡ Pattern rule: one .o per .c, mirroring the directory tree into objs/
$(OBJ_PATH)%.o: $(SRCS_PATH)%.c
	@mkdir -p $(dir $@)
	@echo -e "$(YELLOW)⚡ Compiling: $(notdir $<)$(NC)"
	@$(CC) $(FLAGS) $(INC) -c $< -o $@

# 📎 Pull in the auto-generated .d files so editing a header rebuilds
#    every object that includes it (this is what -MMD -MP is for)
-include $(ALL_OBJS:.o=.d)

shared: $(NAME_SO)

# 🧹 Housekeeping
clean:
	@$(RM) $(OBJ_PATH)
	@echo -e "$(RED)🗑️  Object files cleaned.$(NC)"

fclean: clean
	@$(RM) $(NAME) $(NAME_SO)
	@$(RM) $(TEST_SEALIB_BIN) $(TEST_ARENA_BIN) $(TEST_PRINTF_BIN) $(TEST_GNL_BIN) $(TEST_MALLOC_BIN) $(TEST_ALL_BIN) $(TEST_REGRESSION_BIN) $(DEMO_BIN)
	@echo -e "$(RED)🗑️  All build artifacts removed.$(NC)"

re: fclean all

# ============================================================================ #
#                          TEST TARGETS                                        #
# ============================================================================ #
# Pattern: each test-xxx target compiles its tests/*.c against krakenlib.a
# and runs the resulting binary. A failing test exits non-zero and stops make.

# Quick smoke test
test: all
	@echo -e "$(BLUE)🧪 Compiling quick test suite...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_ALL) $(NAME) $(TEST_LIBS) -o $(TEST_ALL_BIN)
	@echo -e "$(GREEN)▶️  Running quick tests...$(NC)"
	@./$(TEST_ALL_BIN)
	@echo -e "$(GREEN)✅ Quick tests complete!$(NC)"

# 🎭 Demo: build and run tests/demo.c — shows off the functions working
DEMO_SRC = $(TEST_DIR)demo.c
DEMO_BIN = demo
demo: all
	@echo -e "$(BLUE)🎭 Compiling the kraken demo...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(DEMO_SRC) $(NAME) $(TEST_LIBS) -o $(DEMO_BIN)
	@./$(DEMO_BIN)

# Full suite: every module test + the regression suite
test-all: all test-sealib test-arena test-printf test-gnl test-malloc test-regression
	@echo -e "$(GREEN)"
	@echo -e "🐙 ============================================== 🐙"
	@echo -e "       🎉 ALL KRAKENLIB TESTS PASSED! 🎉"
	@echo -e "       The Kraken has been fully tested!"
	@echo -e "🐙 ============================================== 🐙"
	@echo -e "$(NC)"

test-sealib: all
	@echo -e "$(BLUE)🔧 Testing Core Module (sealib)...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_SEALIB) $(NAME) -lbsd -lm -o $(TEST_SEALIB_BIN)
	@./$(TEST_SEALIB_BIN)
	@echo -e "$(GREEN)✅ Core module tests passed!$(NC)"
	@echo ""

test-arena: all
	@echo -e "$(BLUE)🏟️  Testing Arena Allocator...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_ARENA) $(NAME) -lbsd -lm -o $(TEST_ARENA_BIN)
	@./$(TEST_ARENA_BIN)
	@echo -e "$(GREEN)✅ Arena allocator tests passed!$(NC)"
	@echo ""

test-printf: all
	@echo -e "$(BLUE)🖨️  Testing Printf Module...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_PRINTF) $(NAME) -lbsd -lm -o $(TEST_PRINTF_BIN)
	@./$(TEST_PRINTF_BIN)
	@echo -e "$(GREEN)✅ Printf module tests passed!$(NC)"
	@echo ""

test-gnl: all
	@echo -e "$(BLUE)📖 Testing Get Next Line...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_GNL) $(NAME) -lbsd -lm -o $(TEST_GNL_BIN)
	@./$(TEST_GNL_BIN)
	@echo -e "$(GREEN)✅ Get Next Line tests passed!$(NC)"
	@echo ""

test-malloc: all
	@echo -e "$(BLUE)💾 Testing Malloc Module...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_MALLOC) $(NAME) $(TEST_LIBS) -o $(TEST_MALLOC_BIN)
	@./$(TEST_MALLOC_BIN)
	@echo -e "$(GREEN)✅ Malloc module tests passed!$(NC)"
	@echo ""

# 🛡️ Assertion-based regression suite — checks every function's result
test-regression: all
	@echo -e "$(BLUE)🛡️  Running regression suite...$(NC)"
	@$(CC) $(FLAGS) $(INC) $(TEST_REGRESSION) $(NAME) $(TEST_LIBS) -o $(TEST_REGRESSION_BIN)
	@./$(TEST_REGRESSION_BIN)
	@echo -e "$(GREEN)✅ Regression suite passed!$(NC)"

# ============================================================================ #
#                          HELP                                                #
# ============================================================================ #

help:
	@echo -e "$(CYAN)🐙 KRAKENLIB MAKEFILE HELP 🐙$(NC)"
	@echo -e ""
	@echo -e "$(YELLOW)Build:$(NC)"
	@echo -e "  make              - Build krakenlib.a (static library)"
	@echo -e "  make shared       - Build libkraken.so (shared library)"
	@echo -e "  make clean        - Remove object files (objs/)"
	@echo -e "  make fclean       - Remove libraries and test binaries too"
	@echo -e "  make re           - fclean + all (full rebuild)"
	@echo -e ""
	@echo -e "$(YELLOW)Test:$(NC)"
	@echo -e "  make demo         - Show off all the functions working (prints results)"
	@echo -e "  make test         - Quick smoke test"
	@echo -e "  make test-all     - All module tests + regression suite"
	@echo -e "  make test-regression - Assertion suite only"
	@echo -e "  make test-sealib  - Core utilities (string/memory/list/arena)"
	@echo -e "  make test-arena   - Arena allocator"
	@echo -e "  make test-printf  - sea_printf"
	@echo -e "  make test-gnl     - sea_get_line"
	@echo -e "  make test-malloc  - sea_malloc/free/realloc/calloc"
	@echo -e ""
	@echo -e "$(YELLOW)How it works:$(NC)"
	@echo -e "  srcs/<module>/*.c -> objs/<module>/*.o -> krakenlib.a"
	@echo -e "  New .c file in a module dir is picked up automatically."
	@echo -e "  Header edits rebuild dependents via auto-generated .d files."
	@echo -e ""
	@echo -e "$(CYAN)⚓ Release the Kraken! ⚓$(NC)"

.PHONY: all clean fclean re test demo test-all test-sealib test-arena test-printf test-gnl test-malloc test-regression shared banner help
