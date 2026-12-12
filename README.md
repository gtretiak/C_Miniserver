# C_Miniserver
Simple server where clients can connect and exchange messages

## Compilation

You can compile both mini_serv and the test client with:

cc -Wall -Wextra -Werror mini_serv.c -o mini_serv
cc -Wall -Wextra -Werror client.c -o client

## Usage

You first need to start mini_serv on a given port, e.g.: ./mini_serv 8081

You can then connect with the test client on the same port as the server: ./client 8081.
You can type your message and press Enter and it will be sent to the server.
