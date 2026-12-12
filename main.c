#include <errno.h> // error codes - REMOVE?
#include <string.h> // strlen, strcpy, strcat, memset, strstr, bzero
#include <unistd.h> // POSIX system calls: write, close
#include <stdlib.h> // malloc, calloc, realloc, free, exit, atoi
#include <stdio.h> // sprintf
#include <netdb.h> // getaddrinfo and gethostbyname - REMOVE?
#include <sys/select.h> // select, fd_set, FD_ZERO, FD_SET, FD_CLR and FD_ISSET
#include <sys/socket.h> // socket, bind, listen, accept, send, recv, sockaddr, AF_INET, SOCK_STREAM, socklen_t
#include <netinet/in.h> // struct sockaddr_in, htons, htonl - ALLOWED?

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
			{
				// free msg and buf? TODO
				terminate_with_error("Fatal error\n");
			}
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf; // old buffer is a message now - must be freed later!
			(*msg)[i + 1] = 0; // null-terminator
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
	{
		// free buf and add? TODO
		terminate_with_error("Fatal error\n");
	}
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

void	terminate_with_error(char *msg)
{
	write(2, msg, strlen(msg));
	exit(1);
}

int	main(int argc, char **argv)
{
	if (argc != 2)
		terminate_with_error("Wrong number of arguments\n");

	int	connfd; // accepted client fd
	socklen_t	len;
	struct	cli; // receives the connecting client's address

	// socket creation and verification
	// AF_INET means IPv4, SOCK_STREAM means TCP, and 0 picks the default protocol
	int	sockfd; // listening socket fd
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1)
		terminate_with_error("Fatal error\n");
	else
		printf("Socket successfully created..\n");

	struct	sockaddr_in servaddr; // holds the server's IP and port
	bzero(&servaddr, sizeof(servaddr)); // initializing memory spot, needed for the server, with 0s

	// assign IP, PORT
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433); // unsigned long representing host IP converted to network byte order: 127.0.0.1
	servaddr.sin_port = htons(argv[1]); // same for short as port number
	
	// Binding newly created socket to given IP and verification
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0)
		terminate_with_error("Fatal error\n");
	else
		printf("Socket successfully binded..\n");
	
	// starting listening (10 is the backlog)
	if (listen(sockfd, 10) != 0)
		terminate_with_error("Fatal error\n");

	len = sizeof(cli);
	connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
	if (connfd < 0)
	{
        	printf("server acccept failed...\n");
	        exit(0);
	}
	else
		printf("server acccept the client...\n");
}
