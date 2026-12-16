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
	cgiMethods(toCopy.cgiMethods),
	redirectCode(toCopy.redirectCode),
	redirect(toCopy.redirect),
	root(toCopy.root),
	autoindex(toCopy.autoindex),
	index(toCopy.index),
	uploadEnabled(toCopy.uploadEnabled),
	deleteEnabled(toCopy.deleteEnabled),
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
		cgiMethods = op.cgiMethods;
		redirectCode = op.redirectCode;
		redirect = op.redirect;
		root = op.root;
		autoindex = op.autoindex;
		index = op.index;
		uploadEnabled = op.uploadEnabled;
		deleteEnabled = op.deleteEnabled;
		cgiExtension = op.cgiExtension;
		cgiExecutable = op.cgiExecutable;
	}
	return *this;
}
