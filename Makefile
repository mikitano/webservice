# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2026/11/14 10:57:02 by namatias          #+#    #+#              #
#    Updated: 2026/12/02 14:39:16 by namatias         ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

################################################################################
#                       FLAGS AND VARIABLES TO COMPILE                         #
################################################################################

NAME	= webserv

CPP			= c++
CPPFLAGS	= -Wall -Wextra -Werror -std=c++98

# Gera arquivos .d durante a compilação, listando as dependências (headers)
# de cada .cpp utilizado
# -MP cria regras auxiliares para evitar erros quando um header é removido
DEPFLAGS	= -MMD -MP

OBJ_DIR = ./obj/
INC_DIR = ./include/
SRC_DIR = ./src/

INCLUDES = -I$(INC_DIR)

SRC_FILES = 	main.cpp \
				network/SocketServer.cpp \
				utils/Logger.cpp \
				utils/Utils.cpp \

SRCS 		= $(addprefix $(SRC_DIR), $(SRC_FILES))
OBJS		= $(addprefix $(OBJ_DIR), $(SRC_FILES:.cpp=.o))

################################################################################
#                       TESTES DAS CLASSES (src/tests/)                        #
################################################################################
# make test_socket -> testa apenas o socketServer (./test_socket)
# make test_loop    -> testa só o LoopingEvent   (./test_loop)
# make test_client  -> testa só o Client         (./test_client)
# make test_server  -> roda o Server com config mock (./test_server)

TEST_SOCKET			= test_socket
TEST_LOOP			= test_loop
TEST_CLIENT			= test_client
TEST_SERVER			= test_server

PORT1				= "" 4242
PORT2				= 127.0.0.1 4243

TEST_SOCKET_ARGS	= $(PORT1) $(PORT2)
TEST_SERVER_ARGS	= $(PORT1) $(PORT2)

OBJS_TEST_LOOP		= $(OBJ_DIR)tests/test_loopingevent.o \
					  $(OBJ_DIR)network/LoopingEvent.o \
					  $(OBJ_DIR)utils/Logger.o

OBJS_TEST_CLIENT	= $(OBJ_DIR)tests/test_client.o \
					  $(OBJ_DIR)network/Client.o \
					  $(OBJ_DIR)network/ClientInfo.o \
					  $(OBJ_DIR)network/SocketServer.o \
					  $(OBJ_DIR)utils/Utils.o \
					  $(OBJ_DIR)utils/Logger.o

OBJS_TEST_SOCKET	= $(OBJ_DIR)tests/test_socketserver.o \
					  $(OBJ_DIR)network/SocketServer.o \
					  $(OBJ_DIR)utils/Utils.o \
					  $(OBJ_DIR)utils/Logger.o

OBJS_TEST_SERVER	= $(OBJ_DIR)tests/test_server.o \
					  $(OBJ_DIR)network/Server.o \
					  $(OBJ_DIR)network/LoopingEvent.o \
					  $(OBJ_DIR)network/Client.o \
					  $(OBJ_DIR)network/ClientInfo.o \
					  $(OBJ_DIR)network/SocketServer.o \
					  $(OBJ_DIR)network/Signal.o \
					  $(OBJ_DIR)utils/Logger.o \
					  $(OBJ_DIR)utils/Utils.o \
					  $(OBJ_DIR)config/model/Config.o \
					  $(OBJ_DIR)config/model/ServerConfig.o \
					  $(OBJ_DIR)config/model/LocationConfig.o


DEPS = $(OBJS:.o=.d) \
	   $(OBJS_TEST_LOOP:.o=.d) \
	   $(OBJS_TEST_CLIENT:.o=.d) \
	   $(OBJS_TEST_SOCKET:.o=.d) \
	   $(OBJS_TEST_SERVER:.o=.d)

################################################################################
#                              VALGRIND FLAGS                                  #
################################################################################

VALGRIND		= valgrind

VALGRIND_FLAGS	= --leak-check=full \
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
#                                 RULES		                                   #
################################################################################

all: $(NAME)

$(NAME): $(OBJS)
	@$(CPP) $(CPPFLAGS) $(OBJS) -o $(NAME)
	@echo "[$(GREEN)OK$(RESET)] $(NAME) COMPILED!"

