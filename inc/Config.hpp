#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <cctype>
#include <limits>
#include <algorithm>

#include "LocationConfig.hpp"

struct ListenAddress
{
	std::string interface;

	int port;
};

class Config
{
	public:
        
		Config ();
		~Config();
		Config(const Config& toCopy);
		Config& operator=(const Config& op);

		std::vector<ListenAddress> listens;
		std::string serverName;
		std::string root;
		std::string index;

		std::map<int, std::string> errorPages;
		unsigned long maxBodySize;

		std::vector<LocationConfig> locations;
};

#endif
