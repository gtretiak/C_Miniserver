#include <string.h> // strlen, strcpy, strcat, memset, strstr, bzero
#include <unistd.h> // POSIX system calls: write, close
#include <stdlib.h> // malloc, calloc, realloc, free, exit, atoi
#include <stdio.h> // sprintf
#include <sys/select.h> // select, fd_set, FD_ZERO, FD_SET, FD_CLR and FD_ISSET
#include <sys/socket.h> // socket, bind, listen, accept, send, recv, sockaddr, AF_INET, SOCK_STREAM, socklen_t
#include <netinet/in.h> // struct sockaddr_in, htons, htonl - ALLOWED? TODO
#include <signal.h>

volatile sig_atomic_t	running = 1;

typedef struct s_client {
	int	id; // unique id;
	char	*msg; // received text (might be incomplete due to spliting the line by TCP among several recv calls)
}	t_client;

t_client	clients[FD_SETSIZE]; // array of clients indexed by fd; since it's global, internal data initialized to zero NULL for msg; select() supports simultaneously only fd numbers 4..1023 (out of the range means undefined behavior)

fd_set	readfds; // ready to read from
fd_set	writefds; // safe to write to
fd_set	allfds; // master list (listener + clients)
int	max_fd = 0; // needed by select() to iterate up
int	next_id = 0; // counter to be used for assigning client ids
char	read_buf[4096 + 1]; // max number of bytes read per one recv() + 1 for '\0'-terminator that recv() doesn't add
char	write_buf[64]; // for the prefix strings only ('server: ' or 'client %d: '); client string have no limit so they never use it

void	handler(int sig)
{
	(void)sig;
	running = 0;
}

void	terminate_with_error(char *msg)
{
	write(2, msg, strlen(msg));
	exit(1);
}

int	extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0; // output message (NULL on startup and stays NULL if nothing is extracted)
	if (*buf == 0) // buf is a pointer to the caller's char pointer. NULL means nothing was sent
		return (0);
	i = 0;
	while ((*buf)[i]) // iterating through a string
	{
		if ((*buf)[i] == '\n') // the end of the line
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (!newbuf)
				terminate_with_error("Fatal error\n");
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf; // old buffer is a message now - must be freed later!
			(*msg)[i + 1] = 0; // '\0'-terminator right after '\n'
			*buf = newbuf; // buf is updated, must be freed too (even if empty - "")
			return (1); // '1' means a line was found
		}
		i++;
	}
	return (0); // no new line, buf is untouched
}

