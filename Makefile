NAME = mini_server 
FLAGS = -Wall -Wextra -Werror -g
SRC = main.c
NAME2 = addons/client
SRC2 = addons/client.c
OBJ = $(addprefix ./, $(SRC:%.c=%.o))
OBJ2 = $(addprefix ./, $(SRC:%.c=%.o))

all: $(NAME) server

$(NAME): $(OBJ)
	@cc $(OBJ) -o $(NAME)

%.o:%.c
	@cc $(FLAGS) -c $< -o $@

.PHONY: server client test_python test_shell test_bulk clean fclean re

server: $(OBJ)
	@cc $(OBJ) -o $(NAME)
	@echo "Server created.\n"
	@echo "1. Run it with a port number as an argument, e.g.:\n	<./mini_server 9085>"
	@echo "Alternatively, run it with a python script:\n	<make test_python>\n"
	@echo "2. Build a client program too (in a separate terminal session):	<make client>"
	@echo "Then run the client with the same port, e.g.:\n	<./addons/client 9085> OR <nc 127.0.0.1 9085>"
	@echo "Run another client to share messages."
	@echo "Alternatively, run without connecting:	<printf 'abc' | nc -N 127.0.0.1 9085>\n"
	@echo "3. Run the tests, as well:\n	<make test_shell>\n	<make test_bulk>"

client: $(OBJ2)
	@cc $(OBJ2) -o $(NAME2)

test_python:
	python3 addons/server.py main.c

test_shell:
	@chmod u+x ./addons/test.sh
	./addons/test.sh

test_bulk:
	@chmod u+x ./addons/test100.sh
	./addons/test100.sh

clean:
	@rm -rf $(OBJ) $(OBJ2)
	@echo "Objects removed"

fclean: clean
	@rm -rf $(NAME) $(NAME2)
	@rm -rf *.log
	@echo "Programs removed"

re: fclean all
