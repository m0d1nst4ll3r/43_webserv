#ifndef UTILS_HPP
#define UTILS_HPP

#include "Config.hpp"
#include <sstream>
#include <string>
#include <set>

void	validate_semicolon(const std::string& line, const std::string& name);
void	checkDuplicate(std::set<std::string>& directives, const std::string& name);
void	validate_server_config(const Config& config);
void	validate_location_config(const LocationConfig& location);
template<typename T>std::string	toString(const T& var) {std::stringstream ss; ss << var; return ss.str();}
unsigned char	htod(unsigned char c);
int				writeFile(int fd,const std::string& body);

#endif