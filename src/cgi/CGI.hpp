#ifndef CGI_HPP
#define CGI_HPP

#include <map>
#include <string>
#include <sys/wait.h>
class HttpRequest;
class Server;
class Location;

class CGI {
    private:
        std::map<std::string, std::string> _envVars;
        std::string _scriptPath;
        std::string _interpreterPath;
        std::string _body;
        std::string _scriptDir;
        std::string _scriptName;
        int _inputPipe[2];
        int _outputPipe[2];
        pid_t _pid;
        int _exitStatus;
        int _timeout;
        std::string _rawOutput;
        std::map<std::string, std::string> _cgiHeaders;
        std::string _responseBody;
        time_t _startTime;
        bool _hasRequestBody;

        CGI(const CGI& other);
        CGI& operator=(const CGI& other);

        bool _setupPipes();
        void _closePipes();
        void _executeChild();
        char** _envToArray();
        void _freeEnvArray(char** env);

    public:
        CGI();
        ~CGI();
                
        void buildEnvironment(const HttpRequest& req, Server& srv, Location& loc);
        void addEnvVar(const std::string& key, const std::string& value);
        
        bool startCGI();
        
        ssize_t writeBodyChunk();
        ssize_t readOutputChunk();
        
        bool isDone();
        void killCGI();
        bool checkTimeout();

        void parseOutput();
        std::string getOutput() const { return _responseBody; }
        std::string getRawOutput() const { return _rawOutput; }
        std::map<std::string, std::string> getHeaders() { return _cgiHeaders; }
        int getExitStatus() const { return _exitStatus; }
        int getReadFd() const { return _outputPipe[0]; }
        int getWriteFd() const { return _inputPipe[1]; }
        pid_t getPid() const { return _pid; }
        void setScriptPath(const std::string& path) { _scriptPath = path; }
        void setInterpreter(const std::string& interpreter) { _interpreterPath = interpreter; }
        void setTimeout(int seconds) { _timeout = seconds; }
        void reset();
        void setBody(const std::string& body) { _body = body; }
        void setHasRequestBody(bool hasBody) { _hasRequestBody = hasBody; }
        bool getHasRequestBody() const { return _hasRequestBody; }
};

#endif