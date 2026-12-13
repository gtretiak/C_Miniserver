# C_Miniserver
Lightweight TCP server in C that:
- handles multiple simultaneous client connections using POSIX sockets and `select()`
- manages client lifecycle
- does dynamic buffering to handle fragmented TCP streams
- has message broadcasting implemented

## Compilation

You can compile both mini_serv and the test client with:

cc -Wall -Wextra -Werror mini_serv.c -o mini_serv
cc -Wall -Wextra -Werror client.c -o client

Another way is using Makefile. Run <make>

## Usage

1. You first need to start mini_serv on a given port, e.g.:
<./mini_serv 8081>

Alternatively, run it with a python script:
<make test_python>

2. Build a client program too (in a separate terminal session):
<make client>

Then run the client with the same port, e.g.:
<./addons/client 8081>
<nc 127.0.0.1 8081>

Run another client to share messages.
Alternatively, run without connecting:
<printf 'abc' | nc -N 127.0.0.1 8081>

3. You can type your message and press Enter: it will be sent to the server and broadcasted to other clients. 

4. To see partial lines joined, use:
<(printf 'ab'; sleep 1; printf 'cd\n') | nc -N 127.0.0.1 8081>
Your client.c partial mode does the same.

5. Run the tests, as well:
<make test_shell>
<make test_bulk>


