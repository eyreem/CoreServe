#ifndef LOCATION_HPP
#define LOCATION_HPP

#include "../webserver.hpp"

class Server;
class Location
{
    private:
        std::string path;
        std::string root;
        std::string uploadStore;
        std::map<std::string, std::string> cgiPass;
        std::vector<std::string> allowMethods;
        std::vector<std::string> index;
        std::pair<int, std::string> redirection;
        bool autoindex;
    public:
        Location(); 
        std::string& getpath();
        std::string& getroot();
        std::string& getuploadstore();
        std::map<std::string, std::string>& getcgipass();
        std::vector<std::string>& getallowmethods();
        std::vector<std::string>& getindex();
        std::pair<int, std::string>& getredirection();
        bool& getautoindex();
        
        void    parsPath(std::vector<std::string> &token, size_t &i, Server& server);
        void    parsRoot(std::vector<std::string> &token, size_t &i);
        void    parsAllowMethods(std::vector<std::string> &token, size_t &i);
        void    parsAutoIndex(std::vector<std::string> &token, size_t &i);
        void    parsIndex(std::vector<std::string> &token, size_t &i);
        void    parsRedirection(std::vector<std::string> &token, size_t &i);
        void    parsUploadStore(std::vector<std::string> &token, size_t &i);
        void    parsCgiPass(std::vector<std::string> &token, size_t &i);
        void    fillDefaults(Server& server);    
};

void parsingConfigFile(std::string path, std::vector<Server> &servers);

#endif
