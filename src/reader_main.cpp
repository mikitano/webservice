#include <iostream>
#include <exception>
#include "config/reader/ConfigReader.hpp"

int main(int argc, char **argv)
{
    if (argc != 2)
	{
		std::cerr << "Usage: ./webserv <config_file>" << std::endl;
		return 1;
	}
    try
    {
        ConfigReader reader(argv[1]);
        Config config = reader.readConfig();

        std::cout << "Configuration loaded successfully!" << std::endl;
        std::cout << "Number of servers: "
                  << config.getServers().size() << std::endl;

        const std::vector<ServerConfig>& servers = config.getServers();

        for (std::size_t i = 0; i < servers.size(); i++)
        {
            std::cout << "\nServer " << i + 1 << std::endl;
            std::cout << "Host: " << servers[i].getHost() << std::endl;
            std::cout << "Port: " << servers[i].getPort() << std::endl;
            std::cout << "Client max: " << servers[i].getClientMaxBodySize() << std::endl;
            std::cout << "Number of locations: "
                      << servers[i].getLocations().size() << std::endl;

            const std::vector<LocationConfig>& locations =
                servers[i].getLocations();

            for (std::size_t j = 0; j < locations.size(); j++)
            {
                std::cout << "  Location: "
                          << locations[j].getPath() << std::endl;
                std::cout << "  Root: "
                          << locations[j].getRoot() << std::endl;
                std::cout << "  Client max: "
                          << locations[j].getClientMaxBodySize() << std::endl;
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Configuration loading failed: "
                  << e.what() << std::endl;
        return 1;
    }

    return 0;
}