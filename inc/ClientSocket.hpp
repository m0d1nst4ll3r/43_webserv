#ifndef CLIENTSOCKET_HPP
#define CLIENTSOCKET_HPP

#include "FileDescriptor.hpp"
#include "IOChannel.hpp"
#include <string>
#include <sys/socket.h>

class ClientSession;
class EpollInstance;
class ListenSocket;

// ClientSocket lifecycle:
//
// 1. Instantiate new ClientSocket after epoll returned EPOLLIN on a ListenSocket
//    Directly set it to NONBLOCK and CLOEXEC and add its fd to epoll
// 2. recv() once after epoll returns EPOLLIN
// 3. send() once after epoll returns EPOLLOUT
// 4. Change registered event to EPOLLIN during READING, and EPOLLOUT during SENDING
// 5. Close socket once epoll returns EPOLLHUP/EPOLLERR, or client sends Connection: close

class ClientSocket
{
	public:

	enum ReceiveStatus
	{
		RECEIVE_DATA,
		RECEIVE_CLOSED,
		RECEIVE_ERROR
	};

	struct ReceiveResult
	{
		ReceiveStatus	status;
		std::string		data;

		ReceiveResult(ReceiveStatus statusValue, const std::string& dataValue)
		: status(statusValue), data(dataValue)
		{
		}
	};

	// Watching the status during sending process
	enum SendStatus
	{
		SEND_SUCCESS,
		SEND_BLOCKED,
		SEND_ERROR
	};

	// Constructed from a ListenSocket accept()
	ClientSocket(EpollInstance& epoll, ClientSession& clientSession, ListenSocket& lsock);
	~ClientSocket();

	// IO methods
	SendStatus		send(const char* buf, size_t size, ssize_t& sent);
	ReceiveResult	recv();

	// Epoll methods
	void	setRecv();
	void	setSend();

	// Getter
	int getFd() const;

	private:

	// ClientSocket objects cannot be copied
	ClientSocket(const ClientSocket&);
	ClientSocket& operator=(const ClientSocket&);

	EpollInstance*			_epoll;
	ClientSession&			_clientSession;
	struct sockaddr_storage	_clientAddr; // Address of socket peer
	socklen_t				_addrLen;
	FileDescriptor			_sockfd;
};

#endif /* CLIENTSOCKET_HPP */