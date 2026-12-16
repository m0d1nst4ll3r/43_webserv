#ifndef UTILS_HPP
#define UTILS_HPP

#include "Config.hpp"
#include <sstream>
#include <string>
#include <set>
#include <netinet/in.h>

struct ServerConfig;

template<typename T>std::string	toString(const T& var) {std::stringstream ss; ss << var; return ss.str();}

void	validate_semicolon(const std::string& line, const std::string& name);
void	checkDuplicate(std::set<std::string>& directives, const std::string& name);
void	validate_server_config(Config& config, const ServerConfig& serverConfig);
void	validate_location_config(const LocationConfig& location);

void			fdAddFlags(int fd, int statusFlags, int descriptorFlags);
std::string		toUpper(const std::string& str);
std::string		toTitleCase(const std::string& str);
char			toHexDigit(unsigned char c);
char			toHexDigit(unsigned char c);
std::string		formatIPv4(const in_addr& addr);
std::string		formatIPv6(const in6_addr& addr);

int				writeFile(int fd,const std::string& body);

#endif /* UTILS_HPP */
