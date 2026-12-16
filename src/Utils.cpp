#include "Utils.hpp"
#include "ServerConfig.hpp"
#include <string>
#include <stdexcept>
#include <cerrno>
#include <cstring>
#include <netinet/in.h>
#include <unistd.h>
#include <algorithm>
#include <fcntl.h>

void validate_semicolon(const std::string& line, const std::string& name)
{
	std::size_t semicolon = line.find(';');

	if (semicolon == std::string::npos)
		throw std::runtime_error("Error: " + name + ": missing final semicolon.");

	if (line.find(';', semicolon + 1) != std::string::npos)
		throw std::runtime_error("Error: " + name + ": multiple semicolons.");

	if (semicolon != line.size() - 1)
		throw std::runtime_error("Error: " + name + ": unexpected characters after semicolon.");

	if (semicolon > 0 && (line[semicolon - 1] == ' ' || line[semicolon - 1] == '\t'))
		throw std::runtime_error("Error: " + name + ": whitespace before semicolon.");
}

void checkDuplicate(std::set<std::string>& directives, const std::string& name)
{
	if (!directives.insert(name).second)
		throw std::runtime_error("Error: duplicate " + name + " directive.");
}

void validate_server_config(Config& config, const ServerConfig& serverConfig)
{
	if (config.listens.empty())
		throw std::runtime_error("Error: missing listen directive.");

	if (config.root.empty())
		throw std::runtime_error("Error: missing root directive.");
	
	if (config.maxBodySize == 0)
		config.maxBodySize = serverConfig.requestBodyDfltLength;
}

void validate_location_config(const LocationConfig& location)
{
	if (location.autoindex && !location.index.empty())
		throw std::runtime_error("Error: if autoindex is set, no index possible.");

	if (location.cgiExtension.empty() && !location.cgiExecutable.empty())
		throw std::runtime_error("Error: cgi_path is set but cgi_extension is missing.");
}

std::string	toUpper(const std::string& str)
{
	std::string	tmp(str);
	std::transform(tmp.begin(), tmp.end(), tmp.begin(), ::toupper);
	return tmp;
}

std::string		toTitleCase(const std::string& str)
{
	std::string	tmp(str);

	bool	inWord = false;
	for (size_t i = 0; i < tmp.size(); ++i)
	{
		unsigned char c = static_cast<unsigned char>(tmp[i]);
		if (::isalpha(c) && inWord)
			tmp[i] = ::tolower(c);
		else if (::isalpha(c) && !inWord)
		{
			tmp[i] = ::toupper(c);
			inWord = true;
		}
		else
			inWord = false;
	}
	return tmp;
}

char	toHexDigit(unsigned char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	return c - 'A' + 10;
}

int	writeFile(int fd, const std::string& body)
{
	std::size_t totalWritten = 0;

	while (totalWritten < body.size())
	{
		ssize_t ret = write(fd, body.data() + totalWritten,
			body.size() - totalWritten);

		if (ret <= 0)
		{
			close(fd);
			return (1);
		}

		totalWritten += ret;
	}

	close(fd);
	return (0);
}

void	fdAddFlags(int fd, int statusFlags, int descriptorFlags)
{
	if (statusFlags)
	{
		int oldFlags = ::fcntl(fd, F_GETFL);
		if (oldFlags < 0)
			throw std::runtime_error("fcntl getfl failed: " + std::string(std::strerror(errno)));
		if (::fcntl(fd, F_SETFL, oldFlags | statusFlags) < 0)
			throw std::runtime_error("fcntl setfl failed: " + std::string(std::strerror(errno)));
	}
	if (descriptorFlags)
	{
		int oldFlags = ::fcntl(fd, F_GETFD);
		if (oldFlags < 0)
			throw std::runtime_error("fcntl getfd failed: " + std::string(std::strerror(errno)));
		if (::fcntl(fd, F_SETFD, oldFlags | descriptorFlags) < 0)
			throw std::runtime_error("fcntl setfd failed: " + std::string(std::strerror(errno)));
	}
}

// c assumed to be between 0 and 15
unsigned char	toHexChar(unsigned char c)
{
	if (c < 10)
		return c + '0';
	return c - 10 + 'a';
}

std::string	formatIPv4(const in_addr& addr)
{
	const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&addr);
	std::string	result;
	for (int i = 0; i < 4; ++i)
	{
		if (i)
			result.push_back('.');
		result.append(toString(static_cast<int>(bytes[i])));
	}
	return result;
}

std::string	formatIPv6(const in6_addr& addr)
{
	const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&addr);
	std::string	result;
	bool		print = false;
	for (int i = 0; i < 16; ++i)
	{
		if (i && (i % 2 == 0))
		{
			result.push_back(':');
			print = false;
		}
		unsigned char	first = bytes[i] / 16;
		unsigned char	second = bytes[i] % 16;
		if (first || print)
		{
			result.push_back(toHexChar(first));
			print = true;
		}
		if (second || print || (i && i % 2 == 1))
		{
			result.push_back(toHexChar(second));
			print = true;
		}
	}
	return result;
}
