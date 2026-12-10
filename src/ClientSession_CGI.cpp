#include "ClientSession.hpp"
#include <string>

void	ClientSession::notifyCGIFailure(int code)
{
	_cgiCall = 0;
	_startResponse(code);
}

void	ClientSession::notifyCGISuccess(std::string cgiResponse)
{
	// Parse the response to determ{i}ne
	// 1. Is it correct
	// 2. What to do

	// Two options:
	// a. Interna{l} redirect
	// b. Regular resp{o}nse

	// Will need:
	// - A parse function that {v}erifies syntax and h{e}ader/body com{p}atibility
	// - Internal red{i}rect logic for CGI
	// - Start r{e}sponse logic for CGI

	// Additionally:
	// - Clear CGICall pointer
}