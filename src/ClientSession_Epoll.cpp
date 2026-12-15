#include "ClientSession.hpp"
#include "CGICall.hpp"
#include "HTTPRequest.hpp"
#include <sys/epoll.h>
#include <string>

void	ClientSession::_handleEpollin()
{
	try
	{
		// Reaching brand new request, reset timer
		if (_state == WAITING)
		{
			_state = READING_REQUEST;
			_lastActivity = std::time(0);
		}

		std::string res = _socket.recv();

		// If recv returned 0, client half-closed and we don't have a full request
		if (res.empty())
		{
			// If we haven't received any bytes yet, silently close
			if (_recvBuffer.empty() && _state == READING_REQUEST)
				_pendingDelete = true;
			// Else, respond with 400
			else
			{
				_keepAlive = false;
				_startResponse(400);
			}
		}

		_recvBuffer.append(res);
		_processBufferedRequests();
	}
	catch(const std::exception& e)
	{
		_pendingDelete = true;
	}
}

#include <iostream>
#include <Color.hpp>

void	ClientSession::_cleanupAfterResponse()
{
	if (_request)
		std::cout << "Finished sending   " << Color::GREEN << _request->getTarget() << Color::RESET << "\n";
	_recurseLevel = 0;
	_lastActivity = std::time(0);
	_state = WAITING;
	_sendOffset = 0;
	_sendBuffer.clear();
	delete _request;
	_request = 0;
	_expectedBodyLength = 0;
	_currentChunkSize = 0;
	_currentChunkRead = 0;
	// The following attributes have already been cleared elsewhere
	// _cgiCall = 0; // And also deleted, in ClientSession_CGI.cpp
	// _recvOffset = 0; // In _compactRecvBuffer()

	// Register EPOLLIN once again
	_socket.setRecv();

	// Also directly check buffer, if it is not empty
	// We might have a request ready to parse
	if (!_recvBuffer.empty())
	{
		_state = READING_REQUEST;
		_processBufferedRequests();
	}
}

void	ClientSession::_handleEpollout()
{
	try
	{
		_sendOffset += _socket.send(_sendBuffer.c_str() + _sendOffset, _sendBuffer.size() - _sendOffset);

		if (_sendOffset == _sendBuffer.size())
		{
			if (_keepAlive)
				_cleanupAfterResponse();
			else
				_pendingDelete = true;
		}
	}
	catch (const std::exception& e)
	{
		_pendingDelete = true;
	}
}

// Ignore EPOLLRDHUP because its information is redundant with recv() == 0
void	ClientSession::handleEvent(uint32_t events)
{
	// Error on socket, or client half-close while nothing is happening
	if (events & (EPOLLERR | EPOLLHUP))
	{
		if (_cgiCall) // Don't leave CGI Call hanging
		{
			_cgiCall->emergencyStop();
			_cgiCall = 0;
		}
		_pendingDelete = true;
	}
	else
	{
		// EPOLLIN -> Read request
		if (events & EPOLLIN)
			_handleEpollin();
		// EPOLLOUT -> Send response
		if (events & EPOLLOUT)
			_handleEpollout();
	}
}
