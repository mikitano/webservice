# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/11/14 10:57:02 by namatias          #+#    #+#              #
#    Updated: 2026/12/02 17:39:00 by namatias         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

################################################################################
#                       FLAGS AND VARIABLES TO COMPILE                        #
################################################################################

NAME = webserv

CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98
CPPFLAGS = -I$(INC_DIR)
DEPFLAGS = -MMD -MP

OBJ_DIR = ./obj
INC_DIR = ./include
SRC_DIR = ./src

################################################################################
#                              SOURCE FILES                                    #
################################################################################

# Busca todos os arquivos .cpp recursivamente
# Apagar as linhas 35 e 36 quando o CGI estiver compilando
SRCS := $(shell find $(SRC_DIR) -type f -name "*.cpp" \
	! -path "$(SRC_DIR)/cgi/*" \
	! -path "$(SRC_DIR)/http/*")

# Mapeia os arquivos .cpp para seus respectivos .o
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

# Arquivos de dependências
DEPS := $(OBJS:.o=.d)

################################################################################
#                              CONFIGURATION                                   #
################################################################################

# Default configuration file. Can be overridden:
# make val CONFIG_FILE=path/to/config.conf

CONFIG_FILE ?= server.conf

################################################################################
#                                   VALGRIND                                   #
################################################################################

VALGRIND = valgrind

VALGRIND_FLAGS = --leak-check=full \
                 --show-leak-kinds=all \
                 --track-origins=yes \
                 --track-fds=yes \
                 --trace-children=yes

################################################################################
#                                   COLORS                                     #
################################################################################

GREEN = \033[0;32m
RESET = \033[0m

################################################################################
#                                   RULES                                      #
################################################################################

all: $(NAME)

$(NAME): $(OBJS)
	@$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
	@echo "[$(GREEN)OK$(RESET)] $(NAME) COMPILED!"

# Compila source files e gera os arquivos de dependencias
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	@$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DEPFLAGS) -c $< -o $@
	@echo "[$(GREEN)OK$(RESET)] OBJS COMPILED $<"

################################################################################
#                                   VALGRIND                                   #
################################################################################

val: $(NAME)
	@echo "Running Webserv with Valgrind..."
	@$(VALGRIND) $(VALGRIND_FLAGS) ./$(NAME) $(CONFIG_FILE)

################################################################################
#                              CLEAN AND REBUILD                              #
################################################################################

clean:
	@rm -rf $(OBJ_DIR)
	@echo "[$(GREEN)OK$(RESET)] FILES CLEAR!"

fclean: clean
	@rm -f $(NAME)
	@echo "[$(GREEN)OK$(RESET)] ALL CLEAR!"

re: fclean all

################################################################################
#                              HEADER DEPENDENCIES                            #
################################################################################

# Load .d files so Make can detect header changes and recompile
# only the affected object files.
-include $(DEPS)

################################################################################
#                                   PHONY                                      #
################################################################################

.PHONY: all clean fclean re val