/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LocationConfig.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ltourbe <ltourbe@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/23 16:33:42 by ltourbe           #+#    #+#             */
/*   Updated: 2026/10/27 18:02:34 by ltourbe          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "LocationConfig.hpp"

LocationConfig::LocationConfig()
	: redirectCode(0), redirect(""), autoindex(false), uploadEnabled(false)
{
}

LocationConfig::~LocationConfig()
{
}

LocationConfig::LocationConfig(const LocationConfig& toCopy)
: path(toCopy.path),
	allowedMethods(toCopy.allowedMethods),
	redirectCode(toCopy.redirectCode),
	redirect(toCopy.redirect),
	root(toCopy.root),
	autoindex(toCopy.autoindex),
	index(toCopy.index),
	uploadEnabled(toCopy.uploadEnabled),
	uploadStore(toCopy.uploadStore),
	cgiExtension(toCopy.cgiExtension),
	cgiExecutable(toCopy.cgiExecutable)
{
}

LocationConfig& LocationConfig::operator=(const LocationConfig& op)
{
	if (this != &op)
	{
		path = op.path;
		allowedMethods = op.allowedMethods;
		redirectCode = op.redirectCode;
		redirect = op.redirect;
		root = op.root;
		autoindex = op.autoindex;
		index = op.index;
		uploadEnabled = op.uploadEnabled;
		uploadStore = op.uploadStore;
		cgiExtension = op.cgiExtension;
		cgiExecutable = op.cgiExecutable;
	}
	return *this;
}