#include "Server.hpp"

void    checkLocation(Server& server)
{
    if (server.getlocation().empty())
    {
        Location defaultLoc;
        defaultLoc.getpath() = "/";
        server.getlocation().push_back(defaultLoc);
    }
    std::vector<Location>& locs = server.getlocation();
    for (size_t k = 0; k < locs.size(); ++k)
    {
        locs[k].fillDefaults(server);
    }
}

void    parServerContent(std::vector<std::string> &token, size_t &i, std::vector<Server> &servers)
{
    if(i >= token.size() || token[i] != "{")
        throw std::runtime_error("Expected {");
    i++;
    Server server;
    while(i < token.size() && token[i] != "}")
    {
        if(token[i] == "listen")
            server.parsPort(token, i);
        else if(token[i] == "host")
            server.parsHost(token ,i);
        else if(token[i] == "server_name")
            server.parsServerName(token,i);
        else if(token[i] == "root")
            server.parsRoot(token, i);
        else if(token[i] == "index")
            server.parsIndex(token, i);
        else if(token[i] == "error_page")
            server.parsErrorPage(token, i);
        else if(token[i] == "client_max_body_size")
            server.parsMaxBody(token, i);
        else if(token[i] == "location")
            server.parsLocation(token, i);
        else
            throw std::runtime_error("Unexpected element: " + token[i]);
    }
    if(i >= token.size() || token[i] != "}")
        throw std::runtime_error("Expected }");        
    checkLocation(server);
    i++;
    servers.push_back(server); 
}

void    parServer(std::vector<std::string> &token, std::vector<Server> &servers)
{
    size_t i = 0;
    while(i < token.size())
    {
        if(token[i] == "server")
        {
            i++;
            if(i >= token.size())
                throw std::runtime_error("Unexpected end of file after 'server' block declaration");
            parServerContent(token, i, servers);
        }
        else
            throw std::runtime_error("Unexpected token: " + token[i]);
    }
}

void    tokenFile(std::string& file, std::vector<std::string> &token)
{
    size_t i = 0;

    while(i < file.length())
    {
        if(file[i] == '#')
        {
            while(i < file.length() && file[i] != '\n')
                i++;
            continue;
        }
        if(file[i] != 32 && (file[i] < 9 || file[i] > 13))
        {
            if(i == 0 || file[i - 1] == 32 || (file[i - 1] >= 9 && file[i - 1] <= 13)
                || file[i - 1] == '}' || file[i - 1] == ';' || file[i - 1] == '{'
                    || file[i] == ';' || file[i] == '{' || file[i] == '}')
                token.push_back("");
            token.back() += file[i];
        }
        i++;
    }
}


void parsingConfigFile(std::string path, std::vector<Server> &servers)
{
    std::ifstream ifile(path.c_str());
    std::vector<std::string> token;
    std::string file;

    if(!ifile.is_open())
        throw (std::runtime_error("can't open Config file \"" + path + "\""));
    std::stringstream buffer;
    buffer << ifile.rdbuf();
    file = buffer.str();
    tokenFile(file, token);
    parServer(token, servers);
    if (servers.empty())
    {
        Server defaultServer;
        Location defaultLoc; 
        defaultLoc.getpath() = "/";
        defaultServer.getlocation().push_back(defaultLoc); 
        servers.push_back(defaultServer);
    }
}