char	*str_join(char *buf, char *add)
{
	char	*newbuf;
	int	len;

	if (!buf)
		len = 0; // NULL buffer
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (!newbuf)
		terminate_with_error("Fatal error\n");
	newbuf[0] = 0; // setting the first byte to '\0'-terminator to be protected from garbage value, so strcat has a valid end to append to
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

void	broadcast(int sender, int server, char *msg)
{
	for (int fd = 0; fd <= max_fd; fd++)
	{
		// if a socket within the set of sockets to write to...
		if (FD_ISSET(fd, &writefds) && fd != sender && fd != server)
			send(fd, msg, strlen(msg), MSG_NOSIGNAL);
		// writing to sockets with flag to suppress the SIGPIPE signal (when data is being sent to already closed socket)
	}
}

void	cleanup(int server)
{
	for (int fd = 0; fd <= max_fd; fd++)
	{
		if (FD_ISSET(fd, &allfds))
		{
			if (fd != server)
				free(clients[fd].msg);
			close(fd);
		}
	}
	FD_ZERO(&allfds);
}

int	main(int argc, char **argv)
{
	// 1. Argument checking
	if (argc != 2)
		terminate_with_error("Wrong number of arguments\n");

	// 2. Socket creation and verification
	// AF_INET means IPv4, SOCK_STREAM means TCP, and 0 picks the default protocol
	int	sockfd; // listening (server's) socket fd
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1)
		terminate_with_error("Fatal error\n");

	// 3. Deciding on IP address and PORT
	struct	sockaddr_in servaddr; // holds the server's IP and port
	bzero(&servaddr, sizeof(servaddr)); // initializing memory spot, needed for the server, with 0s, so that unused fields and paddings are 0
	servaddr.sin_family = AF_INET; // AF_INET means IPv4 (must match the socket's address-family)
	servaddr.sin_addr.s_addr = htonl(2130706433); // unsigned integer hostlong representing host IP converted from little-endian to big-endian which is network byte order: 127.0.0.1 (=0x7F000001)
	servaddr.sin_port = htons(atoi(argv[1])); // same for unsigned short hostshort as port number
	
	// 4. Binding the socket to the IP:Port
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0)
		terminate_with_error("Fatal error\n");
	
	// 5. Starting listening with decision on max number of pending connections to it)
	if (listen(sockfd, 10) != 0)
		terminate_with_error("Fatal error\n");

	FD_ZERO(&allfds); // emptying the set
	FD_SET(sockfd, &allfds); // adding listener, so select() can watch it and report when a connection is pending
	max_fd = sockfd; // highest fd is the listener for now
	signal(SIGINT, handler);
	while (running)
	{
		// select() on each call overwrites \"ready\" fds, so each round needs a fresh copy of all fds
		readfds = writefds = allfds;

		// max_fd + 1 = the upper bound of fds for select() to scan (from 0 to max_fd + 1)
		// select outputs only the readfds and writefds that are ready (to prevent freezing the server);
		// NULLs mean no exception set, no time-out set.
		if (select(max_fd + 1, &readfds, &writefds, NULL, NULL) < 0)
		{
			if (!running)
				break ;
			continue ;
		}
// continue on error means start a new cycle and try again if select() failed
// Otherwise you use recv() and accept() on readfds and writefds that only look ready
// Retry might be reasonable if select() was interrupted by a signal.
// But if a closed fd left in a set, that would spin the error permanently.
// Another solution is terminating outloud, but then one harmless signal would kill a healthy server and drop every client.
 

		// iterating through fds
		for (int fd = 0; fd <= max_fd; fd++)
		{
			// scanning every fd for readable (listener + already accepted clients)
			if (!FD_ISSET(fd, &readfds))
				continue ; // if no pending connection (nor data) on a client, skip it
		
			// accepting and registering a new client
			if (fd == sockfd) // readable sockfd means server is waiting for a new connection to accept
			{
				struct sockaddr_in	cli; // receives the connecting client's address
				socklen_t		len = sizeof(cli);
				int	client_fd; // accepted client fd
				client_fd = accept(sockfd, (struct sockaddr *)&cli, &len);
				if (client_fd < 0) // if error
					continue ; // continue (no id consuming, no fd registering)
				if (client_fd >= FD_SETSIZE)
				{
					close(client_fd);
					continue ;
				}
				if (client_fd > max_fd)
					max_fd = client_fd;
				clients[client_fd].id = next_id++;// post-increment for the next client
				clients[client_fd].msg = NULL; // every client starts empty
				FD_SET(client_fd, &allfds); // from the next round this client is watched by select()
				sprintf(write_buf, "server: client %d just arrived\n", clients[client_fd].id);
				broadcast(client_fd, sockfd, write_buf);
			}
			else // client is readable
			     // recv() branch, i.e. closed connection OR data from an existing client
			{
				int	bytes_read = recv(fd, read_buf, sizeof(read_buf) - 1, 0); // 0: no flags
				if (bytes_read <= 0) // client left (normally if '0' or with error if '-1')
				{
					FD_CLR(fd, &allfds); // clearing fd from the set and stop watching it
					FD_CLR(fd, &writefds); // clear it, so broadcast can't send it to the closed fd
					close(fd);
					free(clients[fd].msg); // releasing the leftover text
					clients[fd].msg = NULL; // preventing double free + next client with this fd starts clean
					sprintf(write_buf, "server: client %d just left\n", clients[fd].id);
					broadcast(fd, sockfd, write_buf);
				}
				else // data to read arrived
				{
					read_buf[bytes_read] = 0; // NULL-terminating the chunk
					clients[fd].msg = str_join(clients[fd].msg, read_buf);
					char	*line;
					while (extract_message(&clients[fd].msg, &line))
					{
						sprintf(write_buf, "client %d: ", clients[fd].id);
						broadcast(fd, sockfd, write_buf);
						broadcast(fd, sockfd, line);
						free(line);
					}
				}
			}
		}
	}
	cleanup(sockfd);
	return(0);
}
