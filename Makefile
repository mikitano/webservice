# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/11/14 10:57:02 by namatias          #+#    #+#              #
#    Updated: 2026/12/02 16:28:13 by namatias         ###   ########.fr        #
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

OBJ_DIR = ./obj/
INC_DIR = ./include/
SRC_DIR = ./src/

################################################################################
#                              SOURCE FILES                                    #
################################################################################

NETWORK_FILES = network/Client.cpp \
                network/ClientInfo.cpp \
                network/LoopingEvent.cpp \
                network/Server.cpp \
                network/SocketServer.cpp \
                network/Signal.cpp

UTILS_FILES = utils/Logger.cpp \
              utils/Utils.cpp

HTTP_FILES = http/HttpRequest.cpp \
             http/HttpResponse.cpp \
             http/HttpSession.cpp \
             http/MimeTypes.cpp \
             http/MultipartParser.cpp \
             http/RequestHandler.cpp

CGI_FILES = cgi/CgiAdapter.cpp \
            cgi/CgiEnv.cpp \
            cgi/CgiHandler.cpp \
            cgi/CgiOutputParser.cpp \
            cgi/PathResolver.cpp

CONFIG_FILES = config/lexer/Lexer.cpp \
               config/lexer/Token.cpp \
               config/model/Config.cpp \
               config/model/LocationConfig.cpp \
               config/model/ServerConfig.cpp

SRC_FILES = main.cpp \
            $(CONFIG_FILES) \
            $(NETWORK_FILES) \
            $(UTILS_FILES) \
#             $(HTTP_FILES)
#             $(CGI_FILES)

SRCS = $(addprefix $(SRC_DIR), $(SRC_FILES))
OBJS = $(addprefix $(OBJ_DIR), $(SRC_FILES:.cpp=.o))
DEPS = $(OBJS:.o=.d)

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

# Compile source files and generate dependency files
$(OBJ_DIR)%.o: $(SRC_DIR)%.cpp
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