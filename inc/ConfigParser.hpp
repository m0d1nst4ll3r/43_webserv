/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigParser.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ltourbe <ltourbe@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/23 16:46:13 by ltourbe           #+#    #+#             */
/*   Updated: 2026/12/03 16:50:29 by ltourbe          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONFIGPARSER_HPP
#define CONFIGPARSER_HPP

#include <string>
#include <vector>
#include "Config.hpp"
#include "ServerConfig.hpp"

class ConfigParser
{
	public:

		static std::vector<Config> parse(const std::string& filename, const ServerConfig& serverConfig);

	private:
	
		static void push_location_path(LocationConfig& location, const std::string& line);
		static void push_allowed_methods(LocationConfig& location, const std::string& line, const ServerConfig& serverConfig);
		static void push_bool(bool& location, const std::string& line, const std::string& name);
		static void push_redirect(LocationConfig& location, const std::string& line);

};

#endif