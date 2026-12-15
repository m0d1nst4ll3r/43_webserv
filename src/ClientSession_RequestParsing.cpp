#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"
#include "ServerConfig.hpp"
#include "Config.hpp"
#include <stdexcept>
#include <limits>

bool ClientSession::_check_size_recv(std::size_t separator)
{
	std::size_t	firstLineEnd = _recvBuffer.find("\r\n", _recvOffset);
	std::size_t	headerSize;

	if (firstLineEnd == std::string::npos)
	{
		if (_recvBuffer.size() - _recvOffset > _serverConfig.requestLineMaxLength)
		{
			_keepAlive = false;
			_startResponse(414);
			return false;
		}
	}
	else if (firstLineEnd - _recvOffset > _serverConfig.requestLineMaxLength)
	{
		_keepAlive = false;
		_startResponse(414);
		return false;
	}

	if (separator == std::string::npos)
	{
		if (_recvBuffer.size() - _recvOffset > _serverConfig.requestHeaderMaxLength)
		{
			_keepAlive = false;
			_startResponse(431);
			return false;
		}
		return false;
	}
	headerSize = separator + 4 - _recvOffset;
	if (headerSize > _serverConfig.requestHeaderMaxLength)
	{
		_keepAlive = false;
		_startResponse(431);
		return false;
	}

	return true;
}

void	ClientSession::_processBufferedRequests()
{
	while (true)
	{
		bool canContinue;

		switch (_state)
		{
			case READING_REQUEST:
				canContinue = _processRequestHeaders();
				break;
			case READING_BODY:
				canContinue = _processRequestBody();
				break;
			case READING_CHUNK_SIZE:
				canContinue = _processChunkSize();
				break;
			case READING_CHUNK_DATA:
				canContinue = _processChunkData();
				break;
			case READING_CHUNK_CRLF:
				canContinue = _processChunkCRLF();
				break;
			case READING_CHUNK_TRAILERS:
				canContinue = _processChunkTrailers();
				break;
			default:
				return;
		}
		if (!canContinue)
		{
			_compactRecvBuffer();
			return;
		}
	}
}

bool	ClientSession::_processRequestHeaders()
{
	std::size_t separator = _recvBuffer.find("\r\n\r\n", _recvOffset);

	if (!_check_size_recv(separator))
		return false;

	try
	{
		std::string headers = _recvBuffer.substr(_recvOffset, separator - _recvOffset);
		_recvOffset = separator + 4;
		_request = new HTTPRequest(HTTPRequestParser::request_parser(headers));

		if (_request->hasHeader("transfer-encoding") && _request->hasHeader("content-length"))
			throw std::runtime_error("Headers cannot contains Transfer-encoding AND Coontent-length.");
		if (_request->hasHeader("transfer-encoding"))
		{
			if (_request->getHeader("transfer-encoding") != "chunked")
				throw std::runtime_error("Invalid Transfer-Encoding.");
			_lastActivity = std::time(0);
			_state = READING_CHUNK_SIZE;
		}
		else if (_request->hasHeader("content-length"))
		{
			const std::string& value = _request->getHeader("content-length");
			std::size_t length = 0;

			if (value.empty())
				throw std::runtime_error("Invalid Content-Length.");
			for (std::size_t i = 0; i < value.size(); ++i)
			{
				if (value[i] < '0' || value[i] > '9')
					throw std::runtime_error("Invalid Content-Length.");
				std::size_t digit = value[i] - '0';
				if (length > (std::numeric_limits<std::size_t>::max() - digit) / 10)
					throw std::runtime_error("Invalid Content-Length.");
				length = length * 10 + digit;
			}
			if (length > _serverConfig.requestBodyMaxLength || length > _websiteConfig.maxBodySize)
			{
				_keepAlive = false;
				_startResponse(413);
				return false;
			}
			_expectedBodyLength = length;
			if (length == 0)
				_completeRequest();
			else
			{
				_lastActivity = std::time(0);
				_state = READING_BODY;
			}
		}
		else
			_completeRequest();
	}
	catch (const std::exception&)
	{
		_keepAlive = false;
		_startResponse(400);
		return false;
	}
	return true;
}

