#include "FileDescriptor.hpp"
#include "ClientSocket.hpp"
#include "ListenSocket.hpp"
#include "EpollInstance.hpp"
#include <stdexcept>
#include <cerrno>
#include <cstring> // strerror
#include <unistd.h> // close
#include <fcntl.h> // fcntl
#include <sys/socket.h>
#include <sys/types.h> // send, recv
#include <string>

// Construct by calling accept() on listen socket
// Also set new socket to O_NONBLOCK and O_CLOEXEC (accept4() is not an allowed function)
// This might throw if ListenSocket has no pending connection, which is possible even with polling
ClientSocket::ClientSocket(EpollInstance& epoll, ClientSession& clientSession, ListenSocket& lsock)
: _epoll(&epoll), _clientSession(clientSession), _clientAddr(), _addrLen(sizeof(_clientAddr)),
	_sockfd(lsock.accept(reinterpret_cast<sockaddr*>(&_clientAddr), &_addrLen))
{
	// Set socket to O_NONBLOCK O_CLOEXEC
	if (fcntl(_sockfd.fd, F_SETFL, O_NONBLOCK | O_CLOEXEC))
		throw std::runtime_error("fcntl failed: " + std::string(std::strerror(errno)));
	// Add socket to epoll (can throw)
	_epoll->add(_sockfd.fd, &_clientSession, EPOLLIN);
}

ClientSocket::~ClientSocket()
{
	_epoll->del(_sockfd.fd);
}

// Calls a single send()
// Normally, send() will send at least one byte, if the socket was polled
// If send() does not send at least one byte, throw to indicate failure (the connection should be closed)
ClientSocket::SendStatus	ClientSocket::send(const char* buf, size_t size,  ssize_t& sent)
{
	ssize_t	ret;

	// Trying to send.
	while (true)
	{
		ret = ::send(_sockfd.fd, buf, size, 0);
		// If errno == EINTR, it means that it was interrupted by a signal. We have to try again.
		if (ret == -1 && errno == EINTR)
			continue ;
		break ;
	}
	
	if (ret < 1)
	{
		// EAGAIN & EWOULDBLOCK are non fatal errors, means that the send buffer is full, so we have to wait for a new EPOLLOUT
		if (errno == EAGAIN || errno == EWOULDBLOCK)
			return SEND_BLOCKED;
		return SEND_ERROR;
	}
	sent = ret;
	return SEND_SUCCESS;
}

// Calls a single recv()
// Normally, recv() will read at least one byte, if the socket was polled
// If recv() does not read at least one byte, throw to indicate failure (the connection should be closed)
ClientSocket::ReceiveResult ClientSocket::recv()
{
	const size_t	bufsize = 16383; // 16 kiB
	char			buf[bufsize];
	
	ssize_t			bytesRead = ::recv(_sockfd.fd, buf, bufsize, 0);

	if (bytesRead > 0)
        return ClientSocket::ReceiveResult(
            ClientSocket::RECEIVE_DATA,
            std::string(buf, static_cast<size_t>(bytesRead))
        );

    if (bytesRead == 0)
        return ClientSocket::ReceiveResult(ClientSocket::RECEIVE_CLOSED, std::string());

    return ClientSocket::ReceiveResult(ClientSocket::RECEIVE_ERROR, std::string());
}

// Change epoll events to reflect READING mode
void	ClientSocket::setRecv()
{
	_epoll->mod(_sockfd.fd, &_clientSession, EPOLLIN);
}

// Change epoll events to reflect WRITING mode
void	ClientSocket::setSend()
{
	_epoll->mod(_sockfd.fd, &_clientSession, EPOLLOUT);
}

int	ClientSocket::getFd() const
{
	return _sockfd.fd;
}