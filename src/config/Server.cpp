#include "Server.hpp"

Server::Server()
{
    port = 8000;
    host = "127.0.0.1";
    root = ".";
    serverNames.push_back("");
    max_body = 1048576;
    index.push_back("index.html");
    existport = false;
}

void Server::parsPort(std::vector<std::string> &token, size_t &i)
{
    if(existport)
        throw std::runtime_error("Port already defined for this server");
    i++;
    char *tmp = NULL;
    if (i >= token.size())
        throw std::runtime_error("Expected port number");
    port = std::strtol(token[i].c_str(), &tmp, 10);
    if (*tmp)
        throw std::runtime_error("Invalid port number");
    if (port < 1 || port > 65535)
        throw std::runtime_error("Invalid port range");
    i++;
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after port");
    i++;
    existport = true;
}

void Server::parsHost(std::vector<std::string> &token, size_t &i)
{
    i++;
    if (i >= token.size())
        throw std::runtime_error("Expected host address");
    host = token[i];
    i++;
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after host");
    i++;
}

void Server::parsServerName(std::vector<std::string> &token, size_t &i)
{
    i++;
    if (i >= token.size())
        throw std::runtime_error("Expected server name");
    serverNames.clear();
    while (i < token.size() && token[i] != ";")
    {
        for (size_t j = 0; j < serverNames.size(); j++)
        {
            if (token[i] == serverNames[j])
                throw std::runtime_error("Duplicate server name: " + token[i]);
        }
        serverNames.push_back(token[i]);
        i++;
    }
    if (serverNames.empty())
        throw std::runtime_error("Expected at least one server name");
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after server_name");
    i++;
}

void Server::parsRoot(std::vector<std::string> &token, size_t &i)
{
    i++;
    if (i >= token.size())
        throw std::runtime_error("Expected root path");
    root = token[i];
    i++;
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after root");
    i++;
}


void Server::parsErrorPage(std::vector<std::string> &token, size_t &i)
{
    i++;
    if (i >= token.size())
        throw std::runtime_error("Expected error code");
        
    std::vector<int> errorCodes;
    std::string path;
    
    while (i < token.size())
    {
        char *ptr = NULL;
        long code = std::strtol(token[i].c_str(), &ptr, 10);
        
        if (*ptr != '\0')
        {
            break;
        }
        
        errorCodes.push_back((int)code);
        i++;
    }
    
    if (errorCodes.empty())
        throw std::runtime_error("Expected at least one error code");
        
    if (i >= token.size())
        throw std::runtime_error("Expected path for error_page");
        
    path = token[i];
    i++;
    
    for (size_t j = 0; j < errorCodes.size(); j++)
    {
        if (errorCodes[j] < 400 || errorCodes[j] > 599)
            throw std::runtime_error("Invalid error code");
        errorPage[errorCodes[j]] = path;
    }
    
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after error_page");
    i++;
}

void Server::parsMaxBody(std::vector<std::string> &token, size_t &i)
{
    i++;
    if (i >= token.size())
        throw std::runtime_error("Expected max body size");  
    std::string value = token[i];
    char *ptr = NULL;
    long size = std::strtol(value.c_str(), &ptr, 10);
    size_t multiplier = 1;
    if (*ptr != '\0')
    {
        if ((*ptr == 'G' || *ptr == 'g') && *(ptr + 1) == '\0')
            multiplier = 1024 * 1024 * 1024;
        if ((*ptr == 'M' || *ptr == 'm') && *(ptr + 1) == '\0')
            multiplier = 1024 * 1024;
        else if ((*ptr == 'K' || *ptr == 'k') && *(ptr + 1) == '\0')
            multiplier = 1024;
        else
            throw std::runtime_error("Invalid max body size unit");
    }
    max_body = size * multiplier;
    i++;
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after client_max_body_size");
    i++;
}

void Server::parsIndex(std::vector<std::string> &token, size_t &i)
{
    i++;
    if (i >= token.size())
        throw std::runtime_error("Expected index file");
    index.clear();
    while (i < token.size() && token[i] != ";")
    {
        index.push_back(token[i]);
        i++;
    }
    if (index.empty())
        throw std::runtime_error("Expected at least one index file");
    if (i >= token.size() || token[i] != ";")
        throw std::runtime_error("Expected ';' after index");
    i++; 
}

void Server::parsLocation(std::vector<std::string> &token, size_t &i)
{
    Location loc;
    loc.parsPath(token, i, *this);
    while (i < token.size() && token[i] != "}")
    {
        if (token[i] == "root")
            loc.parsRoot(token, i);
        else if (token[i] == "allow_methods")
            loc.parsAllowMethods(token, i);
        else if (token[i] == "autoindex")
            loc.parsAutoIndex(token, i);
        else if (token[i] == "index")
            loc.parsIndex(token, i);
        else if (token[i] == "return")
            loc.parsRedirection(token, i);
        else if (token[i] == "upload_store")
            loc.parsUploadStore(token, i);
        else if (token[i] == "cgi_pass")
            loc.parsCgiPass(token, i);
        else
            throw std::runtime_error("Unexpected directive in location: " + token[i]);
    }
    if (i >= token.size() || token[i] != "}")
        throw std::runtime_error("Expected '}' to close location block");
    i++;
    location.push_back(loc);
}


int& Server::getport()
{
    return port;
}

std::string& Server::gethost()
{
    return host;
}

std::vector<std::string>& Server::getservernames()
{
    return serverNames;
}

std::string& Server::getroot()
{
    return root;
}

size_t& Server::getmaxBody()
{
    return max_body;
}

std::vector<std::string>& Server::getindex()
{
    return index;
}

std::vector<Location>& Server::getlocation()
{
    return location;
}

std::map<int ,std::string> & Server::geterrorpage()
{
    return errorPage;
}