bool	ClientSession::_processRequestBody()
{
	std::size_t remaining = _expectedBodyLength - _request->getBody().size();
	std::size_t available = _recvBuffer.size() - _recvOffset;
	std::size_t toCopy = available < remaining ? available : remaining;

	if (toCopy > 0)
	{
		_request->appendBody(_recvBuffer.substr(_recvOffset, toCopy));
		_recvOffset += toCopy;
	}
	if (_request->getBody().size() < _expectedBodyLength)
		return false;
	_completeRequest();
	return true;
}

bool	ClientSession::_processChunkSize()
{
	std::size_t lineEnd = _recvBuffer.find("\r\n", _recvOffset);

	if (lineEnd == std::string::npos)
		return false;

	std::string sizeLine = _recvBuffer.substr(_recvOffset, lineEnd - _recvOffset);
	std::size_t extension = sizeLine.find(';');
	if (extension != std::string::npos)
		sizeLine.erase(extension);
	if (sizeLine.empty())
	{
		_keepAlive = false;
		_startResponse(400);
		return false;
	}

	_currentChunkSize = 0;
	for (std::size_t i = 0; i < sizeLine.size(); ++i)
	{
		unsigned char c = static_cast<unsigned char>(sizeLine[i]);
		std::size_t digit;
		if (c >= '0' && c <= '9')
			digit = c - '0';
		else if (c >= 'a' && c <= 'f')
			digit = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F')
			digit = c - 'A' + 10;
		else
		{
			_keepAlive = false;
			_startResponse(400);
			return false;
		}
		if (_currentChunkSize >
			(std::numeric_limits<std::size_t>::max() - digit) / 16)
		{
			_keepAlive = false;
			_startResponse(400);
			return false;
		}
		_currentChunkSize = _currentChunkSize * 16 + digit;
	}

	std::size_t bodySize = _request->getBody().size();
	if (_currentChunkSize + bodySize> _serverConfig.requestBodyMaxLength
		|| _currentChunkSize + bodySize > _websiteConfig.maxBodySize)
	{
		_keepAlive = false;
		_startResponse(413);
		return false;
	}

	_recvOffset = lineEnd + 2;
	_currentChunkRead = 0;
	_state = _currentChunkSize == 0
		? READING_CHUNK_TRAILERS
		: READING_CHUNK_DATA;
	return true;
}

bool	ClientSession::_processChunkData()
{
	std::size_t remaining = _currentChunkSize - _currentChunkRead;
	std::size_t available = _recvBuffer.size() - _recvOffset;
	std::size_t toCopy = available < remaining ? available : remaining;

	if (toCopy > 0)
	{
		_request->appendBody(_recvBuffer.substr(_recvOffset, toCopy));
		_recvOffset += toCopy;
		_currentChunkRead += toCopy;
	}
	if (_currentChunkRead < _currentChunkSize)
		return false;
	_state = READING_CHUNK_CRLF;
	return true;
}

bool	ClientSession::_processChunkCRLF()
{
	if (_recvBuffer.size() - _recvOffset < 2)
		return false;
	if (_recvBuffer.compare(_recvOffset, 2, "\r\n") != 0)
	{
		_keepAlive = false;
		_startResponse(400);
		return false;
	}
	_recvOffset += 2;
	_state = READING_CHUNK_SIZE;
	return true;
}

bool	ClientSession::_processChunkTrailers()
{
	std::size_t lineEnd = _recvBuffer.find("\r\n", _recvOffset);

	if (lineEnd == std::string::npos)
		return false;
	if (lineEnd == _recvOffset)
	{
		_recvOffset += 2;
		_completeRequest();
		return true;
	}
	_recvOffset = lineEnd + 2;
	return true;
}

void	ClientSession::_completeRequest()
{
	_compactRecvBuffer();
	_processRequest();
}

// Erasing consumed data + initializing offset at 0.
void	ClientSession::_compactRecvBuffer()
{
	if (_recvOffset == 0)
		return;
	_recvBuffer.erase(0, _recvOffset);
	_recvOffset = 0;
}
