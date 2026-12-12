#ifndef PIPE_HPP
#define PIPE_HPP

class Pipe
{
	public:

	Pipe();
	~Pipe();

	int	readEnd();
	int	writeEnd();

	void	closeRead();
	void	closeWrite();

	private:

	// Pipe objects cannot be copied
	Pipe(const Pipe&);
	Pipe& operator=(const Pipe&);

	int	_readEnd;
	int	_writeEnd;
};

#endif /* PIPE_HPP */
