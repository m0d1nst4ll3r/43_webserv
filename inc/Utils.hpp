/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Utils.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ltourbe <ltourbe@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/27 16:58:14 by ltourbe           #+#    #+#             */
/*   Updated: 2026/12/03 19:39:53 by ltourbe          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>
#include <set>
#include "Config.hpp"

void	validate_semicolon(const std::string& line, const std::string& name);
void	checkDuplicate(std::set<std::string>& directives, const std::string& name);
void	validate_server_config(const Config& config);
void	validate_location_config(const LocationConfig& location);
template<typename T>std::string	toString(const T& var) {std::stringstream ss; ss << var; return ss.str();}
unsigned char	htod(unsigned char c);

#endif