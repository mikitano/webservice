# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/11/14 10:57:02 by namatias          #+#    #+#              #
#    Updated: 2026/11/28 17:27:25 by namatias         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

################################################################################
#                       FLAGS AND VARIABLES TO COMPILE                         #
################################################################################

NAME		= webserv

CPP			= c++
CPPFLAGS	= -Wall -Wextra -Werror -std=c++98 -MMD -MP

OBJ_DIR		= ./obj/
INC_DIR		= ./include/
SRC_DIR		= ./src/

INCLUDES	= -I$(INC_DIR)

SRCS 		= $(addprefix $(SRC_DIR), $(SRC_FILES))
OBJS		= $(addprefix $(OBJ_DIR), $(SRC_FILES:.cpp=.o))
DEPS		= $(OBJS:.o=.d)

################################################################################
#                                   COLORS                                     #
################################################################################

NETWORK_FILES =	network/Client.cpp \
				network/ClientInfo.cpp \
				network/LoopingEvent.cpp \
				network/Server.cpp \
				network/SocketServer.cpp \
				network/Signal.cpp \

UTILS_FILES =	utils/Logger.cpp \
				utils/Utils.cpp

HTTP_FILES =	http/HttpRequest.cpp \
				http/HttpResponse.cpp \
				http/HttpSession.cpp \
				http/MimeTypes.cpp \
				http/MultipartParser.cpp \
				http/RequestHandler.cpp

CGI_FILES =		cgi/CgiAdapter.cpp \
				cgi/CgiEnv.cpp \
				cgi/CgiHandler.cpp \
				cgi/CgiOutputParser.cpp \
				cgi/PathResolver.cpp

CONFIG_FILES =	config/model/Config.cpp \
				config/model/LocationConfig.cpp \
				config/model/ServerConfig.cpp		

SRC_FILES =	main.cpp \
			$(NETWORK_FILES) \
			$(UTILS_FILES) \
			$(HTTP_FILES) \
			$(CGI_FILES) \
			$(CONFIG_FILES)

################################################################################
#                                   COLORS                                     #
################################################################################

GREEN = \033[0;32m
RESET = \033[0m

################################################################################
#                                 Functions                                    #
################################################################################

all: $(NAME)

$(NAME): $(OBJS)
	@$(CPP) $(CPPFLAGS) $(OBJS) -o $(NAME)
	@echo "[$(GREEN)OK$(RESET)] $(NAME) COMPILED!"

$(OBJ_DIR)%.o: $(SRC_DIR)%.cpp
	@mkdir -p $(dir $@)
	@$(CPP) $(CPPFLAGS) $(INCLUDES) -c $< -o $@
	@echo "[$(GREEN)OK$(RESET)] OBJS COMPILED $<"

clean:
	@rm -rf $(OBJ_DIR)
	@echo "[$(GREEN)OK$(RESET)] FILES CLEAR!"

fclean: clean
	@rm -f $(NAME)
	@echo "[$(GREEN)OK$(RESET)] ALL CLEAR!"

re: fclean all

val: re
	@valgrind 	--leak-check=full \
				--show-leak-kinds=all \
				--track-origins=yes \
				--track-fds=yes \
				--trace-children=yes \
				./${NAME}

# Copiar e colar no terminal para testes de valgrind personal
# valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --track-fds=yes --trace-children=yes

# Recompila os .o quando um .hpp mudar (arquivos .d gerados por -MMD)
-include $(DEPS)

.PHONY: all clean fclean re val