$(OBJ_DIR)%.o: $(SRC_DIR)%.cpp
	@mkdir -p $(dir $@)
	@$(CPP) $(CPPFLAGS) $(DEPFLAGS) $(INCLUDES) -c $< -o $@
	@echo "[$(GREEN)OK$(RESET)] OBJS COMPILED $<"

# Teste LoopingEvent
$(TEST_LOOP): $(OBJS_TEST_LOOP)
	@$(CPP) $(CPPFLAGS) $(OBJS_TEST_LOOP) -o $(TEST_LOOP)
	@echo "[$(GREEN)OK$(RESET)] $(TEST_LOOP) COMPILED!"


# Teste Client
$(TEST_CLIENT): $(OBJS_TEST_CLIENT)
	@$(CPP) $(CPPFLAGS) $(OBJS_TEST_CLIENT) -o $(TEST_CLIENT)
	@echo "[$(GREEN)OK$(RESET)] $(TEST_CLIENT) COMPILED!"


# Teste SocketServer
$(TEST_SOCKET): $(OBJS_TEST_SOCKET)
	@$(CPP) $(CPPFLAGS) $(OBJS_TEST_SOCKET) -o $(TEST_SOCKET)
	@echo "[$(GREEN)OK$(RESET)] $(TEST_SOCKET) COMPILED!"


# Teste Server
$(TEST_SERVER): $(OBJS_TEST_SERVER)
	@$(CPP) $(CPPFLAGS) $(OBJS_TEST_SERVER) -o $(TEST_SERVER)
	@echo "[$(GREEN)OK$(RESET)] $(TEST_SERVER) COMPILED!"

################################################################################
#                           VALGRIND - TESTES INDIVIDUAIS                      #
################################################################################

val_webserv: $(NAME)
	@echo "Running SocketServer main test..."
	@$(VALGRIND) $(VALGRIND_FLAGS) ./$(NAME) $(TEST_SOCKET_ARGS)


val_loop: $(TEST_LOOP)
	@echo "Running LoopingEvent tests..."
	@$(VALGRIND) $(VALGRIND_FLAGS) ./$(TEST_LOOP)


val_client: $(TEST_CLIENT)
	@echo "Running Client tests..."
	@$(VALGRIND) $(VALGRIND_FLAGS) ./$(TEST_CLIENT)


val_socket: $(TEST_SOCKET)
	@echo "Running SocketServer tests..."
	@$(VALGRIND) $(VALGRIND_FLAGS) ./$(TEST_SOCKET)


val_server: $(TEST_SERVER)
	@echo "Running Server tests..."
	@$(VALGRIND) $(VALGRIND_FLAGS) ./$(TEST_SERVER) $(TEST_SERVER_ARGS)

################################################################################
#                            VALGRIND - TODOS OS TESTES                        #
################################################################################

val: $(NAME) $(TEST_SOCKET) $(TEST_LOOP) $(TEST_CLIENT) $(TEST_SERVER)
	@$(MAKE) --no-print-directory val_webserv
	@$(MAKE) --no-print-directory val_socket
	@$(MAKE) --no-print-directory val_loop
	@$(MAKE) --no-print-directory val_client
	@$(MAKE) --no-print-directory val_server

################################################################################
#                              CLEAN AND REBUILD                               #
################################################################################

clean:
	@rm -rf $(OBJ_DIR)
	@echo "[$(GREEN)OK$(RESET)] FILES CLEAR!"

fclean: clean
	@rm -f $(NAME) $(TEST_SOCKET) $(TEST_LOOP) $(TEST_CLIENT) $(TEST_SERVER)
	@echo "[$(GREEN)OK$(RESET)] ALL CLEAR!"

re: fclean all

################################################################################
#                              HEADER DEPENDENCIES                             #
################################################################################

# Regra auxiliar de compilação por isso nao é considerado uma flag de compilação
# Permite que o Make identifique alterações nos headers e recompile
# apenas os .o afetados, sem precisar executar make re
-include $(DEPS)

################################################################################
#                                   PHONY                                      #
################################################################################

.PHONY: all clean fclean re val val_web val_socket val_loop val_client val_server
