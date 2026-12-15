#include "WebServer.hpp"
#include "Color.hpp"
#include <string>
#include <iostream>

int	main(int argc, char **argv)
{
	try
	{
		WebServer webServ(std::string(argc > 1 ? argv[1] : "config.conf"));
		webServ.openListenSockets();
		webServ.run();
		return webServ.getReturnvalue();
	}
	catch(const std::exception& e)
	{
		std::cerr << Color::RED << "Critical Error" << Color::RESET << ": " << e.what() << "\nServer shutting down...\n";
		return 1;
	}
}
