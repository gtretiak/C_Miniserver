#include <string.h> // strlen, strcpy, strcat, memset, strstr, bzero
#include <unistd.h> // POSIX system calls: write, close
#include <stdlib.h> // malloc, calloc, realloc, free, exit, atoi
#include <stdio.h> // sprintf
#include <sys/select.h> // select, fd_set, FD_ZERO, FD_SET, FD_CLR and FD_ISSET
#include <sys/socket.h> // socket, bind, listen, accept, send, recv, sockaddr, AF_INET, SOCK_STREAM, socklen_t
#include <netinet/in.h> // struct sockaddr_in, htons, htonl - ALLOWED? TODO

void	terminate_with_error(char *msg)
{
	write(2, msg, strlen(msg));
	exit(1);
}

int	extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0; // output message (empty on startup and stays empty if nothing is extracted)
	if (*buf == 0) // buf is a pointer to the caller's string. Empty means nothing was sent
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
			*msg = *buf; // old buffer is a message now - must be freed later! TODO
			(*msg)[i + 1] = 0; // null-terminator
			*buf = newbuf; // buf is updated, must be freed too (even if empty - "") TODO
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
	newbuf[0] = 0; // setting the first byte to NULL-terminator to be protected from garbage value
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

int	main(int argc, char **argv)
{
	// 1. Argument checking
	if (argc != 2)
		terminate_with_error("Wrong number of arguments\n");

	// 2. Socket creation and verification
	// AF_INET means IPv4, SOCK_STREAM means TCP, and 0 picks the default protocol
	int	sockfd; // listening socket fd
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1)
		terminate_with_error("Fatal error\n");
	struct	sockaddr_in servaddr; // holds the server's IP and port
	bzero(&servaddr, sizeof(servaddr)); // initializing memory spot, needed for the server, with 0s

	// 3. Assigning IP, PORT
	servaddr.sin_family = AF_INET; // AF_INET means IPv4 (must match the socket's address-family)
	servaddr.sin_addr.s_addr = htonl(2130706433); // unsigned integer hostlong representing host IP converted from little-endian to beg-endian which is network byte order: 127.0.0.1
	servaddr.sin_port = htons(atoi(argv[1])); // same for unsigned short hostshort as port number
	
	// 4. Binding newly created socket to given IP and verification
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0)
		terminate_with_error("Fatal error\n");
	
	// 5. Starting listening (10 is the backlog)
	if (listen(sockfd, 10) != 0)
		terminate_with_error("Fatal error\n");
	struct sockaddr_in	cli; // receives the connecting client's address
	socklen_t		len = sizeof(cli);
	int	connfd; // accepted client fd
	connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
	if (connfd < 0)
		terminate_with_error("Fatal error\n"); // Correct? TODO
	setup once:   check args → socket → bind → listen
              FD_ZERO, FD_SET(sockfd), max_fd = sockfd

	while (1)
	{
		copy the master fd_set → select();
		for each fd up to max_fd:
			not ready?
				skip
			fd == sockfd  → accept a new client, register it, announce
			otherwise     → recv: disconnect, or data → extract lines → broadcast
	}
}
