
#include <iostream>
#include <string>
#include <vector>
#include <exception>
#include <map>

#include "config/lexer/Lexer.hpp"
#include "config/parser/Parser.hpp"
#include "config/model/Config.hpp"
#include "config/model/ServerConfig.hpp"
#include "config/model/LocationConfig.hpp"

void printConfig(const Config& config)
{
	const std::vector<ServerConfig>& servers = config.getServers();

	std::cout << "\n========== CONFIG ==========\n";
	std::cout << "Total servers: " << servers.size() << "\n";

	for (std::size_t i = 0; i < servers.size(); i++)
	{
		const ServerConfig& server = servers[i];

		std::cout << "\n========== SERVER "
				  << i + 1 << " ==========\n";

		std::cout << "Port: " << server.getPort() << "\n";

		std::cout << "Server names:\n";
		const std::vector<std::string>& names = server.getServerNames();
		for (std::size_t j = 0; j < names.size(); j++)
			std::cout << "  - " << names[j] << "\n";

		std::cout << "Client max body size: "
				  << server.getClientMaxBodySize() << " bytes\n";

		std::cout << "Error pages:\n";
		const std::map<int, std::string>& errors = server.getErrorPages();
		for (std::map<int, std::string>::const_iterator it = errors.begin();
			 it != errors.end(); ++it)
		{
			std::cout << "  - " << it->first
					  << " -> " << it->second << "\n";
		}

		const std::vector<LocationConfig>& locations = server.getLocations();

		std::cout << "\nTotal locations: "
				  << locations.size() << "\n";

		for (std::size_t j = 0; j < locations.size(); j++)
		{
			const LocationConfig& location = locations[j];

			std::cout << "\n  ------ LOCATION "
					  << location.getPath() << " ------\n";

			std::cout << "  Root: " << location.getRoot() << "\n";

			std::cout << "  Index:\n";
			const std::vector<std::string>& indexes = location.getIndex();
			for (std::size_t k = 0; k < indexes.size(); k++)
				std::cout << "    - " << indexes[k] << "\n";

			std::cout << "  Allowed methods:\n";
			const std::vector<std::string>& methods = location.getAllowedMethods();
			for (std::size_t k = 0; k < methods.size(); k++)
				std::cout << "    - " << methods[k] << "\n";

			std::cout << "  Autoindex: "
					  << (location.getAutoindex() ? "on" : "off") << "\n";

			std::cout << "  Upload store: "
					  << location.getUploadStore() << "\n";

			std::cout << "  CGI:\n";
			const std::map<std::string, std::string>& cgi = location.getCgi();
			for (std::map<std::string, std::string>::const_iterator it = cgi.begin();
				 it != cgi.end(); ++it)
			{
				std::cout << "    - " << it->first
						  << " -> " << it->second << "\n";
			}

			if (location.hasReturn())
			{
				std::cout << "  Return: "
						  << location.getReturnCode()
						  << " -> " << location.getReturnUrl() << "\n";
			}
		}
	}
}

// int main()
// {
// 	try
// 	{
// 		std::string content =
// 			"server {\n"
// 			"    listen 8080;\n"
// 			"    server_name localhost example.com;\n"
// 			"    client_max_body_size 10M;\n"
// 			"    error_page 404 /errors/404.html;\n"
// 			"    error_page 500 502 /errors/50x.html;\n"
// 			"\n"
// 			"    location / {\n"
// 			"        root ./www;\n"
// 			"        index index.html index.htm;\n"
// 			"        allow_methods GET POST GET;\n"
// 			"        autoindex off;\n"
// 			"    }\n"
// 			"\n"
// 			"    location /uploads {\n"
// 			"        root ./www;\n"
// 			"        allow_methods GET POST DELETE;\n"
// 			"        upload_store ./www/uploads;\n"
// 			"        autoindex on;\n"
// 			"    }\n"
// 			"\n"
// 			"    location /old-page {\n"
// 			"        return 301 /;\n"
// 			"    }\n"
// 			"\n"
// 			"    location /cgi-bin {\n"
// 			"        root ./www;\n"
// 			"        allow_methods GET POST;\n"
// 			"        cgi .py /usr/bin/python3;\n"
// 			"        cgi .php /usr/bin/php;\n"
// 			"    }\n"
// 			"}\n"
// 			"\n"
// 			"server {\n"
// 			"    listen 8081;\n"
// 			"    server_name site2.local;\n"
// 			"\n"
// 			"    location / {\n"
// 			"        root ./www/site2;\n"
// 			"        allow_methods GET;\n"
// 			"    }\n"
// 			"}\n";

// 		Lexer lexer;
// 		std::vector<Token> tokens = lexer.tokenize(content);

// 		Parser parser(tokens);
// 		Config config = parser.parse();

