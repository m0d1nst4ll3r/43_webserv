## Broken stuff list :

- ~~400 error instead of 404 when DELETE an alreday deleted file.~~

	Constructing the FileDescriptor object too early. So the fd could be < 0 and trigger a 400 error instead of the true error.

- ~~POST to an inexistant directory. Connexion shuted down instead of a correct error.~~

	Same problem.

- GET on a directory throwing a 403 error instead of serving the index.html