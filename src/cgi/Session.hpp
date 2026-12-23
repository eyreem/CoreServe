#ifndef SESSION_HPP
#define SESSION_HPP

#include "HttpRequest.hpp"

class Session {
private:
    std::map<std::string, std::map<std::string,std::string> > _sessions;
    std::map<std::string, time_t> _expiry;
    int _lifetime;

public:
    Session() : _lifetime(3600) {}
    std::string startSession(const HttpRequest& req);
    std::string extractSessionId(const HttpRequest& req) const;
    std::string buildSetCookieHeader(const std::string& id) const;
    void        set(const std::string& id, const std::string& key, const std::string& val);
    bool        exists(const std::string& id) const;
    void        cleanup();
    void        setLifetime(int seconds) { _lifetime = seconds; }
};

#endif