#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include <cstring>
#include <cerrno>
#include <cctype>
#include <signal.h>
#include <cstdio>
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <iostream>
#include <fstream>
#include <unistd.h>
#include <cstdlib>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <ctime>

class Server;

#include "config/Server.hpp"
#include "http/HttpRequest.hpp"
#include "http/HttpResponse.hpp"
#include "cgi/Session.hpp"
#include "cgi/CGI.hpp"


#define COLOR_RED "\033[1;31m"
#define COLOR_GREEN "\033[1;32m"
#define COLOR_YELLOW "\033[1;33m"
#define COLOR_BLUE "\033[1;34m"
#define COLOR_ORANGE "\033[38;5;208m"
#define COLOR_BOLD "\033[1m"
#define COLOR_RESET "\033[0m"

extern Session g_sessionManager;
extern bool g_server_running;


typedef std::map<int, std::vector<Server*> > ListenFdMap;

class ClientInfo
{
    public:
    HttpRequest req;
    
    std::vector<Server*> candidates;
    Server*              selected;
    time_t cltime;

    size_t        resp_read;
    std::string   headers; 
    std::string   body_path;
    std::ifstream file;  

    ClientInfo() : selected(NULL), cltime(0), resp_read(0), is_cgi_running(false) {}
    ClientInfo(const ClientInfo& copy)
    :
        req(copy.req), candidates(copy.candidates),
      selected(copy.selected), cltime(copy.cltime),
      resp_read(copy.resp_read), headers(copy.headers),
      body_path(copy.body_path), is_cgi_running(copy.is_cgi_running) {}
    ClientInfo& operator=(const ClientInfo& copy)
    {
        req = copy.req;
        candidates = copy.candidates;
        selected = copy.selected;
        cltime = copy.cltime;
        resp_read = copy.resp_read;
        headers = copy.headers;
        body_path = copy.body_path;
        is_cgi_running = copy.is_cgi_running;
        return (*this);        
    }
    CGI cgi;  
    bool is_cgi_running; 
};

void logClose(const std::string &message);
void logWarning(const std::string &message);
void logError(const std::string &message);
void logSuccess(const std::string &message);
void log(const std::string &message);
void startListenSocket(std::vector<Server> &servers, ListenFdMap &listenFdToServers);
std::string intToString(long long num);
void cleanupAndExit(std::map<int, ClientInfo>& map, int fdepoll, ListenFdMap& listenFdToServers);
void handleClientWrite(std::map<int, ClientInfo>& map, int fd);
void closeClient(int fd, std::map<int, ClientInfo>& map);
void handleClientRead(std::map<int, ClientInfo>& map, int fdepoll, int fd, std::map<int, int>& cgiToClient);
void handleCGITimeout(std::map<int, ClientInfo>::iterator& it, int fdepoll, std::map<int, int>& cgiToClient, std::map<int, ClientInfo>& map);
void processCgiEvent(int event_fd, uint32_t event_flags, std::map<int, int>& cgiToClient, std::map<int, ClientInfo>& map, int fdepoll);

#endif