// 		std::cout << "Parsing successful!\n";

// 		printConfig(config);
// 	}
// 	catch (const std::exception& e)
// 	{
// 		std::cerr << "Error: " << e.what() << std::endl;
// 		return (1);
// 	}

// 	return (0);
// }

// #include <iostream>
// #include <string>
// #include <vector>
// #include <exception>
// #include <limits>
// #include <map>
// #include "config/lexer/Lexer.hpp"
// #include "config/parser/Parser.hpp"
// #include "config/model/Config.hpp"

// int main()
// {
//     try
//     {
// 		std::string content =
// 			"server {\n"
// 			"    listen 8080;\n"
// 			"    server_name localhost example.com;\n"
// 			"    client_max_body_size 10M;\n"
// 			"    error_page 404 /errors/404.html;\n"
// 			"    error_page 500 502 /errors/server.html;\n"
// 			"\n"
// 			"    location / {\n"
// 			"        root ./www;\n"
// 			"        index index.html index.htm;\n"
// 			"        allow_methods GET POST;\n"
// 			"        autoindex off;\n"
// 			"    }\n"
// 			"\n"
// 			"    location /uploads {\n"
// 			"        root ./www;\n"
// 			"        allow_methods POST DELETE;\n"
// 			"        upload_store ./www/uploads;\n"
// 			"    }\n"
// 			"\n"
// 			"    location /old-page {\n"
// 			"        return 301 /new-page;\n"
// 			"    }\n"
// 			"\n"
// 			"    location /cgi-bin {\n"
// 			"        root ./www;\n"
// 			"        cgi .py /usr/bin/python3;\n"
// 			"        cgi .php /usr/bin/php-cgi;\n"
// 			"    }\n"
// 			"}\n"
// 			"\n"
// 			"server {\n"
// 			"    listen 8081;\n"
// 			"    server_name second.local;\n"
// 			"    client_max_body_size 2M;\n"
// 			"\n"
// 			"    location / {\n"
// 			"        root ./second-site;\n"
// 			"        index home.html;\n"
// 			"        allow_methods GET;\n"
// 			"        autoindex on;\n"
// 			"    }\n"
// 			"}\n";

//         Lexer lexer;
//         std::vector<Token> tokens = lexer.tokenize(content);

//         Parser parser(tokens);
//         Config config = parser.parse();

// 		const std::vector<ServerConfig>& servers = config.getServers();

// 		std::cout << "Total servers: " << servers.size() << std::endl;

// 		for (std::size_t i = 0; i < servers.size(); i++)
// 		{
// 			std::cout << "\nServer " << i + 1 << std::endl;
// 			std::cout << "Port: " << servers[i].getPort() << std::endl;
// 			std::cout << "Body size: " << servers[i].getClientMaxBodySize() << std::endl;
// 			std::cout << "Locations: " << servers[i].getLocations().size() << std::endl;

// 			const std::vector<LocationConfig>& locations = servers[i].getLocations();
// 			for (std::size_t j = 0; j < locations.size(); j++)
// 			{
// 				std::cout << "\n  Location: " << locations[j].getPath() << std::endl;
// 				std::cout << "  Root: " << locations[j].getRoot() << std::endl;
// 				std::cout << "  Index count: " << locations[j].getIndex().size() << std::endl;
// 				std::cout << "  Allowed methods: "
// 						<< locations[j].getAllowedMethods().size() << std::endl;
// 				std::cout << "  CGI count: " << locations[j].getCgi().size() << std::endl;
// 				std::cout << "  Has return: " << locations[j].hasReturn() << std::endl;
// 			}
// 		}

//         std::cout << "Parsing successful!" << std::endl;
//     }
//     catch (const std::exception& e)
//     {
//         std::cerr << "Parsing failed: " << e.what() << std::endl;
//         return (1);
//     }
//     return (0);
// }


#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "config/lexer/Lexer.hpp"
#include "config/lexer/Token.hpp"
#include "config/parser/Parser.hpp"
#include "config/model/Config.hpp"
#include "config/model/ServerConfig.hpp"

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ./webserv <config_file>" << std::endl;
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file.is_open())
    {
        std::cerr << "Error: Could not open configuration file" << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();

    try
    {
        Lexer lexer;
        std::vector<Token> tokens = lexer.tokenize(content);

        Parser parser(tokens);
        Config config = parser.parse();

        const std::vector<ServerConfig>& servers = config.getServers();

        for (std::size_t i = 0; i < servers.size(); i++)
        {
            std::cout << "Server " << i + 1 << std::endl;
            std::cout << "Host: " << servers[i].getHost() << std::endl;
            std::cout << "Port: " << servers[i].getPort() << std::endl;
        }

        std::cout << "Parsing successful!" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Parsing failed: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}







