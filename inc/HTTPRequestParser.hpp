#ifndef HTTPREQUESTPARSER_HPP
#define HTTPREQUESTPARSER_HPP

#include "HTTPRequest.hpp"

class HTTPRequestParser
{
	public:

		static HTTPRequest request_parser(const std::string& input);
	
	private:
	
		HTTPRequest			_request;

		void				_requestline_parser(const std::string& line);
		void				_headers_parser(const std::string& headers);
		static bool			_isTokenCharacter(char character);
		static unsigned char	_hexToDecimal(unsigned char character);
		static bool			_checkPercent(const std::string& value);
		static bool			_decodePercent(std::string& value);
		static void			_normalizePath(std::string& path);
		static bool			_decodeTargetPath(const std::string& path, std::string& target, std::string& query);
		bool				_connectionParsing(std::string value);
		bool				_checkToken(std::string& token);
};

#endif /* HTTPREQUESTPARSER_HPP */
