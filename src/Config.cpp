/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ltourbe <ltourbe@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/23 16:34:40 by ltourbe           #+#    #+#             */
/*   Updated: 2026/10/28 18:48:57 by ltourbe          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Config.hpp"

Config::Config()
	: maxBodySize(10 * 1024 * 1024)
{
}

Config::~Config()
{
}

Config::Config(const Config& toCopy)
: listens(toCopy.listens),
	serverName(toCopy.serverName),
	root(toCopy.root),
	index(toCopy.index),
	errorPages(toCopy.errorPages),
	maxBodySize(toCopy.maxBodySize),
	locations(toCopy.locations)
{
}

Config& Config::operator=(const Config& op)
{
	if (this != &op)
	{
		listens = op.listens;
		serverName = op.serverName;
		root = op.root;
		index = op.index;
		errorPages = op.errorPages;
		maxBodySize = op.maxBodySize;
		locations = op.locations;
	}
	return *this;
}