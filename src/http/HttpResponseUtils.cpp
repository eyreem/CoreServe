
#include "HttpResponse.hpp"

std::string HttpResponse::_generateAutoindex(const std::string& directoryPath)
{
    DIR* dir = opendir(directoryPath.c_str());
    if (!dir) return "";

    std::vector<std::string> dirs, files;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL)
    {
        std::string name = entry->d_name;
        if (name == ".") 
            continue;          
        if (entry->d_type == DT_DIR)
            dirs.push_back(name + "/");
        else
            files.push_back(name);
    }
    closedir(dir);
    std::sort(dirs.begin(), dirs.end());
    std::sort(files.begin(), files.end());

    std::string uri = _request.getUri();
    if (uri.empty() || uri[uri.size()-1] != '/') uri += '/';

    std::string html = "<html><body><h1>Index of " + uri + "</h1><hr><ul>";
    for (size_t i = 0; i < dirs.size(); ++i)
        html += "<li><a href=\"" + uri + dirs[i] + "\">" + dirs[i] + "</a></li>";
    for (size_t i = 0; i < files.size(); ++i)
        html += "<li><a href=\"" + uri + files[i] + "\">" + files[i] + "</a></li>";
    html += "</ul><hr></body></html>";
    return html;
}