#include "../webserver.hpp"

std::string intToString(long long num)
{
    std::stringstream ss;
    ss << num;
    return ss.str();
}

void closefds(ListenFdMap &listenFdToServers)
{
    for (ListenFdMap::iterator it = listenFdToServers.begin(); it != listenFdToServers.end(); ++it)
        close(it->first);
    listenFdToServers.clear();
}

void closeClient(int fd, std::map<int, ClientInfo>& map)
{
    close(fd);
    if(map.find(fd) != map.end())
    {
        map[fd].file.close();
        const std::string& bodyPath = map[fd].req.getBodyFilePath();
        if (!bodyPath.empty())
            std::remove(bodyPath.c_str());
        map.erase(fd);
    }
}

void cleanupAndExit(std::map<int, ClientInfo>& map, int fdepoll, ListenFdMap& listenFdToServers)
{
    log("Tidying up before shutting down...");
    std::map<int, ClientInfo>::iterator it = map.begin();
    while (it != map.end())
    {
        close(it->first);
        it++;
    }
    map.clear();
    close(fdepoll);
    closefds(listenFdToServers);
}
