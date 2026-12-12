#ifndef FILEDESCRIPTOR_HPP
#define FILEDESCRIPTOR_HPP

class FileDescriptor
{
	public:

	const int fd;

	FileDescriptor(int fd);
	~FileDescriptor();

	private:

	// FileDescriptor objects cannot be copied
	FileDescriptor(const FileDescriptor&);
	FileDescriptor& operator=(const FileDescriptor&);

};

#endif /* FILEDESCRIPTOR_HPP */
