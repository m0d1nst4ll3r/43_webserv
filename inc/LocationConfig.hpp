#ifndef LOCATIONCONFIG_HPP
#define LOCATIONCONFIG_HPP

#include <string>
#include <vector>

class LocationConfig
{
	public:
		
		LocationConfig();
		~LocationConfig();
		LocationConfig(const LocationConfig& toCopy);
		LocationConfig& operator=(const LocationConfig& op);

		std::string path;
		std::vector<std::string> allowedMethods;
		std::vector<std::string> cgiMethods;

		int redirectCode;
		std::string redirect;

		std::string root;

		bool autoindex;
		std::string index;

		bool uploadEnabled;
		bool deleteEnabled;

		std::string cgiExtension;
		std::string cgiExecutable;
};

#endif /* LOCATIONCONFIG_HPP */
