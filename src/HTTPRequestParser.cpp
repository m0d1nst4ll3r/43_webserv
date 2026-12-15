#include "HTTPRequestParser.hpp"
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <vector>

HTTPRequest HTTPRequestParser::request_parser(const std::string& input)
{
	HTTPRequestParser parser;
	std::size_t firstLineEnd = input.find("\r\n");

	if (firstLineEnd == std::string::npos)
		throw std::runtime_error("Error: invalid request-line.");

	std::string firstLine = input.substr(0, firstLineEnd);
	std::string headers = input.substr(firstLineEnd + 2);

	parser._requestline_parser(firstLine);
	parser._headers_parser(headers);

	return parser._request;
}

void	HTTPRequestParser::_headers_parser(const std::string& headers)
{	
	std::istringstream stream(headers);
	std::string	line;

	while (std::getline(stream, line))
	{
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);

		if (line.empty())
        	break;

		std::size_t colon = line.find(':');

		if (colon == std::string::npos || colon == 0)
			throw std::runtime_error("Error: invalid header.");

		std::string name = line.substr(0, colon);
		std::string value = line.substr(colon + 1);

		if (name.empty())
			throw std::runtime_error("Error: empty header name.");

		for (std::size_t i = 0; i < name.size(); ++i)
		{
			if (!_isTokenCharacter(name[i]))
				throw std::runtime_error("Error: invalid character in header name.");
			name[i] = std::tolower(static_cast<unsigned char>(name[i]));
		}
		
		while (!value.empty() && (value[0] == ' ' || value[0] == '\t'))
			value.erase(0, 1);

		while (!value.empty() && (value[value.size() - 1] == ' ' || value[value.size() - 1] == '\t'))
			value.erase(value.size() - 1, 1);

		for (std::size_t i = 0; i < value.size(); ++i)
		{
			unsigned char character = static_cast<unsigned char>(value[i]);

			if ((character < 0x20 && character != '\t') || character == 0x7f)
				throw std::runtime_error("Error: invalid header value.");
		}

		std::map<std::string, std::string>::iterator existing;
		existing = _request._headers.find(name);

		if (existing != _request._headers.end())
		{
			if (name == "content-length" && existing->second == value)
			{
				continue;
			}
			else
			{
				throw std::runtime_error("Error: duplicate header.");
			}
		}
		else
		{
			_request._headers[name] = value;
		}

		if (name == "connection")
		{
			if (!_connectionParsing(value))
				throw std::runtime_error("Error: wrong Connection value.");
		}
	}
	
	if (_request._protocol == "HTTP/1.1")
	{
		std::map<std::string, std::string>::const_iterator host;
		host = _request._headers.find("host");

		if (host == _request._headers.end() || host->second.empty())
			throw std::runtime_error("Error: missing Host header.");
	}
}

bool	HTTPRequestParser::_connectionParsing(std::string value)
{
	std::string	token;
	std::size_t start = 0;
	std::size_t	end;

	while (start < value.size())
	{
		end = value.find(',', start);
		token = value.substr(start, end - start);
		if (!_checkToken(token))
		{
			if (token.find_first_not_of(" \t") != std::string::npos)
				return false;
		}
		else
			_request._connectionTokens.push_back(token);
		
		if (end == std::string::npos)
			break ;
		start = end + 1;
	}
	
	return true;
}

bool	HTTPRequestParser::_checkToken(std::string& token)
{
	std::size_t	first = token.find_first_not_of(" \t");
	std::size_t	last = token.find_last_not_of(" \t");

	if (first == std::string::npos)
		return false;
	
	token = token.substr(first, last - first + 1);
	
	for (std::size_t i = 0; i < token.size(); ++i)
	{
		if (!_isTokenCharacter(token[i]))
			return false;

		token[i] = std::tolower(static_cast<unsigned char>(token[i]));
	}
	return true;
}

