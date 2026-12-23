#include "CGI.hpp"
#include "Server.hpp"

void CGI::reset()
{
    _body.clear();
    _rawOutput.clear();
    _responseBody.clear();
    _cgiHeaders.clear();

    _inputPipe[0] = -1;
    _inputPipe[1] = -1;

    _outputPipe[0] = -1;
    _outputPipe[1] = -1;

    _pid = -1;
}

static std::string _getHeaderValue(const HttpRequest& req, const std::string& key) {
    const std::map<std::string, std::string>& headers = req.getHeaders();
    std::map<std::string, std::string>::const_iterator it = headers.find(key);
    if (it == headers.end())
        return "";
    return it->second;
}

static std::string _toHttpEnvKey(const std::string& headerName) {
    std::string result = "HTTP_";
    for (size_t i = 0; i < headerName.size(); ++i) {
        char c = headerName[i];
        if (c == '-')
            result += '_';
        else if (c >= 'a' && c <= 'z')
            result += static_cast<char>(c - 32);
        else
            result += c;
    }
    return result;
}

CGI::CGI() :  _pid(-1), _exitStatus(-1), _timeout(1), _startTime(0) {
    _inputPipe[0] = _inputPipe[1] = -1;
    _outputPipe[0] = _outputPipe[1] = -1;
}

CGI::~CGI() { killCGI(); }


void CGI::buildEnvironment(const HttpRequest& req, Server& srv, Location& loc) {
    _envVars.clear();

    std::string uri = req.getUri();
    std::string path = uri;
    std::string query;
    size_t qPos = uri.find('?');
    if (qPos != std::string::npos) {
        path = uri.substr(0, qPos);
        query = uri.substr(qPos + 1);
    }

    if (path.empty())
        path = "/";

    std::ostringstream portStream;
    portStream << srv.getport();

    _envVars["GATEWAY_INTERFACE"] = "CGI/1.1";
    _envVars["SERVER_SOFTWARE"] = "webserv/1.0";
    _envVars["SERVER_PROTOCOL"] = req.getHttpVersion().empty() ? "HTTP/1.1" : req.getHttpVersion();
    _envVars["SERVER_NAME"] = (srv.getservernames())[0];
    _envVars["SERVER_PORT"] = portStream.str();

    _envVars["REQUEST_METHOD"] = req.getMethod();
    _envVars["REQUEST_URI"] = uri;
    _envVars["QUERY_STRING"] = query;
    _envVars["PATH_INFO"] = path;

    std::string docRoot = loc.getroot().empty() ? srv.getroot() : loc.getroot();

    std::string contentType = _getHeaderValue(req, "content-type");
    std::string contentLength = _getHeaderValue(req, "content-length");
    if (contentLength.empty()) {
        std::ostringstream lenStream;
        lenStream << _body.size();
        contentLength = lenStream.str();
    }

    _envVars["SCRIPT_NAME"] = path;
    _envVars["CONTENT_TYPE"] = contentType;
    _envVars["CONTENT_LENGTH"] = contentLength;

    _scriptDir = ".";
    _scriptName = _scriptPath;
    size_t lastSlash = _scriptPath.find_last_of('/');
    if (lastSlash != std::string::npos)
    {
        _scriptDir = _scriptPath.substr(0, lastSlash);
        _scriptName = _scriptPath.substr(lastSlash + 1);
    }
    _envVars["SCRIPT_FILENAME"] = _scriptName;
    _envVars["REDIRECT_STATUS"] = "200";
    const std::map<std::string, std::string>& headers = req.getHeaders();
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
        _envVars[_toHttpEnvKey(it->first)] = it->second;
}

void CGI::addEnvVar(const std::string& key, const std::string& value) {
    _envVars[key] = value;
}

bool CGI::_setupPipes()
{
    if (getHasRequestBody())
    {
        if (pipe(_inputPipe) == -1)
            return false;

        fcntl(_inputPipe[1], F_SETFL, O_NONBLOCK);
    }

    if (pipe(_outputPipe) == -1)
    {
        if (getHasRequestBody())
        {
            close(_inputPipe[0]);
            close(_inputPipe[1]);
        }
        return false;
    }
    fcntl(_outputPipe[0], F_SETFL, O_NONBLOCK);
    return true;
}

void CGI::_closePipes() {
    if (_inputPipe[0]  != -1) { close(_inputPipe[0]);  _inputPipe[0] = -1; }
    if (_inputPipe[1]  != -1) { close(_inputPipe[1]);  _inputPipe[1] = -1; }
    if (_outputPipe[0] != -1) { close(_outputPipe[0]); _outputPipe[0] = -1; }
    if (_outputPipe[1] != -1) { close(_outputPipe[1]); _outputPipe[1] = -1; }
}

