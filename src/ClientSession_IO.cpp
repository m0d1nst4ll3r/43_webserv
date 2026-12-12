#include "ClientSession.hpp"
#include "ServerConfig.hpp"
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cerrno>

namespace
{
	// Test file existence, type, and specific perms
	FileStatus	_testFile(const std::string& filePath, int mode)
	{
		// Test file is regular file, and not dir
		struct stat info;
		if (::stat(filePath.c_str(), &info))
		{
			if (errno == EACCES || errno == EPERM)
				return NOPERMS;
			if (errno == ENOENT || errno == ENOTDIR)
				return NOEXIST;
			return UNKNOWNERR;
		}
		if (S_ISDIR(info.st_mode))
			return ISFOLDER;
		if (!S_ISREG(info.st_mode))
			return NOREG;

		if (::access(filePath.c_str(), mode))
		{
			if (errno == EACCES || errno == EPERM)
				return NOPERMS;
			if (errno == ENOENT || errno == ENOTDIR)
				return NOEXIST;
			return UNKNOWNERR;
		}
		return SUCCESS;
	}

	// Test file existence, perms, type, size
	FileStatus	_testFileRead(const std::string& filePath, off_t maxSize)
	{
		struct stat info;
		if (::stat(filePath.c_str(), &info))
		{
			if (errno == EACCES || errno == EPERM)
				return NOPERMS;
			if (errno == ENOENT || errno == ENOTDIR)
				return NOEXIST;
			return UNKNOWNERR;
		}
		if (S_ISDIR(info.st_mode))
			return ISFOLDER;
		if (!S_ISREG(info.st_mode))
			return NOREG;
		if (info.st_size > maxSize)
			return TOOBIG;
		return SUCCESS;
	}
}

FileStatus	ClientSession::_testFilePost(const std::string& filePath)
{
	struct stat info;
	std::size_t	filename = filePath.find_last_of('/');
	std::string	parent = filePath.substr(0, filename);

	// Check parent directory
	if (stat(parent.c_str(), &info) == -1)
	{
		if (errno == ENOENT)
			return NOEXIST;
		if (errno == EACCES)
			return NOPERMS;
		return UNKNOWNERR;
	}
	// Check if it's a directory
	if (!S_ISDIR(info.st_mode))
		return NOREG;

	// Check target if it already exists
	if (stat(filePath.c_str(), &info) == 0)
	{
		if (!S_ISREG(info.st_mode))
			return NOREG;
	}
	else
	{
		if (errno == EACCES)
			return NOPERMS;
		if (errno != ENOENT)
			return UNKNOWNERR;
	}
	return SUCCESS;
}

FileStatus	ClientSession::_testFileCGI(const std::string& scriptPath, const std::string& binPath)
{
	// If there is no interpreter, script has to be executable by itself
	if (binPath.empty())
		return _testFile(scriptPath, X_OK);

	// If there is interpreter, test script read perms and bin exec perms
	FileStatus	ret = _testFile(scriptPath, R_OK);
	if (ret != SUCCESS)
		return ret;
	ret = _testFile(binPath, X_OK);
	return ret;
}

FileStatus	ClientSession::_readFile(const std::string& filepath, std::string& buf)
{
	buf.clear();

	// Test with stat
	FileStatus	ret = _testFileRead(filepath, static_cast<off_t>(_serverConfig.fileMaxLength));
	if (ret != SUCCESS)
		return ret;

	// Open file
	int fd = ::open(filepath.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);

	if (fd == -1)
	{
		if (errno == EACCES || errno == EPERM)
			return NOPERMS;
		if (errno == ENOENT || errno == ENOTDIR)
			return NOEXIST;
		return UNKNOWNERR;
	}

	FileDescriptor file(fd);

	// Read file
	const size_t	bufsize = 16384; // 16 kiB
	char			cbuf[bufsize];
	ssize_t			readret;

	while (1)
	{
		readret = ::read(file.fd, cbuf, bufsize);
		if (readret == 0)
			return SUCCESS;
		if (readret == -1)
			return UNKNOWNERR; // Not allowed to check errno
		if (buf.size() + readret > _serverConfig.fileMaxLength)
			return TOOBIG;
		buf.append(cbuf, readret);
	}
}

bool	ClientSession::_getFileInfo(const std::string& filePath, FileInfo& fileInfo, bool& isDir)
{
	struct stat	info;

	if (::stat(filePath.c_str(), &info))
		return false;
	fileInfo.mtim = info.st_mtim.tv_sec;
	fileInfo.size = info.st_size;
	isDir = S_ISDIR(info.st_mode);
	return true;
}

// Reads dir and stores results in files vector
// Does not include hidden files (files starting with '.')
FileStatus	ClientSession::_readDir(const std::string& dirPath, std::map<std::string, FileInfo>& files, std::map<std::string, std::time_t>& directories)
{
	files.clear();
	directories.clear();
	errno = 0;

	// Open dir
	DIR*	dirp = ::opendir(dirPath.c_str());
	if (!dirp)
	{
		if (errno == EACCES)
			return NOPERMS;
		if (errno == ENOENT)
			return NOEXIST;
		return UNKNOWNERR;
	}

	// Read dir
	struct dirent*	dirs;
	while (1)
	{
		dirs = ::readdir(dirp);
		if (!dirs)
		{
			if (errno)
			{
				files.clear();
				return UNKNOWNERR;
			}
			return SUCCESS;
		}
		// Ignore hidden files
		if (dirs->d_name[0] != '.')
		{
			std::string fileName = dirs->d_name;
			std::string	filePath = dirPath + '/' + fileName;
			FileInfo	fileInfo;
			bool		isDir;
			if (!_getFileInfo(filePath, fileInfo, isDir))
			{
				files.clear();
				directories.clear();
				return UNKNOWNERR;
			}
			// Directory
			if (isDir)
				directories[fileName + '/'] = fileInfo.mtim;
			// File
			else
				files[fileName] = fileInfo;
		}
	}
}