void	HTTPRequestParser::_requestline_parser(const std::string& line)
{
	std::string	method;
	std::string	path;
	std::string	protocol;

	std::size_t firstSpace = line.find(' ');
	std::size_t secondSpace = line.find(' ', firstSpace == std::string::npos ? 0 : firstSpace + 1);

	if (firstSpace == std::string::npos
		|| secondSpace == std::string::npos
		|| line.find(' ', secondSpace + 1) != std::string::npos
		|| line.find('\t') != std::string::npos
		|| firstSpace == 0
		|| secondSpace == firstSpace + 1
		|| secondSpace + 1 == line.size())
		throw std::runtime_error("Error: invalid request-line.");

	method = line.substr(0, firstSpace);
	path = line.substr(firstSpace + 1, secondSpace - firstSpace - 1);
	protocol = line.substr(secondSpace + 1);

	for (std::size_t i = 0; i < method.size(); ++i)
	{
		if (!_isTokenCharacter(method[i]))
			throw std::runtime_error("Error: invalid method in request-line.");
	}

	if (path.empty() || path[0] != '/')
    	throw std::runtime_error("Error: wrong path in request-line.");
	
	std::string	allowedTargetChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/?%-_.~:@!$&'()*+,;=");
	if (path.find_first_not_of(allowedTargetChars) != std::string::npos)
		throw std::runtime_error("Error: invalid character in path.");

	std::string target;
	std::string query;
	if (!_decodeTargetPath(path, target, query))
		throw std::runtime_error("Error: invalid request target.");

	if (protocol.size() != 8 || protocol.compare(0, 5, "HTTP/") != 0
		|| protocol[5] < '0' || protocol[5] > '9'
		|| protocol[6] != '.'
		|| protocol[7] < '0' || protocol[7] > '9')
		throw std::runtime_error("Error: invalid HTTP version in request-line.");

	_request._method = method;
	_request._target = target;
	_request._query = query;
	_request._protocol = protocol;
}

unsigned char	HTTPRequestParser::_hexToDecimal(unsigned char character)
{
	if (character >= '0' && character <= '9')
		return character - '0';
	if (character >= 'a' && character <= 'f')
		return character - 'a' + 10;
	return character - 'A' + 10;
}

bool	HTTPRequestParser::_isTokenCharacter(char character)
{
	if ((character >= '0' && character <= '9')
		|| (character >= 'a' && character <= 'z')
		|| (character >= 'A' && character <= 'Z')
		|| character == '!' || (character >= '#' && character <= 39)
		|| character == '*' || character == '+' || character == '-'
		|| character == '.' || character == '^' || character == '_'
		|| character == '`' || character == '|' || character == '~')
		return true;

	return false;
}

bool	HTTPRequestParser::_checkPercent(const std::string& value)
{
	std::size_t pos = 0;

	while ((pos = value.find('%', pos)) != std::string::npos)
	{
		if (value.size() - pos < 3
			|| !std::isxdigit(static_cast<unsigned char>(value[pos + 1]))
			|| !std::isxdigit(static_cast<unsigned char>(value[pos + 2])))
			return false;

		pos += 3;
	}

	return true;
}

bool	HTTPRequestParser::_decodePercent(std::string& value)
{
	std::string decoded;

	for (std::size_t i = 0; i < value.size(); ++i)
	{
		if (value[i] != '%')
		{
			decoded.push_back(value[i]);
			continue;
		}

		if (value.size() - i < 3
			|| !std::isxdigit(static_cast<unsigned char>(value[i + 1]))
			|| !std::isxdigit(static_cast<unsigned char>(value[i + 2])))
			return false;

		unsigned char byte = _hexToDecimal(
			static_cast<unsigned char>(value[i + 1])) * 16
			+ _hexToDecimal(static_cast<unsigned char>(value[i + 2]));

		if (byte == 0 || byte == '/')
			return false;

		decoded.push_back(static_cast<char>(byte));
		i += 2;
	}

	value.swap(decoded);
	return true;
}

void	HTTPRequestParser::_normalizePath(std::string& path)
{
	std::string normalized("/");
	std::vector<std::string> parts;
	std::size_t start;
	std::size_t end = 0;
	bool trailingSlash = !path.empty() && path[path.size() - 1] == '/';

	while ((start = path.find_first_not_of('/', end)) != std::string::npos)
	{
		end = path.find_first_of('/', start);
		std::string part = path.substr(
			start, end == std::string::npos ? std::string::npos : end - start);

		if (part == "." || part == "..")
		{
			if (end == std::string::npos)
				trailingSlash = true;
			if (part == ".." && !parts.empty())
				parts.pop_back();
		}
		else
			parts.push_back(part);
	}

	for (std::vector<std::string>::const_iterator it = parts.begin();
		it != parts.end(); ++it)
	{
		if (it != parts.begin())
			normalized.append("/");
		normalized.append(*it);
	}

	if (trailingSlash && !parts.empty())
		normalized.push_back('/');

	path.swap(normalized);
}

bool	HTTPRequestParser::_decodeTargetPath(const std::string& path, std::string& target, std::string& query)
{
	if (!_checkPercent(path))
		return false;

	std::size_t questionMark = path.find('?');
	if (questionMark != std::string::npos
		&& path.find('?', questionMark + 1) != std::string::npos)
		return false;

	target = path.substr(0, questionMark);
	if (questionMark == std::string::npos)
		query.clear();
	else
		query = path.substr(questionMark + 1);

	if (!_decodePercent(target))
		return false;

	_normalizePath(target);
	return true;
}