char** CGI::_envToArray() {
    char** env = new char*[_envVars.size() + 1];
    int i = 0;
    for (std::map<std::string, std::string>::const_iterator it = _envVars.begin(); it != _envVars.end(); ++it) {
        std::string envVar = it->first + "=" + it->second;
        env[i] = new char[envVar.size() + 1];
        std::strcpy(env[i], envVar.c_str());
        i++;
    }
    env[i] = NULL;
    return env;
}

void CGI::_freeEnvArray(char** env) {
    if (env) {
        for (int i = 0; env[i] != NULL; i++) delete[] env[i];
        delete[] env;
    }
}

void CGI::_executeChild()
{
    if (dup2(_outputPipe[1], STDOUT_FILENO) == -1) _exit(1);

    if (_inputPipe[0] != -1)
        if (dup2(_inputPipe[0], STDIN_FILENO) == -1) _exit(1);

    int devNull = open("/dev/null", O_WRONLY);
    if (devNull != -1) {
        dup2(devNull, STDERR_FILENO);
        close(devNull);
    }

    _closePipes();

    char** env = _envToArray();

    if (chdir(_scriptDir.c_str()) == -1)
    {
        _freeEnvArray(env);
        _exit(1);
    }

    char* const args[] = {
        const_cast<char*>(_interpreterPath.c_str()),
        const_cast<char*>(_scriptName.c_str()),
        NULL
    };

    execve(_interpreterPath.c_str(), args, env);
    _freeEnvArray(env);

    const char* errorResponse =
        "Status: 500 Internal Server Error\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "CGI Execution Failed\n";

    write(STDOUT_FILENO, errorResponse, sizeof(errorResponse) - 1);

    _exit(1);
}

bool CGI::startCGI()
{
    if (_scriptPath.empty() || _interpreterPath.empty()) return false;
    _rawOutput.clear();
    _responseBody.clear();
    _cgiHeaders.clear();
    _exitStatus = -1;
    if (!_setupPipes()) return false;
    _startTime = time(NULL);
    _pid = fork();
    if (_pid == -1){
        _closePipes();
        return false;
    }
    if (_pid == 0) _executeChild();
    if (_inputPipe[0] != -1)
    {
        close(_inputPipe[0]);
        _inputPipe[0] = -1;
    }
    close(_outputPipe[1]);
    _outputPipe[1] = -1;
    return true;
}

ssize_t CGI::writeBodyChunk()
{
    if (_inputPipe[1] == -1) return 0;
    if (_body.empty())
    {
        close(_inputPipe[1]);
        _inputPipe[1] = -1;
        return 0;
    }

    ssize_t bytes = write(_inputPipe[1], _body.c_str(), _body.size());
    if (bytes > 0) {
        _body.erase(0, bytes);
    } else if (bytes <= 0) {
        close(_inputPipe[1]);
        _inputPipe[1] = -1;
        return -1;
    }

    if (_body.empty())
    {
        close(_inputPipe[1]);
        _inputPipe[1] = -1;
    }
    return bytes;
}

ssize_t CGI::readOutputChunk() {
    if (_outputPipe[0] == -1) return 0;
    
    char buffer[4096];
    ssize_t bytes = read(_outputPipe[0], buffer, sizeof(buffer));

    if (bytes > 0) {
        _rawOutput.append(buffer, bytes);
    } else if (bytes == 0) { 
        close(_outputPipe[0]);
        _outputPipe[0] = -1;
    } else if (bytes < 0) { 
        close(_outputPipe[0]);
        _outputPipe[0] = -1;
    }
    return bytes;
}

bool CGI::isDone() {
    if (_pid <= 0) return true;
    int status;
    pid_t res = waitpid(_pid, &status, WNOHANG);
    if (res == _pid) {
        _exitStatus = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        _pid = -1;
        return true;
    }
    return false;
}

bool CGI::checkTimeout() {
    if (_pid > 0 && (time(NULL) - _startTime) >= _timeout) {
        killCGI();
        return true;
    }
    return false;
}

void CGI::killCGI() {
    if (_pid > 0) {
        kill(_pid, SIGKILL);
        waitpid(_pid, NULL, 0);
        _pid = -1;
    }
    _closePipes();
}

void CGI::parseOutput() {
    _cgiHeaders.clear();
    _responseBody.clear();

    size_t sep = _rawOutput.find("\r\n\r\n");
    size_t skip = 4;
    if (sep == std::string::npos) { sep = _rawOutput.find("\n\n"); skip = 2; }
    
    if (sep == std::string::npos) {
        _responseBody = _rawOutput;
        return;
    }

    std::string headerBlock = _rawOutput.substr(0, sep);
    _responseBody = _rawOutput.substr(sep + skip);

    std::istringstream stream(headerBlock);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line[line.size()-1] == '\r') line.erase(line.size()-1);
        size_t colon = line.find(": ");
        if (colon != std::string::npos)
            _cgiHeaders[line.substr(0, colon)] = line.substr(colon + 2);
    }
}
