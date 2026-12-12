#include "FileDescriptor.hpp"
#include "ClientSocket.hpp"
#include "ListenSocket.hpp"
#include "EpollInstance.hpp"
#include "Utils.hpp"
#include <stdexcept>
#include <cerrno>
#include <cstring> // strerror
#include <unistd.h> // close
#include <fcntl.h> // fcntl
#include <sys/socket.h>
#include <sys/types.h> // send, recv
#include <arpa/inet.h>
#include <string>

// Construct by calling accept() on listen socket
// Also set new socket to O_NONBLOCK and O_CLOEXEC (accept4() is not an allowed function)
// This might throw if ListenSocket has no pending connection, which is possible even with polling
ClientSocket::ClientSocket(EpollInstance& epoll, ClientSession& clientSession, ListenSocket& lsock)
: _epoll(&epoll),
	_clientSession(clientSession),
	_clientAddr(),
	_addrLen(sizeof(_clientAddr)),
	_sockfd(lsock.accept(reinterpret_cast<sockaddr*>(&_clientAddr), &_addrLen))
{
	// Set socket to O_NONBLOCK O_CLOEXEC
	fdAddFlags(_sockfd.fd, O_NONBLOCK | O_CLOEXEC);
	// Add socket to epoll (can throw)
	_epoll->add(_sockfd.fd, &_clientSession, EPOLLIN);
}

ClientSocket::~ClientSocket()
{
}

// Calls a single send()
// Normally, send() will send at least one byte, if the socket was polled
// If send() does not send at least one byte, throw to indicate failure (the connection should be closed)
void	ClientSocket::send(const char* buf, size_t size,  ssize_t& sent)
{
	// Trying to send.
	ssize_t	ret = ::send(_sockfd.fd, buf, size, 0);
		
	if (ret <= 0)
		throw std::runtime_error("send() failed");
	
	sent = ret;
	return ;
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

// Change epoll events to reflect CGI mode (waiting)
void	ClientSocket::setNone()
{
	_epoll->mod(_sockfd.fd, &_clientSession, 0);
}

int	ClientSocket::getFd() const
{
	return _sockfd.fd;
}

std::string	ClientSocket::getClientIPAddress() const
{
	if (_clientAddr.ss_family == AF_INET)
	{
		const sockaddr_in* addr = reinterpret_cast<const sockaddr_in*>(&_clientAddr);
        return formatIPv4(addr->sin_addr);

	}
	else if (_clientAddr.ss_family == AF_INET6)
	{
		const sockaddr_in6* addr = reinterpret_cast<const sockaddr_in6*>(&_clientAddr);
        return formatIPv6(addr->sin6_addr);
	}
	throw std::runtime_error("getClientIPAddress unexpected ss_family");
}

std::string	ClientSocket::getIPAddress() const
{
	struct sockaddr_storage	addr;
	socklen_t				addrLen;

	if (getsockname(_sockfd.fd, reinterpret_cast<sockaddr*>(&addr), &addrLen))
		throw std::runtime_error("getsockname failed: " + std::string(std::strerror(errno)));
		if (_clientAddr.ss_family == AF_INET)
	{
		const sockaddr_in* addr = reinterpret_cast<const sockaddr_in*>(&_clientAddr);
        return formatIPv4(addr->sin_addr);

	}
	else if (_clientAddr.ss_family == AF_INET6)
	{
		const sockaddr_in6* addr = reinterpret_cast<const sockaddr_in6*>(&_clientAddr);
        return formatIPv6(addr->sin6_addr);
	}
	throw std::runtime_error("getIPAddress unexpected ss_family");
}