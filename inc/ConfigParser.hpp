#ifndef CONFIGPARSER_HPP
#define CONFIGPARSER_HPP

#include "Config.hpp"
#include "ServerConfig.hpp"
#include <string>
#include <vector>

class ConfigParser
{
	public:

		static std::vector<Config> parse(const std::string& filename, const ServerConfig& serverConfig);

	private:

		// Non-instantiable class
		ConfigParser();

		static void push_location_path(LocationConfig& location, const std::string& line);
		static void push_allowed_methods(std::vector<std::string>& allowed_methods, const std::string& line, const ServerConfig& serverConfig);
		static void push_bool(bool& location, const std::string& line, const std::string& name);
		static void push_redirect(LocationConfig& location, const std::string& line);

};

#endif /* CONFIGPARSER_HPP */
