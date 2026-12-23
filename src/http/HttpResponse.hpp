#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h> 
#include <stdlib.h>
#include <time.h>

#include "HttpRequest.hpp"
#include "../config/Server.hpp"   
#include "../config/Location.hpp" 

class Server;
class Location;
class CGI;
class ClientInfo;

class HttpResponse 
{
    private:
        std::string _httpversion;
        HttpRequest _request;
        Server&     _server;   
        Location* _location;  
        int         _statusCode;
        std::string _reasonPhrase;
        std::string _body;
        std::map<std::string, std::string> _headers;
        std::map<int, std::string>         _statusMap;
        std::string _contentType;
        std::string _contentLength;
        
        std::string responseFilePath; 

        int         _client_fd;
        int         _fdepoll;
        std::map<int, int>& _cgiToClient;
        std::map<int, ClientInfo>& _map;

        bool        _isMethodAllowed(const std::string& method);
        void        _loadErrorPage();                             
        std::string _generateAutoindex(const std::string& path); 
        std::string _buildFullPath();
        void        _matchLocation();                           
        bool        _isCgiFile(const std::string& path);
        bool        _runCgi(CGI& cgi, bool writeBody);
        void        _applyCgiHeaders(const std::map<std::string, std::string>& cgiHeaders);

    public:
        HttpResponse(HttpRequest req, Server& srv, int client_fd, int fdepoll, std::map<int, int>& cgiToClient, std::map<int, ClientInfo>& map);                
        void sethttpversion(std::string httpversion);
        void setreasonPhrase();
        void fill_statusmap();
        void setContentType(const std::string& path);
        void setContentLength(size_t value);
        
        void readfile(std::string& path);
        void handleGet();
        void handlePost();
        void handleDelete();

        std::string buildResponse();
        std::string generateFinalResponse();
        std::string getResponseFilePath() const;
        void setHeader(const std::string& key, const std::string& value);
        std::string generateCgiResponse(CGI& cgi);
        bool checkPermission(const std::string& path);
};

#endif
