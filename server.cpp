#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include <winsock2.h>
#include <limits>
#include <cstdlib>
#include <iomanip>

using namespace std;

struct Property
{
    int id;
    string type;
    string location;
    double rent;
    string status;
    string tenantName;
};

Property properties[100];
int totalProperties = 0;

// LOAD PROPERTY RECORDS
void loadData()
{
    totalProperties = 0;
    ifstream file("properties.txt");

    while (totalProperties < 100 &&
           file >> properties[totalProperties].id)
    {
        file.ignore(numeric_limits<streamsize>::max(), '\n');

        getline(file, properties[totalProperties].type);
        getline(file, properties[totalProperties].location);

        if (!(file >> properties[totalProperties].rent))
            break;

        file.ignore(numeric_limits<streamsize>::max(), '\n');

        getline(file, properties[totalProperties].status);
        getline(file, properties[totalProperties].tenantName);

        if (!file)
            break;

        totalProperties++;
    }

    file.close();
}

// SAVE PROPERTY RECORDS
bool saveData()
{
    ofstream file("properties.txt");

    if (!file)
        return false;

    for (int i = 0; i < totalProperties; i++)
    {
        file << properties[i].id << endl;
        file << properties[i].type << endl;
        file << properties[i].location << endl;
        file << properties[i].rent << endl;
        file << properties[i].status << endl;
        file << properties[i].tenantName << endl;
    }

    file.close();
    return true;
}

// FIND PROPERTY
int findProperty(int id)
{
    for (int i = 0; i < totalProperties; i++)
    {
        if (properties[i].id == id)
            return i;
    }

    return -1;
}

// URL DECODING
string decode(string value)
{
    string result;

    for (size_t i = 0; i < value.length(); i++)
    {
        if (value[i] == '+')
        {
            result += ' ';
        }
        else if (value[i] == '%' && i + 2 < value.length())
        {
            string hex = value.substr(i + 1, 2);
            result += (char)strtol(hex.c_str(), NULL, 16);
            i += 2;
        }
        else
        {
            result += value[i];
        }
    }

    return result;
}

// READ FORM DATA
map<string, string> readForm(string data)
{
    map<string, string> result;
    stringstream stream(data);
    string item;

    while (getline(stream, item, '&'))
    {
        size_t position = item.find('=');

        if (position != string::npos)
        {
            string key = decode(item.substr(0, position));
            string value = decode(item.substr(position + 1));

            result[key] = value;
        }
    }

    return result;
}

// JSON TEXT FORMATTING
string jsonEscape(string value)
{
    string result;

    for (size_t i = 0; i < value.length(); i++)
    {
        if (value[i] == '"')
            result += "\\\"";
        else if (value[i] == '\\')
            result += "\\\\";
        else if (value[i] == '\n')
            result += "\\n";
        else if (value[i] == '\r')
            result += "\\r";
        else
            result += value[i];
    }

    return result;
}

// PROPERTY JSON
string propertyJSON(int i)
{
    ostringstream out;

    out << "{\"id\":" << properties[i].id
        << ",\"type\":\"" << jsonEscape(properties[i].type)
        << "\",\"location\":\"" << jsonEscape(properties[i].location)
        << "\",\"rent\":" << properties[i].rent
        << ",\"status\":\"" << jsonEscape(properties[i].status)
        << "\",\"tenantName\":\"" << jsonEscape(properties[i].tenantName)
        << "\"}";

    return out.str();
}

// HTTP RESPONSE
void sendResponse(SOCKET client, int code,
                  string status, string body)
{
    string response =
        "HTTP/1.1 " + to_string(code) + " " + status + "\r\n"
        "Content-Type: application/json; charset=utf-8\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Connection: close\r\n"
        "Content-Length: " + to_string(body.length()) + "\r\n\r\n"
        + body;

    send(client, response.c_str(), (int)response.length(), 0);
}

