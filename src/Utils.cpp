#include "Utils.hpp"
#include <string>
#include <stdexcept>
#include <cerrno>
#include <netinet/in.h>
#include <unistd.h>
#include <algorithm>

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

void validate_server_config(const Config& config)
{
	if (config.listens.empty())
		throw std::runtime_error("Error: missing listen directive.");

	if (config.root.empty())
		throw std::runtime_error("Error: missing root directive.");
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
