/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LocationParser.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ltourbe <ltourbe@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/26 19:11:20 by ltourbe           #+#    #+#             */
/*   Updated: 2026/12/03 18:42:29 by ltourbe          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ConfigParser.hpp"
#include "Utils.hpp"

void ConfigParser::push_location_path(LocationConfig& location, const std::string& line)
{
	std::istringstream stream(line);
	std::string directive;

	if (!(stream >> directive) || directive != "location")
		throw std::runtime_error("Error: invalid location path directive.");

	std::size_t directiveStart = line.find_first_not_of(" \t\r\n");
	std::size_t pathStart = line.find_first_not_of(" \t\r\n", directiveStart + directive.size());
	std::size_t brace = line.find_last_not_of(" \t\r\n");

	if (brace == std::string::npos || line[brace] != '{')
		throw std::runtime_error("Error: missing final {.");

	if (pathStart == std::string::npos || pathStart >= brace)
		throw std::runtime_error("Error: invalid location path directive.");

	std::size_t pathEnd = line.find_last_not_of(" \t\r\n", brace - 1);
	if (pathEnd == std::string::npos || pathEnd < pathStart)
		throw std::runtime_error("Error: invalid location path directive.");

	std::string rawPath = line.substr(pathStart, pathEnd - pathStart + 1);
	std::string path;

	// Allowing spaces if only between quotes
	if (rawPath[0] == '"' || rawPath[0] == '\'')
	{
		char quote = rawPath[0];
		if (rawPath.size() < 2 || rawPath[rawPath.size() - 1] != quote)
			throw std::runtime_error("Error: invalid location path directive.");
		
		// Transorming /" in " and \\ in '\'
		for (std::size_t i = 1; i + 1 < rawPath.size(); ++i)
		{
			if (rawPath[i] == quote)
				throw std::runtime_error("Error: invalid location path directive.");

			if (rawPath[i] == '\\')
			{
				if (i + 1 == rawPath.size() - 1)
					throw std::runtime_error("Error: invalid location path directive.");

				if (rawPath[i + 1] == quote || rawPath[i + 1] == '\\')
					++i;
			}

			path += rawPath[i];
		}
	}
	else
	{
		if (rawPath.find_first_of(" \t\r\n") != std::string::npos)
			throw std::runtime_error("Error: location paths with spaces must be quoted.");

		path = rawPath;
	}

	if (path.empty() || line.find('{', pathStart) != brace || line.find('}', pathStart) != std::string::npos)
		throw std::runtime_error("Error: invalid location path directive.");

	location.path = path;
}

void ConfigParser::push_allowed_methods(LocationConfig& location, const std::string& line, const ServerConfig& serverConfig)
{	
	if (!location.allowedMethods.empty())
	throw std::runtime_error("Error: duplicate allowed_methods directive.");
	
	std::istringstream stream(line);

	std::string directive;
	std::string allowed;
	std::vector<std::string> methods;
	bool endFound = false;

	if (!(stream >> directive))
		throw std::runtime_error("Error: invalid location allowed methods directive.");

	if (directive != "allowed_methods")
		throw std::runtime_error("Error: invalid location allowed methods directive.");

	while (stream >> allowed)
	{
		if (endFound)
			throw std::runtime_error("Error: unexpected argument after semicolon.");

		if (!allowed.empty() && allowed[allowed.size() - 1] == ';')
		{
			allowed.erase(allowed.size() - 1);
			endFound = true;
		}
		
		if (!allowed.empty() && std::find(serverConfig.serverMethods.begin(), serverConfig.serverMethods.end(), allowed) == serverConfig.serverMethods.end())
			throw std::runtime_error("Error: invalid location allowed method.");
		
		if (std::find(methods.begin(), methods.end(), allowed) != methods.end())
			throw std::runtime_error("Error: duplicate allowed methods.");

		methods.push_back(allowed);
	}
	
	if (!endFound)
		throw std::runtime_error("Error: missing final semicolon.");

	if (methods.size() > 3)
		throw std::runtime_error("Error: too many arguments in location allowed methods.");

	location.allowedMethods = methods;
}

void ConfigParser::push_bool(bool& location, const std::string& line, const std::string& name)
{
	validate_semicolon(line, name);

	std::istringstream stream(line);
	
	std::string directive;
	std::string set;
	std::string	extra;

	if (!(stream >> directive >> set))
		throw std::runtime_error("Error: invalid location " + name + " directive.");

	if (directive != name)
		throw std::runtime_error("Error: invalid location " + name + " directive.");

	if (stream >> extra)
		throw std::runtime_error("Error: too many arguments in location " + name + ".");
	
	if (set == "on;")
		location = true;
	else if (set == "off;")
		location = false;
	else
		throw std::runtime_error("Error: wrong argument in location " + name + ".");	
}

void ConfigParser::push_redirect(LocationConfig& location, const std::string& line)
{
	validate_semicolon(line, "redirect");

	std::istringstream stream(line);
	
	std::string directive;
	std::string code;
	std::string url;
	std::string	extra;
	int	codeConversion;

	if (!(stream >> directive >> code >> url))
		throw std::runtime_error("Error: invalid location redirect directive.");

	if (directive != "return")
		throw std::runtime_error("Error: invalid location redirect directive.");

	if (stream >> extra)
		throw std::runtime_error("Error: too many arguments in location redirect.");

	for (std::size_t i = 0; i < code.size(); i++)
	{
		if (!std::isdigit(static_cast<unsigned char>(code[i])))
			throw std::runtime_error("Error: invalid redirect status code.");
	}
		
	std::istringstream codeStream(code);
		
	if (!(codeStream >> codeConversion) || (codeConversion != 301 && codeConversion != 302 && codeConversion != 303 && codeConversion != 307 && codeConversion != 308))
		throw std::runtime_error("Error: invalid redirect status code.");

	if (location.redirectCode != 0 || !location.redirect.empty())
		throw std::runtime_error("Error: duplicate redirect directive.");

	url.erase(url.size() - 1);
	
	location.redirectCode = codeConversion;
	location.redirect = url;
}