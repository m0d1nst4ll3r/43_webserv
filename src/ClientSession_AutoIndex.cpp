#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include <sys/types.h>
#include <string>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <map>

namespace
{
	std::string	_getDateStr(const std::time_t& date)
	{
		struct tm*	time = localtime(&date);
		char		buffer[64] = {0};
		if (time)
			strftime(buffer, sizeof(buffer), "%d-%b-%y %H:%M", time);
		return buffer;
	}

	std::string	_getSizeStr(const off_t& size)
	{
		std::ostringstream	stream;
		stream << std::right << std::setw(20) << size;
		return stream.str();
	}

	std::string	_getDisplayName(std::string fileName, size_t& charCount)
	{
		size_t	cutPos;

		charCount = 0;
		for (size_t i = 0; fileName[i]; ++i)
		{
			if ((static_cast<unsigned char>(fileName[i]) & 0xC0) != 0x80) // ASCII/UTF-8 character
			{
				charCount++;
				if (charCount == 48)
					cutPos = i;
				else if (charCount > 50)
				{
					charCount--;
					return fileName.substr(0, cutPos) + "...";
				}
			}
		}
		return fileName;
	}

	std::string	_buildFileLine(bool isDir, const std::string& fileName, const std::time_t& date, const off_t& size)
	{
		// Truncate filename
		size_t		displayNameSize;
		std::string	displayName = _getDisplayName(fileName, displayNameSize);

		// Build date string
		std::string	dateStr = _getDateStr(date);

		// Build size string
		std::string sizeStr;
		if (isDir)
			sizeStr = std::string(19, ' ') + '-';
		else
			sizeStr = _getSizeStr(size);

		// Build line
		return std::string("<a href=\"" + fileName + "\">" + displayName + "</a>" + std::string(50 - displayNameSize + 1, ' ') + dateStr + sizeStr + '\n');
	}
}

// Builds full HTML directory listing page
// Page has pretty indentation by choice (yes we waste some bytes)
std::string	ClientSession::_buildAutoIndexPage(std::string dirPath, const std::map<std::string, FileInfo>& files, const std::map<std::string, std::time_t> directories)
{
	std::string	fullPage;

	// Add trailing '/' to indexed dir
	if (dirPath[dirPath.size() - 1] != '/')
		dirPath.push_back('/');

	// Build page title and header
	fullPage.append("<!DOCTYPE html>\n");
	fullPage.append("<html>\n");
	fullPage.append("  <head>\n");
	fullPage.append("    <title>Index of " + dirPath + "</title>\n");
	fullPage.append("  </head>\n");
	fullPage.append("  <body>\n");
	fullPage.append("    <h1>Index of " + dirPath + "</h1>\n");
	fullPage.append("    <hr>\n<pre>");
	// Include "../" line for non-root directories
	if (dirPath.size() > 1)
		fullPage.append("<a href=\"../\">../</a>\n");
	// List directories
	for (std::map<std::string, std::time_t>::const_iterator it = directories.begin(); it != directories.end(); ++it)
		fullPage.append(_buildFileLine(true, it->first, it->second, 0));
	// List files
	for (std::map<std::string, FileInfo>::const_iterator it = files.begin(); it != files.end(); ++it)
		fullPage.append(_buildFileLine(false, it->first, it->second.mtim, it->second.size));
	fullPage.append("</pre>\n");
	fullPage.append("    <hr>\n");
	fullPage.append("  </body>\n");
	fullPage.append("</html>");

	return fullPage;
}

void	ClientSession::_processGETAutoIndex()
{
	std::map<std::string, FileInfo>		files;
	std::map<std::string, std::time_t>	directories;

	FileStatus ret = _readDir(_request->getRealTarget(), files, directories);

	if (ret == NOEXIST)
		_startResponse(404);
	else if (ret == NOPERMS)
		_startResponse(403);
	else if (ret == UNKNOWNERR)
		_startResponse(500);
	else
		_startResponse(200, ".html", _buildAutoIndexPage(_request->getTarget(), files, directories));
}
