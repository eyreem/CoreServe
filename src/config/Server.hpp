#ifndef SERVER_HPP
#define SERVER_HPP

#include "../webserver.hpp"

class Location;
class Server
{
    private:
        std::string              host;
        std::string              root;
        std::vector<std::string>              serverNames;
        std::map<int, std::string>              errorPage;
        int                      port;
        size_t            max_body;
        std::vector<std::string> index;
        std::vector<Location>    location;
        bool                     existport;
    public:
        Server();
        int&                      getport();
        std::string&              gethost();
        std::vector<std::string>&              getservernames();
        std::string&              getroot();
        size_t&            getmaxBody();
        std::vector<std::string>& getindex();
        std::vector<Location>&    getlocation();
        std::map<int, std::string>&              geterrorpage();
        void                      parsPort(std::vector<std::string> &token, size_t &i);
        void                      parsHost(std::vector<std::string> &token, size_t &i);
        void                      parsServerName(std::vector<std::string> &token, size_t &i);
        void                      parsRoot(std::vector<std::string> &token, size_t &i);
        void                      parsErrorPage(std::vector<std::string> &token, size_t &i);
        void                      parsMaxBody(std::vector<std::string> &token, size_t &i);
        void                      parsIndex(std::vector<std::string> &token, size_t &i);
        void                      parsLocation(std::vector<std::string> &token, size_t &i);
};

#endif