// MAIN REQUEST HANDLER
void handleRequest(SOCKET client, string request)
{
    size_t headerEnd = request.find("\r\n\r\n");

    if (headerEnd == string::npos)
        return;

    string headers = request.substr(0, headerEnd);
    string body = request.substr(headerEnd + 4);

    istringstream firstLine(headers);
    string method, path, version;

    firstLine >> method >> path >> version;

    if (method == "OPTIONS")
    {
        sendResponse(client, 200, "OK", "{}");
        return;
    }

    size_t question = path.find('?');

    string route = path.substr(0, question);
    string query = "";

    if (question != string::npos)
        query = path.substr(question + 1);

    map<string, string> params = readForm(query);

    loadData();

    // VIEW ALL PROPERTIES
    if (method == "GET" && route == "/properties")
    {
        string result = "[";

        for (int i = 0; i < totalProperties; i++)
        {
            if (i > 0)
                result += ",";

            result += propertyJSON(i);
        }

        result += "]";

        sendResponse(client, 200, "OK", result);
    }

    // DASHBOARD STATISTICS
    else if (method == "GET" && route == "/stats")
    {
        int available = 0;
        int rented = 0;

        for (int i = 0; i < totalProperties; i++)
        {
            if (properties[i].status == "Available")
                available++;

            if (properties[i].status == "Rented")
                rented++;
        }

        string result =
            "{\"total\":" + to_string(totalProperties) +
            ",\"available\":" + to_string(available) +
            ",\"rented\":" + to_string(rented) +
            ",\"tenants\":" + to_string(rented) + "}";

        sendResponse(client, 200, "OK", result);
    }

    // SEARCH PROPERTY
    else if (method == "GET" && route == "/search")
    {
        int id = params.count("id") ? atoi(params["id"].c_str()) : 0;
        int index = findProperty(id);

        if (index == -1)
            sendResponse(client, 404, "Not Found",
                         "{\"success\":false,\"message\":\"Property not found.\"}");
        else
            sendResponse(client, 200, "OK", propertyJSON(index));
    }

    // VIEW TENANTS
    else if (method == "GET" && route == "/tenants")
    {
        string result = "[";
        bool first = true;

        for (int i = 0; i < totalProperties; i++)
        {
            if (properties[i].status == "Rented")
            {
                if (!first)
                    result += ",";

                result += propertyJSON(i);
                first = false;
            }
        }

        result += "]";
        sendResponse(client, 200, "OK", result);
    }

    // ADD PROPERTY
    else if (method == "POST" && route == "/add")
    {
        map<string, string> data = readForm(body);

        int id = atoi(data["id"].c_str());
        double rent = atof(data["rent"].c_str());

        if (id <= 0 || data["type"].empty() ||
            data["location"].empty() || rent <= 0)
        {
            sendResponse(client, 400, "Bad Request",
                         "{\"success\":false,\"message\":\"Please enter valid property details.\"}");
        }
        else if (totalProperties >= 100)
        {
            sendResponse(client, 400, "Bad Request",
                         "{\"success\":false,\"message\":\"Property limit reached.\"}");
        }
        else if (findProperty(id) != -1)
        {
            sendResponse(client, 400, "Bad Request",
                         "{\"success\":false,\"message\":\"This property ID already exists.\"}");
        }
        else
        {
            Property p;

            p.id = id;
            p.type = data["type"];
            p.location = data["location"];
            p.rent = rent;
            p.status = "Available";
            p.tenantName = "None";

            properties[totalProperties] = p;
            totalProperties++;

            if (saveData())
                sendResponse(client, 200, "OK",
                             "{\"success\":true,\"message\":\"Property added successfully.\"}");
            else
                sendResponse(client, 500, "Server Error",
                             "{\"success\":false,\"message\":\"Could not save property data.\"}");
        }
    }

    // RENT PROPERTY
    else if (method == "POST" && route == "/rent")
    {
        map<string, string> data = readForm(body);

        int id = atoi(data["id"].c_str());
        int index = findProperty(id);

        if (index == -1)
        {
            sendResponse(client, 404, "Not Found",
                         "{\"success\":false,\"message\":\"Property not found.\"}");
        }
        else if (properties[index].status != "Available")
        {
            sendResponse(client, 400, "Bad Request",
                         "{\"success\":false,\"message\":\"Property is already rented.\"}");
        }
        else if (data["tenantName"].empty())
        {
            sendResponse(client, 400, "Bad Request",
                         "{\"success\":false,\"message\":\"Enter tenant name.\"}");
        }
        else
        {
            properties[index].status = "Rented";
            properties[index].tenantName = data["tenantName"];

            if (saveData())
                sendResponse(client, 200, "OK",
                             "{\"success\":true,\"message\":\"Property rented successfully.\"}");
            else
                sendResponse(client, 500, "Server Error",
                             "{\"success\":false,\"message\":\"Could not save rental data.\"}");
        }
    }

    // RETURN PROPERTY
    else if (method == "POST" && route == "/return")
    {
        map<string, string> data = readForm(body);

        int id = atoi(data["id"].c_str());
        int index = findProperty(id);

        if (index == -1)
        {
            sendResponse(client, 404, "Not Found",
                         "{\"success\":false,\"message\":\"Property not found.\"}");
        }
        else if (properties[index].status != "Rented")
        {
            sendResponse(client, 400, "Bad Request",
                         "{\"success\":false,\"message\":\"Property is already available.\"}");
        }
        else
        {
            properties[index].status = "Available";
            properties[index].tenantName = "None";

            if (saveData())
                sendResponse(client, 200, "OK",
                             "{\"success\":true,\"message\":\"Property returned successfully.\"}");
            else
                sendResponse(client, 500, "Server Error",
                             "{\"success\":false,\"message\":\"Could not save return data.\"}");
        }
    }

    else
    {
        sendResponse(client, 404, "Not Found",
                     "{\"success\":false,\"message\":\"Unknown server route.\"}");
    }
}

// MAIN SERVER
int main()
{
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed!";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed!";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Port binding failed!";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Server listening failed!";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Property Rental Management Server Started!";
    cout << "\nServer running at http://localhost:8080";
    cout << "\nKeep this window open while using the website.";
    cout << "\nPress Ctrl + C to stop the server.\n";

    while (true)
    {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket == INVALID_SOCKET)
            continue;

        string request;
        char buffer[4096];
        int received;

        size_t headerEnd = string::npos;
        int contentLength = 0;

        do
        {
            received = recv(clientSocket, buffer, sizeof(buffer), 0);

            if (received <= 0)
                break;

            request.append(buffer, received);

            headerEnd = request.find("\r\n\r\n");

            if (headerEnd != string::npos)
            {
                string headerText = request.substr(0, headerEnd);
                string lowerHeaders = headerText;

                for (size_t i = 0; i < lowerHeaders.length(); i++)
                    lowerHeaders[i] = (char)tolower(lowerHeaders[i]);

                size_t position = lowerHeaders.find("content-length:");

                if (position != string::npos)
                {
                    contentLength = atoi(
                        lowerHeaders.substr(position + 15).c_str());
                }

                if (request.length() >= headerEnd + 4 + contentLength)
                    break;
            }

        } while (received > 0);

        if (headerEnd != string::npos)
            handleRequest(clientSocket, request);

        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}