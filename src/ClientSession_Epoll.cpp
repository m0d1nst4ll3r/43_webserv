#include "ClientSession.hpp"
#include "CGICall.hpp"
#include <sys/epoll.h>
#include <string>

void	ClientSession::_handleEpollin()
{
	try
	{
		ClientSocket::ReceiveResult result = _socket.recv();

		if (result.status == ClientSocket::RECEIVE_DATA)
		{
			_recvBuffer.append(result.data);
			_lastActivity = std::time(0);
			_processBufferedRequests();
		}	
		else if (result.status == ClientSocket::RECEIVE_CLOSED)
			_pendingDelete = true;
		else if (result.status == ClientSocket::RECEIVE_ERROR)
			_pendingDelete = true;
	}
	catch(const std::exception& e)
	{
		_pendingDelete = true;
	}
}

// WIP Note: should change strings to vector<char> to handle null bytes (what if we receive a binary with POST?)
void	ClientSession::_handleEpollout()
{
	try
	{
		_sendOffset += _socket.send(_sendBuffer.c_str() + _sendOffset, _sendBuffer.size() - _sendOffset);
		if (_sendOffset == _sendBuffer.size()) // all sent, close (for now)
			_pendingDelete = true;
	}
	catch(const std::exception& e)
	{ // Just close connection for now
		_pendingDelete = true;
	}
	
}

// ListenSocket event handler:
//
// - EPOLLERR		Connection close -> set pendingDelete
// - EPOLLHUP		-
// - EPOLLRDHUP		/ (WIP)
// - EPOLLIN		/
// - EPOLLOUT		/
void	ClientSession::handleEvent(uint32_t events)
{
	if (events & EPOLLIN)
		_handleEpollin();
	else if (events & EPOLLOUT)
		_handleEpollout();
	else
	{
		if (_cgiCall) // Don't leave CGI Call hanging
			_cgiCall->emergencyStop();
		_pendingDelete = true;
	}
}