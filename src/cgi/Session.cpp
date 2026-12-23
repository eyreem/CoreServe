#include "Session.hpp"
#include <sstream>
#include <fstream>
#include <iomanip>
#include <ctime>

static std::string generateId() {
    std::ifstream urandom("/dev/urandom", std::ios::binary);
    std::ostringstream oss;
    
    if (urandom) 
    {
        char buf[16];
        urandom.read(buf, 16);
        if (urandom.gcount() == 16) {
            for (int i = 0; i < 16; i++) {
                oss << std::hex << std::setw(2) << std::setfill('0') 
                    << (int)(unsigned char)buf[i];
            }
            return oss.str();
        }
    }
    return ""; 
}

std::string Session::startSession(const HttpRequest& req) {
    if (_lifetime == 0)
        _lifetime = 3600;

    std::string id = extractSessionId(req);
    if (!id.empty() && exists(id))
        return id;

    id = generateId();
    _sessions[id];   
    _expiry[id] = std::time(NULL) + _lifetime;
    return id;
}

std::string Session::extractSessionId(const HttpRequest& req) const {
    const std::map<std::string, std::string>& headers = req.getHeaders();
    std::map<std::string, std::string>::const_iterator headerIt = headers.find("cookie");
    if (headerIt == headers.end())
        return "";

    std::string cookieHeader = headerIt->second;
    size_t pos = cookieHeader.find("SESSID=");
    while (pos != std::string::npos) {
        if (pos == 0 || cookieHeader[pos - 1] == ' ' || cookieHeader[pos - 1] == ';') {
            pos += 7;
            size_t end = cookieHeader.find(';', pos);
            if (end == std::string::npos)
                return cookieHeader.substr(pos);
            return cookieHeader.substr(pos, end - pos);
        }
        pos = cookieHeader.find("SESSID=", pos + 1);
    }
    return "";
}

std::string Session::buildSetCookieHeader(const std::string& id) const {
    std::ostringstream oss;
    oss << "SESSID=" << id << "; Path=/; HttpOnly; Max-Age=" << _lifetime;
    return oss.str();
}

void Session::set(const std::string& id, const std::string& key, const std::string& val) {
    _sessions[id][key] = val;
    _expiry[id] = std::time(NULL) + _lifetime;   
}


bool Session::exists(const std::string& id) const {
    std::map<std::string, time_t>::const_iterator it = _expiry.find(id);
    if (it == _expiry.end())
        return false;
    return std::time(NULL) < it->second;
}

void Session::cleanup() {
    time_t now = std::time(NULL);
    std::map<std::string, time_t>::iterator it = _expiry.begin();
    while (it != _expiry.end()) {
        if (now >= it->second)
        {
            _sessions.erase(it->first);
            _expiry.erase(it++);
        }
        else
            ++it;
    }
}